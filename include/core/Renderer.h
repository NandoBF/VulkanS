#pragma once
#include "interface/UI.h"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLFW_INCLUDE_VULKAN
#include "core/VulkanContext.h"
#include "core/Swapchain.h"
#include "core/Pipeline.h"
#include "modules/Scene.h"
#include "core/Resources.h"
#include "dev/DebugOverlay.h"
#include "modules/RenderTypes.h"
#include "core/Camera.h"
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


typedef std::vector<std::unique_ptr<Scene>> ScenesVector;

struct UniformBufferObject {
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
};


class Renderer {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    Pipeline* pipeline;
    Pipeline* debugPipeline;

    std::vector<vk::raii::CommandBuffer> commandBuffers;
    std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
    std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
    std::vector<vk::raii::Fence> inFlightFences;


    vk::raii::DescriptorPool descriptorPool         = nullptr;
    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
    std::vector<vk::raii::DescriptorSet> descriptorSets;
    std::unordered_map<Texture*, vk::raii::DescriptorSet> textureDescriptorSets;

    std::vector<vk::raii::Buffer> uniformBuffers;
    std::vector<vk::raii::DeviceMemory> uniformBuffersMemory;
    std::vector<void*> uniformBuffersMapped;

    std::unique_ptr<UIInstance> ui_Instance;

    uint32_t currentFrame = 0;
    uint32_t MAX_FRAMES_IN_FLIGHT = 2;

    std::unique_ptr<Texture> whiteTexture; // Fallback Texture

    vk::raii::DescriptorSet whiteTextureDescriptorSet = nullptr;

    void CreateDescriptorPool();

    void CreateDescriptorSetLayout();
    void CreateDescriptorSets();
    void CreateUniformBuffers();
    void CreateCommandBuffers();
    void CreateSyncObjects();

    void RecordCommandBuffer(std::vector<RenderObject> renderables, std::vector<RenderObject> renderablesDebug, RenderStats& renderStats, Scene* scene);
    void UpdateUniformBuffer(uint32_t currentImage, glm::mat4 camView, glm::mat4 camProj);

    void CreateFallbackTexture();


    /**
     * @brief Checks the cache (textureDescriptorSets) for the texture. If that texture is not cached, it created descriptorSet for it and return the rawHandle for it.
     *
     * @param texture The texture from which the vk::DescriptorSet is needed
     */
    vk::DescriptorSet GetDescriptorSetForTexture(Texture* texture);

public:
    DebugOverlay* debugOverlay = nullptr;
    bool frameBufferResized = false;

    Renderer(VulkanContext* vkC, Swapchain* sc, Pipeline* pipeline, Pipeline* debugPipeline);

    ~Renderer() = default;

    void Draw(GLFWwindow* window, RenderStats& renderStats, const ScenesVector& scenes);
};
