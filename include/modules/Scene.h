#pragma once
#include "Components.h"
#include "VulkanContext.h"
#include "core/Resources.h"
#include "dev/LineBatcher.h"
#include "core/VulkanUtils.h"
#include "glm/fwd.hpp"
#include <memory>


struct RenderObject {
    Mesh* mesh;
    uint32_t firstIndex; // Submesh handling
    uint32_t indexCount; // Submesh handling
    uint32_t textureIndex;
    Material* material;
    glm::mat4 transform;
};


class Scene {
private:
    VulkanContext* vkContext;

    std::vector<Entity*> entities;
    std::vector<DebugEntity*> debugEntities;
    std::unique_ptr<LineBatcher> lineBatcher;
    Entity* selectedEntity = nullptr;

    std::vector<Ray> debugRays;

    Frustum GetActiveCameraFrustum();
public:
    Scene(VulkanContext* vkC) : vkContext(vkC){ lineBatcher = std::make_unique<LineBatcher>(vkContext); }

    void GetRenderableObjects(std::vector<RenderObject>& outObjects);
    void GetRenderableDebugObjects(std::vector<RenderObject>& outObjects);
    void AddObject(Entity* entity){entities.push_back(entity);}

    void AddDebugObject(DebugEntity* debugEntity){debugEntities.push_back(debugEntity);}

    Entity* CastRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir);

    std::pair<CameraComponent*, TransformComponent*> GetActiveCamera();
    Entity* GetActiveCameraEntity();
    Entity* GetSelectedEntity(){ return selectedEntity; }

    void AddDebugRay(Ray ray);

    LineBatcher* GetLineBatcher(){ return lineBatcher.get(); }

    void FlushLines(vk::CommandBuffer cmd);
};
