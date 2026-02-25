#include "dev/LineBatcher.h"
#include "core/VulkanContext.h"
#include <memory>


LineBatcher::LineBatcher(VulkanContext* vkC){
    m_gpuMesh = std::make_unique<DynamicMesh>("DebugLines", vkC, MAX_LINES * 2, sizeof(Vertex));
    m_cpuBuffer.reserve(MAX_LINES * 2);
}



void LineBatcher::DrawLine(const glm::vec3& start, const glm::vec3& end, const glm::vec3& color){
    m_cpuBuffer.push_back({ start, color, glm::vec3(0.0f, 1.0f, 0.0f), {0,0} });
    m_cpuBuffer.push_back({ end, color, glm::vec3(0.0f, 1.0f, 0.0f), {0,0} });
}



void LineBatcher::DrawRay(const glm::vec3& origin, const glm::vec3& dir, float length, const glm::vec3& color){
    DrawLine(origin, origin + (dir * length), color);
}


void LineBatcher::Flush(vk::CommandBuffer cmd){
    if(m_cpuBuffer.empty()) return;

    m_gpuMesh->UpdateBuffer(m_cpuBuffer.data(), m_cpuBuffer.size() * sizeof(Vertex), m_cpuBuffer.size());
    
    m_gpuMesh->Render(cmd);
    m_cpuBuffer.clear();
}
