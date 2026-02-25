#pragma once
#include "core/Components.h"
#include "dev/SceneUI.h"
#include "core/VulkanContext.h"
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
    std::unique_ptr<SceneUI> interface;

    std::vector<Entity*> entities;
    std::vector<DebugEntity*> debugEntities;
    std::unique_ptr<LineBatcher> lineBatcher;
    Entity* selectedEntity = nullptr;

    std::vector<Ray> debugRays;

    Frustum GetActiveCameraFrustum();
public:
    bool renderDebug = false;
    Scene(VulkanContext* vkC) : vkContext(vkC){ lineBatcher = std::make_unique<LineBatcher>(vkContext); }

    ~Scene() = default;

    void AddInterface(GLFWwindow* window, Swapchain* swapchain);
    void RenderInterface(vk::CommandBuffer cmd);

    /**
     * @brief Fills the vector outObjects with the objects to render
     *
     * @param outObjects Starting empty vector
     */
    void GetRenderableObjects(std::vector<RenderObject>& outObjects);


    /**
     * @brief Fills the vector outObjects with the debug objects to render. These objects are supposed to be rendered in a debug (line primitive) pipeline
     *
     * @param outObjects Starting empty vector 
     */
    void GetRenderableDebugObjects(std::vector<RenderObject>& outObjects);

    /**
     * @brief Add an entity to the scene
     *
     * @param entity the entity to add 
     */
    void AddObject(Entity* entity){entities.push_back(entity);}

    /**
     * @brief Add a debug entity to the scene
     *
     * @param debugEntity the entity to add 
     */
    void AddDebugObject(DebugEntity* debugEntity){debugEntities.push_back(debugEntity);}

    /**
     * @brief Cast a Ray onto the scene, return the first entity hit
     *
     * @param rayOrigin The origin position of the ray
     * @param rayDir The direction the ray is cast in 
     * @return The first entity hit, nullptr if none is hit 
     */
    Entity* CastRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir);

    /**
     * @brief Get a pair with the camera component and the transform component from the active camera having entity
     */
    std::pair<CameraComponent*, TransformComponent*> GetActiveCamera();

    /**
     * @brief Get the entity that owns the currently active camera 
     *
     * @return Entity* 
     */
    Entity* GetActiveCameraEntity();
    Entity* GetSelectedEntity(){ return selectedEntity; }

    /**
     * @brief Adds
     *
     * @param ray 
     */
    void AddDebugRay(Ray ray);

    LineBatcher* GetLineBatcher(){ return lineBatcher.get(); }

    /**
     * @brief Flushes the lines into the renderer. The transform matrix constant must be pushed before executing this so that it doesnt base it off the last transform matrix pushed.
     *
     * @param cmd The command buffer
     */
    void FlushLines(vk::CommandBuffer cmd);


    const std::vector<Entity*> GetEntities() const { return entities; }

    void SelectEntity(Entity* entity){ selectedEntity = entity; }
};
