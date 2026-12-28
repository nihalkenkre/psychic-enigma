#pragma once

#include <vector>
#include <volk.h> 
#include <string>
#include "vulkan_objects.hpp"

struct RendererTask {
	VkCommandPool command_pool;
	std::vector<VkCommandBuffer> command_buffers;
	std::vector<VkSemaphore> semaphores;
	std::vector<uint64_t> semaphore_values;

	VkQueue queue;
	uint32_t queue_family_index;

	uint32_t max_frames_in_flight;
	uint32_t current_frame;
};

void RendererTask_Create(RendererTask& task, VkQueue queue, const uint32_t queue_family_index, const uint32_t max_frames_in_flight, const std::string& name);
void RendererTask_AddImages_Create();
VkCommandBuffer RendererTask_CommandBuffer(const RendererTask& task);
VkSemaphore RendererTask_Semaphore(const RendererTask& task);
uint64_t& RendererTask_SemaphoreValue(RendererTask& task);
void RendererTask_Begin(RendererTask& task);
void RendererTask_BeginRenderPass(const RendererTask& task, const std::vector<Image>& color_targets, const Image& depth_target, const VkRect2D render_area);
void RendererTask_RenderSceneGraph(const RendererTask& task);
void RendererTask_EndRenderPass(const RendererTask& task);
void RendererTask_BeginGUIRenderPass(const RendererTask& task, const Image& gui_target, const VkRect2D render_area);
void RendererTask_RenderGUI(const RendererTask& task);
void RendererTask_EndGUIRenderPass(const RendererTask& task);
void RendererTask_AddImages(const RendererTask& task, const std::vector<Image>& image, const Image& gui_target, const Image& final_image);
void RendererTask_BlitImageToSwapchain(const RendererTask& task, const VkImage src_image, const VkImageLayout src_image_layout);
void RendererTask_ChangeImageLayout(
	const RendererTask& task,
	VkImage image,
	VkImageLayout old_layout, VkImageLayout new_layout,
	VkPipelineStageFlags2 src_stage_mask, VkAccessFlags2 src_access_mask,
	VkPipelineStageFlags2 dst_stage_mask, VkAccessFlags2 dst_access_mask
);
void RendererTask_CopyBufferToBuffer(const RendererTask& task, const Buffer src_buffer, const Buffer dst_buffer);
void RendererTask_End(const RendererTask& task);
void RendererTask_Submit(RendererTask& task, std::vector<VkSemaphoreSubmitInfo> wait_sem_infos, std::vector<VkSemaphoreSubmitInfo> sig_sem_infos);
void RendererTask_Present(RendererTask& task);
void RendererTask_NextFrame(RendererTask& task);
void RendererTask_AddImages_Destroy();
void RendererTask_Destroy(const RendererTask& task);
