#include "utils.hpp"


namespace {
	VkResult result = VK_SUCCESS;
}

void Utils_SetObjectName(VkDevice device, VkObjectType type, uint64_t handle, const std::string& name)
{
	const VkDebugUtilsObjectNameInfoEXT name_info = {
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
		.objectType = type,
		.objectHandle = handle,
		.pObjectName = name.c_str(),
	};

	VK_CHECK(vkSetDebugUtilsObjectNameEXT(device, &name_info));
}

void Utils_GetTransformForGLTFNode(const cgltf_node* node, mat4 xform)
{
	glm_mat4_identity(xform);

	if (node == nullptr)
		return;

	if (node->has_matrix)
	{
		glm_mat4_make(node->matrix, xform);
	}
	else
	{
		if (node->has_translation)
		{
			vec3 translation;
			glm_vec3_make(node->translation, translation);
			glm_translate(xform, translation);
		}

		if (node->has_rotation)
		{
			versor rot_quat;
			glm_quat_make(node->rotation, rot_quat);
			vec3 axis;
			glm_quat_axis(rot_quat, axis);
			glm_rotate(xform, glm_quat_angle(rot_quat), axis);
		}

		if (node->has_scale)
		{
			vec3 scale;
			glm_vec3_make(node->scale, scale);
			glm_scale(xform, scale);
		}
	}

	mat4 parent_xform;
	Utils_GetTransformForGLTFNode(node->parent, parent_xform);

	glm_mat4_mul(xform, parent_xform, xform);
}
