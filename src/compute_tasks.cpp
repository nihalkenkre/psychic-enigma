#include "compute_tasks.hpp"
#include "graphics_tasks.hpp"
#include "transfer_tasks.hpp"
#include "tasks.hpp"

#include "utils.hpp"
#include "vulkan_objects.hpp"

#include <array>

struct AddImages {
	struct PushConstantRange {
		uint32_t image_width;
		uint32_t image_height;
		uint32_t image_count;
	};

	VkPipeline pipeline;

	// Heap
	struct DescHeap {
		Buffer buffer;
	};

	// Buffer
	struct DescBuffer {
		Buffer buffer;
		VkPipelineLayout pipeline_layout;
		VkDescriptorSetLayout desc_set_layout;
		VkDeviceSize desc_set_layout_size;
		std::array<VkDeviceSize, 3> desc_binding_offsets;
	};

	//// Indexing
	//struct DescIndexing {
	//	VkDescriptorPool desc_pool;
	//	VkDescriptorSet desc_set;
	//	VkPipelineLayout pipeline_layout;
	//	VkDescriptorSetLayout desc_set_layout;
	//};

	union {
		DescHeap desc_heap;
		DescBuffer desc_buffer;
		//DescIndexing desc_indexing;
	};

	uint8_t max_color_targets = 10;
};

struct CopyImageToSwapchain {
	struct PushConstantRange {
		uint32_t image_width;
		uint32_t image_height;
	};

	VkPipeline pipeline;

	// Heap
	struct DescHeap {
		Buffer buffer;
	};

	// Buffer
	struct DescBuffer {
		Buffer buffer;
		VkPipelineLayout pipeline_layout;
		VkDescriptorSetLayout desc_set_layout;
		VkDeviceSize desc_set_layout_size;
	};

	//// Indexing
	//struct DescIndexing {
	//	VkDescriptorPool desc_pool;
	//	VkDescriptorSet desc_set;
	//	VkPipelineLayout pipeline_layout;
	//	VkDescriptorSetLayout desc_set_layout;
	//};

	union {
		DescHeap desc_heap;
		DescBuffer desc_buffer;
		//DescIndexing desc_indexing;
	};
};

static AddImages add_images = {};
static CopyImageToSwapchain copy_image_to_swapchain = {};

static std::vector<Image> _color_targets;
static Image _gui_target;

static Task compute_task = {};

void ComputeTask_AddImages_Create(const std::vector<Image>& color_targets, const Image& gui_target, const Image& final_image)
{
	const VkDevice device = Device_Device();
	VkShaderModule shader_module = VK_NULL_HANDLE;

	std::string shader_path = std::string(SDL_GetBasePath()).append("shaders\\glsl\\add_images.comp.glsl.spv");

	SDL_IOStream* io_stream = SDL_IOFromFile(shader_path.c_str(), "rb");
	size_t code_size = 0;
	uint32_t* code = reinterpret_cast<uint32_t*>(SDL_LoadFile_IO(io_stream, &code_size, true));

	const VkShaderModuleCreateInfo create_info = {
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = static_cast<size_t>(code_size),
		.pCode = code,
	};

	VK_CHECK("create add images shader module", vkCreateShaderModule(device, &create_info, nullptr, &shader_module));
	SDL_free(code);

	const VkPipelineShaderStageCreateInfo stage_create_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_COMPUTE_BIT,
		.module = shader_module,
		.pName = "main",
	};

	VkPipelineCreateFlags2CreateInfo pipeline_create_flags = {
		   .sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
	};

	VkComputePipelineCreateInfo pipeline_create_info = {
		.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
		.stage = stage_create_info,
	};

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
		VkPhysicalDeviceDescriptorHeapPropertiesEXT desc_heap_props = PhysicalDeviceData_DescHeapProps();

		VkDeviceSize desc_size = ALIGNED_SIZE(desc_heap_props.imageDescriptorSize, desc_heap_props.imageDescriptorAlignment);
		VkDeviceSize total_heap_size = max(
			ALIGNED_SIZE(desc_heap_props.imageDescriptorSize, desc_heap_props.imageDescriptorAlignment) * (color_targets.size() + 1),
			desc_heap_props.minResourceHeapReservedRange
		);

		add_images.desc_heap.buffer = Allocator_Buffer_Create(
			total_heap_size, VK_BUFFER_USAGE_DESCRIPTOR_HEAP_BIT_EXT,
			VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
			"add images descriptor heap"
		);

		pipeline_create_flags.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
		pipeline_create_info.pNext = &pipeline_create_flags;
		VK_CHECK("create AddImages pipeline", vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr, &add_images.pipeline));

		//VkDeviceSize offset = 0;

		//// color targets
		//for (const auto& color_target : color_targets)
		//{
		//	const VkImageViewCreateInfo iv_ci = {
		//		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		//		.image = color_target.image,
		//		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		//		.format = VK_FORMAT_R32G32B32A32_SFLOAT,
		//		.components = VK_COMPONENT_SWIZZLE_IDENTITY,
		//		.subresourceRange = {
		//			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		//			.levelCount = 1,
		//			.layerCount = 1,
		//		}
		//	};

		//	const VkImageDescriptorInfoEXT data = {
		//		.sType = VK_STRUCTURE_TYPE_IMAGE_DESCRIPTOR_INFO_EXT,
		//		.pView = &iv_ci,
		//		.layout = VK_IMAGE_LAYOUT_GENERAL,
		//	};

		//	const VkResourceDescriptorInfoEXT resources = {
		//		.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT,
		//		.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
		//		.data = &data,
		//	};

		//	void* addr = reinterpret_cast<void*>(reinterpret_cast<uint64_t>(add_images.desc_heap.buffer.allocation_info.allocationInfo.pMappedData) + offset);
		//	VkHostAddressRangeEXT host_addr_rng = {
		//		.address = addr,
		//		.size = desc_size,
		//	};

		//	VK_CHECK("write resource descriptors", vkWriteResourceDescriptorsEXT(Device_Device(), 1, &resources, &host_addr_rng));
		//	offset += desc_size;
		//}

		//// gui target
		//VkImageViewCreateInfo iv_ci = {
		//	.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		//	.image = gui_target.image,
		//	.viewType = VK_IMAGE_VIEW_TYPE_2D,
		//	.format = VK_FORMAT_R32G32B32A32_SFLOAT,
		//	.components = VK_COMPONENT_SWIZZLE_IDENTITY,
		//	.subresourceRange = {
		//		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		//		.levelCount = 1,
		//		.layerCount = 1,
		//	}
		//};

		//const VkImageDescriptorInfoEXT data = {
		//	.sType = VK_STRUCTURE_TYPE_IMAGE_DESCRIPTOR_INFO_EXT,
		//	.pView = &iv_ci,
		//	.layout = VK_IMAGE_LAYOUT_GENERAL,
		//};

		//const VkResourceDescriptorInfoEXT resources = {
		//	.sType = VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT,
		//	.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
		//	.data = &data,
		//};
		//void* addr = reinterpret_cast<void*>(reinterpret_cast<uint64_t>(add_images.desc_heap.buffer.allocation_info.allocationInfo.pMappedData) + offset);
		//VkHostAddressRangeEXT host_addr_rng = {
		//	.address = addr,
		//	.size = desc_size,
		//};

		//VK_CHECK("write resource descriptors", vkWriteResourceDescriptorsEXT(Device_Device(), 1, &resources, &host_addr_rng));
		//offset += desc_size;

		//// final image
		//iv_ci.image = final_image.image;

		//addr = reinterpret_cast<void*>(reinterpret_cast<uint64_t>(add_images.desc_heap.buffer.allocation_info.allocationInfo.pMappedData) + offset);
		//host_addr_rng.address = addr;
		//host_addr_rng.size = desc_size;

		//VK_CHECK("write resource descriptors", vkWriteResourceDescriptorsEXT(Device_Device(), 1, &resources, &host_addr_rng));
		//offset += desc_size;
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{
		const VkDescriptorSetLayoutBinding bindings[] = {
				{
					.binding = 0,
					.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
				},
				{
					.binding = 1,
					.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
					.descriptorCount = 1,
					.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
				},
				{
					.binding = 2,
					.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
					.descriptorCount = add_images.max_color_targets,
					.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
				},
		};

		constexpr VkDescriptorBindingFlags binding_flags[] = { 0, 0, VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT };

		const VkDescriptorSetLayoutBindingFlagsCreateInfo dsl_bf_ci = {
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
			.bindingCount = _countof(binding_flags),
			.pBindingFlags = binding_flags,
		};

		const VkDescriptorSetLayoutCreateInfo dsl_ci = {
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
			.pNext = &dsl_bf_ci,
			.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT,
			.bindingCount = _countof(bindings),
			.pBindings = bindings,
		};

		VK_CHECK("create add images desc set layout", vkCreateDescriptorSetLayout(device, &dsl_ci, nullptr, &add_images.desc_buffer.desc_set_layout));

		constexpr VkPushConstantRange pc_rng = {
			.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
			.size = sizeof(AddImages::PushConstantRange)
		};

		const VkPipelineLayoutCreateInfo pl_ci = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
			.setLayoutCount = 1,
			.pSetLayouts = &add_images.desc_buffer.desc_set_layout,
			.pushConstantRangeCount = 1,
			.pPushConstantRanges = &pc_rng,
		};
		VK_CHECK("create add images pipeline layout", vkCreatePipelineLayout(device, &pl_ci, nullptr, &add_images.desc_buffer.pipeline_layout));

		pipeline_create_flags.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_BUFFER_BIT_EXT;
		pipeline_create_info.pNext = &pipeline_create_flags;
		pipeline_create_info.layout = add_images.desc_buffer.pipeline_layout;
		VK_CHECK("create add images pipeline", vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr, &add_images.pipeline));

		VkDeviceSize desc_set_layout_size = 0;
		vkGetDescriptorSetLayoutSizeEXT(device, add_images.desc_buffer.desc_set_layout, &desc_set_layout_size);

		VkDeviceSize binding_0_offset = 0;
		vkGetDescriptorSetLayoutBindingOffsetEXT(device, add_images.desc_buffer.desc_set_layout, 0, &binding_0_offset);
		VkDeviceSize binding_1_offset = 0;
		vkGetDescriptorSetLayoutBindingOffsetEXT(device, add_images.desc_buffer.desc_set_layout, 1, &binding_1_offset);
		VkDeviceSize binding_2_offset = 0;
		vkGetDescriptorSetLayoutBindingOffsetEXT(device, add_images.desc_buffer.desc_set_layout, 2, &binding_2_offset);

		add_images.desc_buffer.desc_binding_offsets = { binding_0_offset, binding_1_offset, binding_2_offset };
		add_images.desc_buffer.buffer = Allocator_Buffer_Create(
			desc_set_layout_size,
			VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT,
			VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
			"AddImages desc buffer"
		);
#ifdef _DEBUG
		Utils_SetObjectName(device, VK_OBJECT_TYPE_PIPELINE_LAYOUT, reinterpret_cast<uint64_t>(add_images.desc_buffer.pipeline_layout), "AddImages pipeline layout");
#endif
	}
	else if (descriptor_mode == EDescriptorMode::DescIndex)
	{

	}

	_color_targets = color_targets;
	_gui_target = gui_target;
	vkDestroyShaderModule(device, shader_module, nullptr);
}

void ComputeTask_AddImages()
{
	VkCommandBuffer cmd_buff = Task_CommandBuffer(compute_task);
	vkCmdBindPipeline(cmd_buff, VK_PIPELINE_BIND_POINT_COMPUTE, add_images.pipeline);

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
		const VkBindHeapInfoEXT bind_info = {
			.sType = VK_STRUCTURE_TYPE_BIND_HEAP_INFO_EXT,
			.heapRange = {
				.address = add_images.desc_heap.buffer.device_address,
				.size = add_images.desc_heap.buffer.allocation_info.allocationInfo.size,
			},
			.reservedRangeSize = add_images.desc_heap.buffer.allocation_info.allocationInfo.size,
		};

		const AddImages::PushConstantRange pc = {
			.image_width = Surface_Extent().width,
			.image_height = Surface_Extent().height,
			.image_count = static_cast<uint32_t>(_color_targets.size()) + 1 + 1,
		};

		const VkPushDataInfoEXT push_data = {
			.sType = VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT,
			.data = {
				.address = &pc,
				.size = sizeof(AddImages::PushConstantRange),
			}
		};

		vkCmdBindResourceHeapEXT(cmd_buff, &bind_info);
		vkCmdPushDataEXT(cmd_buff, &push_data);
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{

	}
	else if (descriptor_mode == EDescriptorMode::DescIndex)
	{

	}

	vkCmdDispatch(cmd_buff, Surface_Extent().width / 32 + 1, Surface_Extent().height / 32 + 1, 1);

	const VkMemoryBarrier2 mem_barr = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
		.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
		.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT,
	};

	const VkDependencyInfo dep_info = {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.memoryBarrierCount = 1,
		.pMemoryBarriers = &mem_barr,
	};

	vkCmdPipelineBarrier2(cmd_buff, &dep_info);
}

void ComputeTask_AddImages_Destroy()
{
	VkDevice device = Device_Device();
	vkDestroyPipeline(device, add_images.pipeline, nullptr);

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
		Allocator_Buffer_Destroy(add_images.desc_heap.buffer);
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{
		Allocator_Buffer_Destroy(add_images.desc_buffer.buffer);
		vkDestroyPipelineLayout(device, add_images.desc_buffer.pipeline_layout, nullptr);
	}
	else if (descriptor_mode == EDescriptorMode::DescIndex)
	{

	}
}

void ComputeTask_CopyImageToSwapchain_Create()
{
	VkShaderModule shader_module = VK_NULL_HANDLE;

	std::string shader_path = std::string(SDL_GetBasePath()).append("shaders\\glsl\\copy_image_to_swapchain.comp.glsl.spv");

	SDL_IOStream* io_stream = SDL_IOFromFile(shader_path.c_str(), "rb");
	size_t code_size = 0;
	uint32_t* code = reinterpret_cast<uint32_t*>(SDL_LoadFile_IO(io_stream, &code_size, true));

	const VkShaderModuleCreateInfo create_info = {
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = static_cast<size_t>(code_size),
		.pCode = code,
	};

	VK_CHECK("create copy image shader module", vkCreateShaderModule(Device_Device(), &create_info, nullptr, &shader_module));
	SDL_free(code);

	const VkPipelineShaderStageCreateInfo stage_create_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_COMPUTE_BIT,
		.module = shader_module,
		.pName = "main",
	};

	const VkPipelineCreateFlags2CreateInfo pipeline_create_flags = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
		.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT,
	};

	const VkComputePipelineCreateInfo pipeline_create_info = {
		.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
		.pNext = &pipeline_create_flags,
		.stage = stage_create_info,
	};

	VK_CHECK("create copy image pipeline", vkCreateComputePipelines(Device_Device(), VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr, &copy_image_to_swapchain.pipeline));

	if (descriptor_mode == EDescriptorMode::DescHeap)
	{
		VkPhysicalDeviceDescriptorHeapPropertiesEXT desc_heap_props = PhysicalDeviceData_DescHeapProps();
		copy_image_to_swapchain.desc_heap.buffer = Allocator_Buffer_Create(
			max(2 * ALIGNED_SIZE(desc_heap_props.imageDescriptorSize, desc_heap_props.imageDescriptorAlignment), desc_heap_props.minResourceHeapReservedRange),
			VK_BUFFER_USAGE_DESCRIPTOR_HEAP_BIT_EXT,
			VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
			"copy image to swapchain descriptor heap"
		);
	}
	else if (descriptor_mode == EDescriptorMode::DescBuffer)
	{
	}
	else
	{
	}

	vkDestroyShaderModule(Device_Device(), shader_module, nullptr);
}

static uint32_t swapchain_image_index = 0;

uint32_t ComputeTask_SwapchainIndex()
{
	return swapchain_image_index;
}

void ComputeTask_BlitImageToSwapchain(const VkImage src_image, const VkImageLayout src_image_layout)
{
	const VkAcquireNextImageInfoKHR acq_info = {
		.sType = VK_STRUCTURE_TYPE_ACQUIRE_NEXT_IMAGE_INFO_KHR,
		.swapchain = Swapchain_Swapchain(),
		.timeout = 0,
		.semaphore = Swapchain_AcqSigSem(),
		.deviceMask = 1,
	};

	VK_CHECK("acq next frame index", vkAcquireNextImage2KHR(Device_Device(), &acq_info, &swapchain_image_index));

	Task_ChangeImageLayout(
		compute_task,
		src_image, src_image_layout, src_image_layout,
		VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT
	);

	Task_ChangeImageLayout(
		compute_task, Swapchain_Image(swapchain_image_index),
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
		VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT_KHR, 0,
		VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT
	);

	const VkImageBlit2 region = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
		.srcSubresource = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.layerCount = 1,
		},
		.srcOffsets = { {},{ .x = static_cast<int32_t>(Surface_Extent().width), .y = static_cast<int32_t>(Surface_Extent().height), .z = 1 } },
		.dstSubresource = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.layerCount = 1,
		},
		.dstOffsets = { {},{ .x = static_cast<int32_t>(Surface_Extent().width), .y = static_cast<int32_t>(Surface_Extent().height), .z = 1 } },
	};

	VkBlitImageInfo2 blit_image_info = {
		.sType = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
		.srcImage = src_image,
		.srcImageLayout = src_image_layout,
		.dstImage = Swapchain_Image(swapchain_image_index),
		.dstImageLayout = VK_IMAGE_LAYOUT_GENERAL,
		.regionCount = 1,
		.pRegions = &region,
	};

	vkCmdBlitImage2(Task_CommandBuffer(compute_task), &blit_image_info);
}

void ComputeTask_CopyImageToSwapchain_Destroy()
{
	vkDestroyPipeline(Device_Device(), copy_image_to_swapchain.pipeline, nullptr);
	Allocator_Buffer_Destroy(copy_image_to_swapchain.desc_heap.buffer);
}

void ComputeTask_Create(uint32_t max_frames_in_flight)
{
	Task_Create(compute_task, Device_Compute_Queue(), PhysicalDeviceData_ComputeQueueFamilyIndex(), max_frames_in_flight, "compute task");
}

void ComputeTask_Begin()
{
	Task_Begin(compute_task);
}

void ComputeTask_End()
{
	Task_End(compute_task);
}

void ComputeTask_Submit()
{
	const std::vector<VkSemaphoreSubmitInfo> wait_sem_infos = {
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = GraphicsTask_Semaphore(),
			.value = GraphicsTask_SemaphoreValue(),
			.stageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
		},
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = ComputeTask_Semaphore(),
			.value = ComputeTask_SemaphoreValue(),
			.stageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
		},
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = Swapchain_AcqSigSem(),
			.stageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
		}
	};

	const std::vector<VkSemaphoreSubmitInfo> sig_sem_infos = {
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = ComputeTask_Semaphore(),
			.value = ++ComputeTask_SemaphoreValue(),
			.stageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
		},
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = Swapchain_PrsntWaitSem(),
			.stageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
		}
	};

	//printf("compute submit\n");
	//printf("graphics sem value: %lld compute sem value: %lld\n", wait_sem_infos.at(0).value, wait_sem_infos.at(1).value);
	Task_Submit(compute_task, wait_sem_infos, sig_sem_infos);
}

void ComputeTask_NextFrame()
{
	Task_NextFrame(compute_task);
	Swapchain_NextFrame();
}

void ComputeTask_Destroy()
{
	Task_Destroy(compute_task);
	ComputeTask_CopyImageToSwapchain_Destroy();
	ComputeTask_AddImages_Destroy();
}

VkSemaphore ComputeTask_Semaphore()
{
	return Task_Semaphore(compute_task);
}

uint64_t& ComputeTask_SemaphoreValue()
{
	return Task_SemaphoreValue(compute_task);
}
