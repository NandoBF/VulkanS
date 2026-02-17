#pragma once
#include "Components.h"
#include "VulkanContext.h"
#include "core/Resources.h"
#include "glm/fwd.hpp"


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

    std::vector<Entity*> entities;
    std::vector<DebugEntity*> debugEntities;

    Frustum GetActiveCameraFrustum();
public:

    void GetRenderableObjects(std::vector<RenderObject>& outObjects);
    void GetRenderableDebugObjects(std::vector<RenderObject>& outObjects);
    void AddObject(Entity* entity){entities.push_back(entity);}

    void AddDebugObject(DebugEntity* debugEntity){debugEntities.push_back(debugEntity);}

    Entity* CastRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir, VulkanContext* vkC);

    std::pair<CameraComponent*, TransformComponent*> GetActiveCamera();
    Entity* GetActiveCameraEntity();
};
