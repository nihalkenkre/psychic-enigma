#include "renderer.hpp"
#include "vulkan_objects.hpp"
#include "renderer_tasks.hpp"
#include "utils.hpp"
#include "gui.hpp"

#include <cstdio>
#include <ctime>

#include "scene_graph.hpp"

struct Renderer {
	float value;
};

namespace {
	Renderer renderer = {};
	RendererTask renderer_task = {};

	Image color_target = {};
	Image gui_target = {};
	Image final_image = {};
	Image depth_image = {};
	VkExtent2D surface_extent = {};
	VkResult result = VK_SUCCESS;
}

void Renderer_Create(HINSTANCE h_instance, HWND h_wnd)
{
	VK_CHECK(volkInitialize());

	Instance_Create();
	Surface_Create(h_instance, h_wnd);
	Instance_GetPhysicalDeviceData();
	Surface_PopulateData();
	Device_Create();
	Swapchain_Create();
	Allocator_Create();
	GUI_Create(h_wnd);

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

	RendererTask_Create(renderer_task, Device_Graphics_Queue(), PhysicalDeviceData_GraphicsQueueFamilyIndex(), Swapchain_ImageCount() + 5, "renderer task");
	RendererTask_AddImages_Create();
	//SceneGraph_Create(renderer_task);
}

void Renderer_OnWindowResized(int width, int height)
{
	VK_CHECK(vkDeviceWaitIdle(Device_Device()));

	const VkSemaphore semaphores[] = {
		RendererTask_Semaphore(renderer_task),
	};

	const uint64_t values[] = {
		RendererTask_SemaphoreValue(renderer_task),
	};

	const VkSemaphoreWaitInfo wait_infos[] = {
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
			.semaphoreCount = _countof(semaphores),
			.pSemaphores = semaphores,
			.pValues = values,
		}
	};

	VK_CHECK(vkWaitSemaphores(Device_Device(), wait_infos, UINT64_MAX));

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

void Renderer_Render()
{
	RendererTask_Begin(renderer_task);
	RendererTask_BeginRenderPass(renderer_task, { color_target }, depth_image, VkRect2D{ .extent = Surface_Extent() });
	// Task_RenderSceneGraph(renderer_task);
	RendererTask_EndRenderPass(renderer_task);
	RendererTask_BeginGUIRenderPass(renderer_task, gui_target, VkRect2D{ .extent = Surface_Extent() });
	RendererTask_RenderGUI(renderer_task);
	RendererTask_EndGUIRenderPass(renderer_task);
	RendererTask_AddImages(renderer_task, { color_target }, gui_target, final_image);
	RendererTask_BlitImageToSwapchain(renderer_task, final_image.image, VK_IMAGE_LAYOUT_GENERAL);
	RendererTask_End(renderer_task);

	RendererTask_Submit(renderer_task, {}, {});
	RendererTask_Present(renderer_task);

	RendererTask_NextFrame(renderer_task);
	Swapchain_NextFrame();
}

void Renderer_Destroy()
{
	VK_CHECK(vkDeviceWaitIdle(Device_Device()));

	Allocator_Image_Destroy(depth_image);
	Allocator_Image_Destroy(final_image);
	Allocator_Image_Destroy(gui_target);
	Allocator_Image_Destroy(color_target);

	RendererTask_AddImages_Destroy();
	RendererTask_Destroy(renderer_task);

	//SceneGraph_Destroy();

	GUI_Destroy();
	Allocator_Destroy();
	Swapchain_Destroy();
	Device_Destroy();
	Surface_Destroy();
	Instance_Destroy();
}
