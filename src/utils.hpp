#pragma once

#include <string>
#include <volk.h>
#include <cgltf.h>
#include <cglm/cglm.h>

#define VK_CHECK(expr) \
    result = expr; \
    if (result != VK_SUCCESS) \
        printf("%s failed with %x at %s:%d\n", #expr, result, __FILE__, __LINE__);

enum EDescriptorMode
{
    DescHeap,
    DescBuffer,
    DescIndex,
};

extern EDescriptorMode descriptor_mode;

inline static VkDeviceSize ALIGNED_SIZE(VkDeviceSize size, VkDeviceSize alignment)
{
    return (size + alignment - 1) & ~(alignment - 1);
}

void Utils_SetObjectName(VkDevice device, VkObjectType type, uint64_t handle, const std::string& name);
void Utils_GetTransformForGLTFNode(const cgltf_node* node, mat4 xform);