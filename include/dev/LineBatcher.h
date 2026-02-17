#pragma once
#include <vector>
#include "Pipeline.h"
#include "glm/glm.hpp"
#include "core/VulkanContext.h"
#include "core/Resources.h"


class LineBatcher {
private:
    std::vector<Vertex> m_cpuBuffer;
    std::unique_ptr<DynamicMesh> m_gpuMesh;

    const size_t MAX_LINES = 10000; // just to avoid reallocs every frame

public:

    LineBatcher(VulkanContext* context);

    ~LineBatcher() = default;

    void DrawLine(const glm::vec3& start, const glm::vec3& end, const glm::vec3& color);

    void DrawRay(const glm::vec3& origin, const glm::vec3& dir, float length, const glm::vec3& color);

    void Flush(vk::CommandBuffer cmd);
};
