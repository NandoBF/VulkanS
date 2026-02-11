#pragma once
#include <vulkan/vulkan_raii.hpp>
#include "core/Resources.h"
#include "core/Camera.h"

namespace vkUtils{

    bool readFile(const std::string& filename, std::vector<char>& output);
    BoundingBox CreateWorldAABB(const BoundingBox localBounds, const glm::mat4& model);

    bool IsAABBInFrustum(const Frustum& frustum, const BoundingBox& box);

}
