#include "scene_graph.hpp"

#include "vulkan_objects.hpp"
#include "utils.hpp"
#include "tasks.hpp"

#include <vector>
#include <imgui.h>
#include <imnodes.h>
#include <ImGuiFileDialog.h>

#include <cglm/struct.h>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

typedef uint32_t uint;
#include <../common/common.inc>

namespace
{
	struct Vertex
	{
		vec3 position;
		vec3 normal;
		vec2 uv_0;
	};

	namespace BasicShapesNode
	{
		struct CubeData
		{
			std::vector<Vertex> vertices = {
				Vertex{ .position = { -0.5f, -0.5f, 0.5f }, .normal = { 0.0f, 0.0f, 1.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { 0.5f, -0.5f, 0.5f }, .normal = { 0.0f, 0.0f, 1.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { 0.5f, 0.5f, 0.5f }, .normal = { 0.0f, 0.0f, 1.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { -0.5f, 0.5f, 0.5f }, .normal = { 0.0f, 0.0f, 1.0f }, .uv_0 = { 0.0f, 1.0f } },

				Vertex{ .position = { 0.5f, -0.5f, -0.5f }, .normal = { 0.0f, 0.0f, -1.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { -0.5f, -0.5f, -0.5f }, .normal = { 0.0f, 0.0f, -1.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { -0.5f, 0.5f, -0.5f }, .normal = { 0.0f, 0.0f, -1.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { 0.5f, 0.5f, -0.5f }, .normal = { 0.0f, 0.0f, -1.0f }, .uv_0 = { 0.0f, 1.0f } },

				Vertex{ .position = { -0.5f, -0.5f, -0.5f }, .normal = { -1.0f, 0.0f, 0.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { -0.5f, -0.5f, 0.5f }, .normal = { -1.0f, 0.0f, 0.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { -0.5f, 0.5f, 0.5f }, .normal = { -1.0f, 0.0f, 0.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { -0.5f, 0.5f, -0.5f }, .normal = { -1.0f, 0.0f, 0.0f }, .uv_0 = { 0.0f, 1.0f } },

				Vertex{ .position = { 0.5f, -0.5f, 0.5f }, .normal = { 1.0f, 0.0f, 0.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { 0.5f, -0.5f, -0.5f }, .normal = { 1.0f, 0.0f, 0.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { 0.5f, 0.5f, -0.5f }, .normal = { 1.0f, 0.0f, 0.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { 0.5f, 0.5f, 0.5f }, .normal = { 1.0f, 0.0f, 0.0f }, .uv_0 = { 0.0f, 1.0f } },

				Vertex{ .position = { -0.5f, 0.5f, 0.5f }, .normal = { 0.0f, 1.0f, 0.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { 0.5f, 0.5f, 0.5f }, .normal = { 0.0f, 1.0f, 0.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { 0.5f, 0.5f, -0.5f }, .normal = { 0.0f, 1.0f, 0.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { -0.5f, 0.5f, -0.5f }, .normal = { 0.0f, 1.0f, 0.0f }, .uv_0 = { 0.0f, 1.0f } },

				Vertex{ .position = { -0.5f, -0.5f, -0.5f }, .normal = { 0.0f, -1.0f, 0.0f }, .uv_0 = { 0.0f, 0.0f } },
				Vertex{ .position = { 0.5f, -0.5f, -0.5f }, .normal = { 0.0f, -1.0f, 0.0f }, .uv_0 = { 1.0f, 0.0f } },
				Vertex{ .position = { 0.5f, -0.5f, 0.5f }, .normal = { 0.0f, -1.0f, 0.0f }, .uv_0 = { 1.0f, 1.0f } },
				Vertex{ .position = { -0.5f, -0.5f, 0.5f }, .normal = { 0.0f, -1.0f, 0.0f }, .uv_0 = { 0.0f, 1.0f } } };

			std::vector<uint32_t> indices = {
				0, 1, 2, 2, 3, 0,
				4, 5, 6, 6, 7, 4,
				8, 9, 10, 10, 11, 8,
				12, 13, 14, 14, 15, 12,
				16, 17, 18, 18, 19, 16,
				20, 21, 22, 22, 23, 20
			};
		};

		struct SphereData
		{

		};

		struct BasicShapesNodeVulkanObjects
		{
			struct GraphicsPipelineData
			{
				struct PushConstantRange
				{
					uint64_t mvp_ptr;
				};

				VkPipeline pipeline;

				struct DescHeap
				{
					Buffer buffer;
				};

				struct DescBuffer
				{
					Buffer buffer;
					VkPipelineLayout pipeline_layout;
				};

				union
				{
					DescHeap desc_heap;
					DescBuffer desc_buffer;
				};
			};

			struct ComputePipelineData
			{
				struct PushConstantRange
				{};

				VkPipeline pipeline;

				struct DescHeap
				{
					Buffer buffer;
				};

				struct DescBuffer
				{
					Buffer buffer;
					VkPipelineLayout pipeline_layout;
				};

				union
				{
					DescHeap desc_heap;
					DescBuffer desc_buffer;
				};
			};

			Buffer cube_vertex_buffer;
			Buffer cube_index_buffer;
			GraphicsPipelineData graphics_pipeline_data;
			ComputePipelineData compute_pipeline_data;
		};

		struct BasicShapesNode
		{
			ImVec2 position;
			int node_id;
			int input_attr_id;
			int output_attr_id;
			std::vector<const char*> shape_names;
			size_t selected_idx;
		};
	}

	namespace ScatterPointsNode
	{
		struct GraphicsPipelineData
		{
			struct PushConstantRange
			{
				uint64_t mvp_ptr;
			};

			VkPipeline pipeline;

			struct DescHeap
			{
				Buffer buffer;
			};

			struct DescBuffer
			{
				Buffer buffer;
				VkPipelineLayout pipeline_layout;
			};

			union
			{
				DescHeap desc_heap;
				DescBuffer desc_buffer;
			};
		};

		struct ComputePipelineData
		{
			struct PushConstantRange
			{};

			VkPipeline pipeline;

			struct DescHeap
			{
				Buffer buffer;
			};

			struct DescBuffer
			{
				Buffer buffer;
				VkPipelineLayout pipeline_layout;
			};

			union
			{
				DescHeap desc_heap;
				DescBuffer desc_buffer;
			};
		};

		struct ScatterPointsNodeVulkanObjects
		{
			GraphicsPipelineData graphics_pipeline_data;
			ComputePipelineData compute_pipeline_data;
		};

		struct ScatterPointsNode
		{
			ImVec2 position;

			int node_id;
			int input_attr_id;
			int output_attr_id;
		};
	}

	BasicShapesNode::CubeData cube_data;
	BasicShapesNode::BasicShapesNodeVulkanObjects bsn_vo;
	std::vector<BasicShapesNode::BasicShapesNode> basic_shape_nodes;
	std::pair<int, int> links;

	int imnodes_id = 0;

	namespace GLTFNode
	{
		struct GLTFNode
		{
			ImVec2 position;

			int node_id;
			int input_attr_id;
			int output_attr_id;

			Buffer mesh_instances;
			Buffer camera_instances;
			Buffer light_instances;
			Buffer meshes;
			Buffer lights;
			Buffer cameras;
			Buffer positions;
			Buffer vertex_data;
			Buffer materials;
			Buffer textures;
			Buffer images;

			size_t mesh_instances_count = 0;
			size_t camera_instances_count = 0;
			size_t light_instances_count = 0;
			size_t meshes_count = 0;
			size_t cameras_count = 0;
			size_t lights_count = 0;
			size_t materials_count = 0;
			size_t textures_count = 0;
			size_t images_count = 0;
		};
	}

	std::vector<GLTFNode::GLTFNode> gltf_nodes;
}

void SceneGraph_BasicShapesNode_GraphicsPipeline_Create()
{
	VkShaderModule vertex_shader_module = ShaderModule_Create("shaders\\glsl\\basic_shapes_node.vert.glsl.spv");
	VkShaderModule fragment_shader_module = ShaderModule_Create("shaders\\glsl\\basic_shapes_node.frag.glsl.spv");

	VkDevice device = Device_Device();

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{
		const VkPushConstantRange pc_rng = {
			.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
			.size = sizeof(BasicShapesNode::BasicShapesNodeVulkanObjects::GraphicsPipelineData::PushConstantRange)
		};

		const VkPipelineLayoutCreateInfo gfx_pl_ci = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
			.pushConstantRangeCount = 1,
			.pPushConstantRanges = &pc_rng
		};

		VK_CHECK("create basic shapes node graphics pipeline layout", vkCreatePipelineLayout(device, &gfx_pl_ci, nullptr, &bsn_vo.graphics_pipeline_data.desc_buffer.pipeline_layout));

#ifdef _DEBUG
		Utils_SetObjectName(device, VK_OBJECT_TYPE_PIPELINE_LAYOUT, reinterpret_cast<uint64_t>(bsn_vo.graphics_pipeline_data.desc_buffer.pipeline_layout), "BasicShapesNode graphics pipeline layout");
#endif
	}
	else if (descriptor_mode == EDescriptorMode::DescIndex)
	{
	}

	const VkPipelineShaderStageCreateInfo stages[] = {
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_VERTEX_BIT,
			.module = vertex_shader_module,
			.pName = "main",
		},
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
			.module = fragment_shader_module,
			.pName = "main",
		}
	};

	constexpr VkVertexInputBindingDescription ibds[] = {
		{
			.binding = 0,
			.inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
		}
	};

	constexpr VkVertexInputAttributeDescription viads[] = {
		{
			.location = 0,
			.binding = 0,
			.format = VK_FORMAT_R32G32B32_SFLOAT,
			.offset = 0,
		},
		{
			.location = 1,
			.binding = 0,
			.format = VK_FORMAT_R32G32B32_SFLOAT,
			.offset = sizeof(vec3)
		},
		{
			.location = 2,
			.binding = 0,
			.format = VK_FORMAT_R32G32_SFLOAT,
			.offset = sizeof(vec3) + sizeof(vec3)
		}
	};

	const VkPipelineVertexInputStateCreateInfo vias = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = _countof(ibds),
		.pVertexBindingDescriptions = ibds,
		.vertexAttributeDescriptionCount = _countof(viads),
		.pVertexAttributeDescriptions = viads,
	};

	constexpr VkPipelineInputAssemblyStateCreateInfo ias = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
	};

	const VkViewport viewports[] = {
		{},
	};

	const VkRect2D scissors[] = {
		{},
	};

	const VkPipelineViewportStateCreateInfo vs = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = _countof(viewports),
		.pViewports = viewports,
		.scissorCount = _countof(scissors),
		.pScissors = scissors,
	};

	constexpr VkPipelineRasterizationStateCreateInfo rs = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.lineWidth = 1.f,
	};

	constexpr VkPipelineMultisampleStateCreateInfo ms = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
	};

	constexpr VkPipelineDepthStencilStateCreateInfo dss = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		.depthTestEnable = VK_TRUE,
		.depthWriteEnable = VK_TRUE,
		.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
		.minDepthBounds = 0.f,
		.maxDepthBounds = 1.f,
	};

	constexpr VkDynamicState dynamic_states[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
	};

	const VkPipelineDynamicStateCreateInfo ds = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = _countof(dynamic_states),
		.pDynamicStates = dynamic_states
	};

	VkFormat formats[] = {
		VK_FORMAT_R8G8B8A8_UNORM
	};

	const VkPipelineRenderingCreateInfo ri = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = _countof(formats),
		.pColorAttachmentFormats = formats,
		.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT,
	};

	const VkPipelineColorBlendAttachmentState cbas[] = {
		{
			.blendEnable = VK_TRUE,
			.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR,
			.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
			.colorBlendOp = VK_BLEND_OP_ADD,
			.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
			.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
			.alphaBlendOp = VK_BLEND_OP_ADD,
			.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
		}
	};

	VkPipelineColorBlendStateCreateInfo cb = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.attachmentCount = _countof(cbas),
		.pAttachments = cbas,
	};

	const VkGraphicsPipelineCreateInfo gfx_p_ci = {
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &ri,
		.stageCount = _countof(stages),
		.pStages = stages,
		.pVertexInputState = &vias,
		.pInputAssemblyState = &ias,
		.pViewportState = &vs,
		.pRasterizationState = &rs,
		.pMultisampleState = &ms,
		.pDepthStencilState = &dss,
		.pColorBlendState = &cb,
		.pDynamicState = &ds,
		.layout = bsn_vo.graphics_pipeline_data.desc_buffer.pipeline_layout
	};

	VK_CHECK("create basic shapes node graphics pipeline", vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gfx_p_ci, nullptr, &bsn_vo.graphics_pipeline_data.pipeline));

#ifdef _DEBUG
	Utils_SetObjectName(device, VK_OBJECT_TYPE_PIPELINE, reinterpret_cast<uint64_t>(bsn_vo.graphics_pipeline_data.pipeline), "BasicShapesNode graphics pipeline");
#endif

	vkDestroyShaderModule(device, vertex_shader_module, nullptr);
	vkDestroyShaderModule(device, fragment_shader_module, nullptr);
}

void SceneGraph_BasicShapesNode_CubeBuffer_Create(Task& task)
{
	Buffer staging_cube_vertex_buffer = Allocator_Buffer_Create(
		(cube_data.vertices.size() * sizeof(Vertex)),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
		"Cube vertex buffer staging"
	);
	bsn_vo.cube_vertex_buffer = Allocator_Buffer_Create(
		(cube_data.vertices.size() * sizeof(Vertex)),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0,
		"Cube vertex buffer"
	);
	std::memcpy(
		staging_cube_vertex_buffer.allocation_info.allocationInfo.pMappedData,
		cube_data.vertices.data(),
		cube_data.vertices.size() * sizeof(Vertex)
	);

	Buffer staging_cube_index_buffer = Allocator_Buffer_Create(
		(cube_data.indices.size() * sizeof(uint32_t)),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
		"Cube index buffer staging"
	);
	bsn_vo.cube_index_buffer = Allocator_Buffer_Create(
		(cube_data.indices.size() * sizeof(uint32_t)),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0,
		"Cube index buffer"
	);

	std::memcpy(
		staging_cube_index_buffer.allocation_info.allocationInfo.pMappedData,
		cube_data.indices.data(),
		cube_data.indices.size() * sizeof(uint32_t)
	);

	Task_Begin(task);
	Task_CopyBufferToBuffer(task, staging_cube_vertex_buffer, bsn_vo.cube_vertex_buffer);
	Task_CopyBufferToBuffer(task, staging_cube_index_buffer, bsn_vo.cube_index_buffer);
	Task_End(task);
	Task_Submit(task, {}, {});

	const VkSemaphore semaphores[] = {
		Task_Semaphore(task),
	};

	const uint64_t values[] = {
		Task_SemaphoreValue(task)
	};

	const VkSemaphoreWaitInfo wait_info = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
		.semaphoreCount = _countof(semaphores),
		.pSemaphores = semaphores,
		.pValues = values
	};
	vkWaitSemaphores(Device_Device(), &wait_info, UINT64_MAX);

	Allocator_Buffer_Destroy(staging_cube_vertex_buffer);
	Allocator_Buffer_Destroy(staging_cube_index_buffer);
};

void SceneGraph_Create(Task& task)
{
	SceneGraph_BasicShapesNode_GraphicsPipeline_Create();
	SceneGraph_BasicShapesNode_CubeBuffer_Create(task);
}

void SceneGraph_AddBasicShapeNode(ImVec2 position)
{
	basic_shape_nodes.push_back(
		{
			.position = position,
			.node_id = imnodes_id++,
			.input_attr_id = imnodes_id++,
			.output_attr_id = imnodes_id++,
			.shape_names = std::vector{ "Cube", "Sphere" },
			.selected_idx = 0
		}
	);
}

void SceneGraph_AddGLTFNode(ImVec2 position)
{
	gltf_nodes.push_back(
		{
			.position = position,
			.node_id = imnodes_id++,
			.input_attr_id = imnodes_id++,
			.output_attr_id = imnodes_id++,
		}
		);
}

void SceneGraph_Display()
{
	for (auto& bsn : basic_shape_nodes)
	{
		ImNodes::BeginNode(bsn.node_id);
		ImNodes::BeginNodeTitleBar();
		ImGui::Text("Basic Shapes");
		ImNodes::EndNodeTitleBar();

		ImGui::SetNextItemWidth(100);
		if (ImGui::BeginCombo("Shapes", bsn.shape_names.at(bsn.selected_idx)))
		{
			for (size_t s = 0; s < bsn.shape_names.size(); ++s)
			{
				const bool is_selected = (bsn.selected_idx == s);

				if (ImGui::Selectable(bsn.shape_names.at(s), is_selected))
				{
					bsn.selected_idx = s;
				}

				if (is_selected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}

			ImGui::EndCombo();
		}

		ImNodes::BeginOutputAttribute(bsn.output_attr_id);
		ImGui::Text("Mesh");
		ImNodes::EndOutputAttribute();
		ImNodes::EndNode();
	}

	static bool should_show_gltf_file_dialog = false;

	for (const auto& gltf : gltf_nodes)
	{
		ImNodes::BeginNode(gltf.node_id);

		ImNodes::BeginNodeTitleBar();
		ImGui::Text("GLTF");
		ImNodes::EndNodeTitleBar();

		if (ImGui::Button("Load"))
		{
			should_show_gltf_file_dialog = true;
		}

		ImNodes::EndNode();
	}

	if (should_show_gltf_file_dialog)
	{
		IGFD::FileDialogConfig config;
		config.path = ".";


		ImGuiFileDialog::Instance()->openDialog("GLTFDlg", "Choose GLTF File", ".glb,.gltf", config);

		if (ImGuiFileDialog::Instance()->display("GLTFDlg"))
		{
			if (ImGuiFileDialog::Instance()->isOk())
			{
				std::string file_path = ImGuiFileDialog::Instance()->getFilePathName();

				cgltf_options options = {};
				cgltf_data* gltf = {};

				if (cgltf_parse_file(&options, file_path.c_str(), &gltf) != cgltf_result_success ||
					cgltf_load_buffers(&options, gltf, file_path.c_str()) != cgltf_result_success ||
					cgltf_validate(gltf) != cgltf_result_success)
				{
					printf("Could not load cgltf from %s\n", file_path.c_str());
				}
				else
				{
					for (size_t n = 0; n < gltf->nodes_count; ++n)
					{
						cgltf_node* curr_node = gltf->nodes + n;
						GLTFNode::GLTFNode gltf_node = {};

						std::vector<NodeInstance> mesh_instances;
						std::vector<NodeInstance> camera_instances;
						std::vector<NodeInstance> light_instances;

						if (curr_node->mesh)
						{
							NodeInstance mesh_instance = { .node_index = static_cast<uint>(cgltf_mesh_index(gltf, curr_node->mesh)) };
							Utils_GetTransformForGLTFNode(curr_node, mesh_instance.matrix);

							mesh_instances.push_back(mesh_instance);
							++gltf_node.mesh_instances_count;
						}
						else if (curr_node->camera)
						{
							NodeInstance camera_instance = { .node_index = static_cast<uint>(cgltf_camera_index(gltf, curr_node->camera)) };
							Utils_GetTransformForGLTFNode(curr_node, camera_instance.matrix);
							camera_instances.push_back(camera_instance);
							++gltf_node.camera_instances_count;
						}
						else if (curr_node->light)
						{
							NodeInstance light_instance = { .node_index = static_cast<uint>(cgltf_light_index(gltf, curr_node->light)) };
							Utils_GetTransformForGLTFNode(curr_node, light_instance.matrix);
							light_instances.push_back(light_instance);
							++gltf_node.light_instances_count;
						}
					}
				}

				//events.FileOpen.user.data1 = reinterpret_cast<void*>((char*)file_path.c_str());
				//SDL_CHECK(SDL_PushEvent(&events.FileOpen));
			}

			ImGuiFileDialog::Instance()->close();

			should_show_gltf_file_dialog = false;
		}
	}

}

void SceneGraph_Render(VkCommandBuffer cmd_buff)
{
	// traverse each node of scene graph
	// check for flags that will translate to either transfer, compute, graphics
	// record the commands
	// submit
	vkCmdBindPipeline(cmd_buff, VK_PIPELINE_BIND_POINT_GRAPHICS, bsn_vo.graphics_pipeline_data.pipeline);

	VkExtent2D extent = Surface_Extent();

	const VkViewport viewports[] = {
		{
			.width = static_cast<float>(extent.width),
			.height = static_cast<float>(extent.height),
		}
	};
	vkCmdSetViewport(cmd_buff, 0, _countof(viewports), viewports);

	const VkRect2D scissors[] = {
		{
			.extent = extent
		}
	};
	vkCmdSetScissor(cmd_buff, 0, _countof(scissors), scissors);

	for (const auto& bsn : basic_shape_nodes)
	{
		if (bsn.selected_idx == 0) // Cube
		{
			// bind cube data
			const VkBuffer buffers[] = { bsn_vo.cube_vertex_buffer.buffer };
			const VkDeviceSize offsets[] = { 0 };
			const VkDeviceSize sizes[] = { bsn_vo.cube_vertex_buffer.allocation_info.allocationInfo.size };

			const uint64_t mvp = 0;
			const VkPushConstantsInfo pc_info = {
				.sType = VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO,
				.layout = bsn_vo.graphics_pipeline_data.desc_buffer.pipeline_layout,
				.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
				.size = sizeof(BasicShapesNode::BasicShapesNodeVulkanObjects::GraphicsPipelineData::PushConstantRange),
				.pValues = &mvp,
			};

			vkCmdPushConstants2(cmd_buff, &pc_info);
			vkCmdBindVertexBuffers2(cmd_buff, 0, 1, buffers, offsets, sizes, nullptr);
			vkCmdBindIndexBuffer2(cmd_buff, bsn_vo.cube_index_buffer.buffer, 0, cube_data.indices.size() * sizeof(uint32_t), VK_INDEX_TYPE_UINT32);
			vkCmdDrawIndexed(cmd_buff, static_cast<uint32_t>(cube_data.indices.size()), 1, 0, 0, 0);
		}
		else if (bsn.selected_idx == 1) // Sphere
		{
			// bind sphere data
		}
	}
}

void SceneGraph_ConnectAttributes()
{}

void SceneGraph_DisconnectAttributes()
{}

void SceneGraph_BasicShapesNodesGraphicsPipeline_Destroy()
{
	vkDestroyPipeline(Device_Device(), bsn_vo.graphics_pipeline_data.pipeline, nullptr);

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{
		vkDestroyPipelineLayout(Device_Device(), bsn_vo.graphics_pipeline_data.desc_buffer.pipeline_layout, nullptr);
		Allocator_Buffer_Destroy(bsn_vo.graphics_pipeline_data.desc_buffer.buffer);
	}
	else if (descriptor_mode == EDescriptorMode::DescIndex)
	{
	}
}

void SceneGraph_BasicShapesNode_CubeBuffer_Destroy()
{
	Allocator_Buffer_Destroy(bsn_vo.cube_vertex_buffer);
	Allocator_Buffer_Destroy(bsn_vo.cube_index_buffer);
}

void SceneGraph_BasicShapesNodes_Destroy()
{
	SceneGraph_BasicShapesNode_CubeBuffer_Destroy();
	SceneGraph_BasicShapesNodesGraphicsPipeline_Destroy();
}

void SceneGraph_Destroy()
{
	SceneGraph_BasicShapesNodes_Destroy();
}
