#pragma once

#include <volk.h>

void TransferTask_Create(uint32_t max_frames_in_flight);
void TransferTask_Begin();
void TransferTask_ChangeImageLayout(
	VkImage image,
	VkImageLayout old_layout, VkImageLayout new_layout,
	VkPipelineStageFlags2 src_stage_mask, VkAccessFlags2 src_access_mask,
	VkPipelineStageFlags2 dst_stage_mask, VkAccessFlags2 dst_access_mask
);
void TransferTask_End();
void TransferTask_Submit();
void TransferTask_NextFrame();
void TransferTask_Destroy();

VkSemaphore TransferTask_Semaphore();
uint64_t& TransferTask_SemaphoreValue();
