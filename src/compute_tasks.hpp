#pragma once

#include <vector>
#include "vulkan_objects.hpp"

void ComputeTask_Create(uint32_t max_frames_in_flight);
void ComputeTask_Begin();
void ComputeTask_AddImages(const std::vector<Image>& color_targets, const Image& gui_target, const Image& final_image);
void ComputeTask_End();
void ComputeTask_Submit();
void ComputeTask_NextFrame();
void ComputeTask_Destroy();

VkSemaphore ComputeTask_Semaphore();
uint64_t& ComputeTask_SemaphoreValue();

