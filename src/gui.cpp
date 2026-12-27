#include "gui.hpp"
#include "vulkan_objects.hpp"
#include "utils.hpp"
#include "scene_graph.hpp"

#include <volk.h>
#include <imgui.h>
#include <imgui_impl_vulkan.h>
#include <ImGuiFileDialog.h>
#include <imnodes.h>
#include <imgui_impl_sdl3.h>
#include <SDL3/SDL_vulkan.h>


namespace {
	const char* node_types[] = {
		"Basic Shapes",
	};

	VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
}

void GUI_Create(SDL_Window* window)
{
	const VkDescriptorPoolSize pool_sizes[] =
	{
		{ VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
		{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
		{ VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
		{ VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
		{ VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
		{ VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
		{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
		{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
		{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
		{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
		{ VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
	};

	const VkDescriptorPoolCreateInfo pool_info = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
		.maxSets = 1000,
		.poolSizeCount = std::size(pool_sizes),
		.pPoolSizes = pool_sizes,
	};

	VK_CHECK("create imgui desc pool", vkCreateDescriptorPool(Device_Device(), &pool_info, nullptr, &descriptor_pool));

	ImGui::CreateContext();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui::GetIO().IniFilename = nullptr;
	ImGui::GetIO().LogFilename = nullptr;

	ImNodes::CreateContext();

	VkFormat color_attachment_format = VK_FORMAT_R8G8B8A8_UNORM;
	ImGui_ImplVulkan_InitInfo imgui_init_info = {
		.Instance = Instance_Instance(),
		.PhysicalDevice = PhysicalDeviceData_PhysicalDevice(),
		.Device = Device_Device(),
		.Queue = Device_Graphics_Queue(),
		.DescriptorPool = descriptor_pool,
		.MinImageCount = Surface_MinImageCount(),
		.ImageCount = Swapchain_MaxFramesInFlight(),
		.PipelineInfoMain = {
			.PipelineRenderingCreateInfo = {
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
				.colorAttachmentCount = 1,
				.pColorAttachmentFormats = &color_attachment_format,
				.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT,
			},
		},
		.UseDynamicRendering = true,
	};

	SDL_CHECK(ImGui_ImplVulkan_Init(&imgui_init_info));
	SDL_CHECK(ImGui_ImplSDL3_InitForVulkan(window));
}

void GUI_Event(SDL_Event* event)
{
	ImGui_ImplSDL3_ProcessEvent(event);
}

void GUI_Render(VkCommandBuffer cmd_buff)
{
	ImGui_ImplVulkan_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();

	if (ImGui::BeginMainMenuBar())
	{
		ImGui::Text("frame time: %.03f ms\n", 1000 / ImGui::GetIO().Framerate);
		ImGui::EndMainMenuBar();
	}

	if (ImGui::Begin("Node Editor"))
	{
		ImNodes::BeginNodeEditor();

		SceneGraph_Display();

		if (ImNodes::IsEditorHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
		{
			ImGui::OpenPopup("NodesTypes");
		}

		if (ImGui::BeginPopup("NodesTypes"))
		{
			if (ImGui::Selectable("Basic Shapes"))
			{
				SceneGraph_AddBasicShapeNode(ImGui::GetMousePos());
			}
			if (ImGui::Selectable("GLTF"))
			{
				SceneGraph_AddGLTFNode(ImGui::GetMousePos());
			}

			ImGui::EndPopup();
		}
		ImNodes::EndNodeEditor();

		ImGui::End();
	}

	//if (ImGui::Begin("Awesome Panel"))
	//{
	//	if (ImGui::Button("Load GLTF"))
	//	{
	//		IGFD::FileDialogConfig config;
	//		config.path = ".";

	//		ImGuiFileDialog::Instance()->openDialog("GLTFDlg", "Choose GLTF File", ".glb,.gltf", config);
	//	}

	//	if (ImGuiFileDialog::Instance()->display("GLTFDlg"))
	//	{
	//		if (ImGuiFileDialog::Instance()->isOk())
	//		{
	//			std::string file_path = ImGuiFileDialog::Instance()->getFilePathName();

	//			//events.FileOpen.user.data1 = reinterpret_cast<void*>((char*)file_path.c_str());
	//			//SDL_CHECK(SDL_PushEvent(&events.FileOpen));
	//		}

	//		ImGuiFileDialog::Instance()->close();
	//	}
	//	ImGui::End();
	//}

	ImGui::EndFrame();
	ImGui::Render();

	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd_buff);

	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
}

void GUI_Destroy()
{
	ImGui_ImplSDL3_Shutdown();
	ImGui_ImplVulkan_Shutdown();
	ImNodes::DestroyContext();
	ImGui::DestroyContext();

	if (descriptor_pool)
	{
		vkDestroyDescriptorPool(Device_Device(), descriptor_pool, nullptr);
	}
}
