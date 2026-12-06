#include "renderer.hpp"
#include "vulkan_objects.hpp"
#include "graphics_tasks.hpp"
#include "compute_tasks.hpp"
#include "transfer_tasks.hpp"
#include "tasks.hpp"
#include "utils.hpp"
#include "gui.hpp"

#include <cstdio>
#include <ctime>

#include "scene_graph.hpp"

struct Renderer {
	float value;
};

namespace {
	SDL_AtomicInt is_shutting_down = SDL_AtomicInt(0);
	SDL_Thread* graphics_th;
	SDL_Mutex* graphics_mut;
	SDL_Thread* compute_th;
	SDL_Mutex* compute_mut;
	SDL_Thread* transfer_th;
	SDL_Mutex* transfer_mut;

	Renderer renderer = {};
	Task renderer_task = {};

	Image color_target = {};
	Image gui_target = {};
	Image final_image = {};
	Image depth_image = {};
	VkExtent2D surface_extent = {};
}

void Renderer_Create(SDL_Window* window)
{
	VK_CHECK("volk initialize", volkInitialize());

	Instance_Create();
	Surface_Create(window);
	Instance_GetPhysicalDeviceData();
	Surface_PopulateData();
	Device_Create();
	Swapchain_Create();
	Allocator_Create();
	GUI_Create(window);

	surface_extent = Surface_Extent();

	color_target = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
		"color target"
	);
	gui_target = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
		"gui target"
	);

	final_image = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
		"final image"
	);

	depth_image = Allocator_Image_Create(
		VK_FORMAT_D32_SFLOAT,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
		"depth image"
	);

	GraphicsTask_Create(Swapchain_MaxFramesInFlight(), VkExtent3D{.width = surface_extent.width, .height = surface_extent.height, .depth = 1});
	ComputeTask_Create(Swapchain_MaxFramesInFlight());
	ComputeTask_AddImages_Create({color_target}, gui_target, final_image);
	TransferTask_Create(Swapchain_MaxFramesInFlight());

	//Task_Create(renderer_task, Device_Graphics_Queue(), PhysicalDeviceData_GraphicsQueueFamilyIndex(), Swapchain_MaxFramesInFlight(), "renderer task");
	//Task_AddImages_Create();
	//SceneGraph_Create(renderer_task);
}

void Renderer_OnWindowResized()
{
	VK_CHECK("device wait idle", vkDeviceWaitIdle(Device_Device()));

	const VkSemaphore semaphores[] = {
		Task_Semaphore(renderer_task),
	};

	const uint64_t values[] = {
		Task_SemaphoreValue(renderer_task),
	};

	const VkSemaphoreWaitInfo wait_infos[] = {
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
			.semaphoreCount = _countof(semaphores),
			.pSemaphores = semaphores,
			.pValues = values,
		}
	};

	VK_CHECK("wait semaphores", vkWaitSemaphores(Device_Device(), wait_infos, UINT64_MAX));

	Swapchain_Destroy();
	Surface_PopulateData();
	Swapchain_Create();

	Allocator_Image_Destroy(depth_image);
	surface_extent = Surface_Extent();
	depth_image = Allocator_Image_Create(
		VK_FORMAT_D32_SFLOAT,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
		"depth image"
	);

	Allocator_Image_Destroy(color_target);
	surface_extent = Surface_Extent();
	color_target = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
		"color target"
	);

	Allocator_Image_Destroy(gui_target);
	gui_target = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
		"gui target"
	);

	Allocator_Image_Destroy(final_image);
	final_image = Allocator_Image_Create(
		VK_FORMAT_R8G8B8A8_UNORM,
		VkExtent3D{ .width = surface_extent.width, .height = surface_extent.height, .depth = 1 },
		VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
		"final image"
	);
}

void Renderer_SetShuttingDown()
{
	SDL_SetAtomicInt(&is_shutting_down, 1);
}

static int GraphicsThread(void* ptr)
{
	srand(static_cast<uint32_t>(time(nullptr)) + static_cast<uint32_t>(SDL_GetThreadID(graphics_th)));
	while (SDL_GetAtomicInt(&is_shutting_down) != 1)
	{
		GraphicsTask_Begin();
		GraphicsTask_BeginRenderPass({ color_target }, VkRect2D{ .extent = Surface_Extent() });
		GraphicsTask_EndRenderPass();
		GraphicsTask_BeginGUIRenderPass(gui_target, VkRect2D{ .extent = Surface_Extent() });
		GraphicsTask_RenderGUI();
		GraphicsTask_EndGUIRenderPass();
		GraphicsTask_End();

		SDL_LockMutex(graphics_mut);
		GraphicsTask_Submit();
		SDL_UnlockMutex(graphics_mut);

		SDL_LockMutex(graphics_mut);
		GraphicsTask_Present(ComputeTask_SwapchainIndex());
		SDL_UnlockMutex(graphics_mut);

		GraphicsTask_NextFrame();
		Swapchain_NextFrame();

		SDL_Delay(16);
	}

	return 0;
}

static int ComputeThread(void* ptr)
{
	while (SDL_GetAtomicInt(&is_shutting_down) != 1)
	{
		ComputeTask_Begin();
		ComputeTask_AddImages();
		ComputeTask_BlitImageToSwapchain(final_image.image, VK_IMAGE_LAYOUT_GENERAL);
		ComputeTask_End();

		SDL_LockMutex(compute_mut);
		ComputeTask_Submit();
		SDL_UnlockMutex(compute_mut);

		ComputeTask_NextFrame();

		SDL_Delay(16);
	}

	return 0;
}

static int TransferThread(void* ptr)
{
	while (SDL_GetAtomicInt(&is_shutting_down) != 1)
	{
		TransferTask_Begin();
		TransferTask_End();

		SDL_LockMutex(transfer_mut);
		TransferTask_Submit();
		SDL_UnlockMutex(transfer_mut);

		TransferTask_NextFrame();

		SDL_Delay(16);
	}

	return 0;
}

void Renderer_StartJobs()
{
	graphics_mut = SDL_CreateMutex();
	compute_mut = SDL_CreateMutex();
	transfer_mut = SDL_CreateMutex();

	graphics_th = SDL_CreateThread(GraphicsThread, "Graphics Thread", nullptr);
	compute_th = SDL_CreateThread(ComputeThread, "Compute Thread", nullptr);
	transfer_th = SDL_CreateThread(TransferThread, "Transfer Thread", nullptr);
}

void Renderer_Event(SDL_Event* event)
{
	GUI_Event(event);
}

void Renderer_Render()
{
	Task_Begin(renderer_task);
	Task_BeginRenderPass(renderer_task, { color_target }, depth_image, VkRect2D{ .extent = Surface_Extent() });
	Task_RenderSceneGraph(renderer_task);
	Task_EndRenderPass(renderer_task);
	Task_BeginGUIRenderPass(renderer_task, gui_target, VkRect2D{ .extent = Surface_Extent() });
	Task_RenderGUI(renderer_task);
	Task_EndGUIRenderPass(renderer_task);
	Task_AddImages(renderer_task, { color_target }, gui_target, final_image);
	Task_BlitImageToSwapchain(renderer_task, final_image.image, VK_IMAGE_LAYOUT_GENERAL);
	Task_End(renderer_task);

	Task_Submit(renderer_task, {}, {});
	Task_Present(renderer_task);

	Task_NextFrame(renderer_task);
	Swapchain_NextFrame();
}

void Renderer_Destroy()
{
	SDL_WaitThread(transfer_th, nullptr);
	SDL_WaitThread(compute_th, nullptr);
	SDL_WaitThread(graphics_th, nullptr);

	SDL_DestroyMutex(transfer_mut);
	SDL_DestroyMutex(compute_mut);
	SDL_DestroyMutex(graphics_mut);

	VK_CHECK("wait device", vkDeviceWaitIdle(Device_Device()));

	Allocator_Image_Destroy(depth_image);
	Allocator_Image_Destroy(final_image);
	Allocator_Image_Destroy(gui_target);
	Allocator_Image_Destroy(color_target);

	//Task_AddImages_Destroy();
	//Task_Destroy(renderer_task);
	TransferTask_Destroy();
	ComputeTask_AddImages_Destroy();
	ComputeTask_Destroy();
	GraphicsTask_Destroy();

	//SceneGraph_Destroy();

	GUI_Destroy();
	Allocator_Destroy();
	Swapchain_Destroy();
	Device_Destroy();
	Surface_Destroy();
	Instance_Destroy();
}
