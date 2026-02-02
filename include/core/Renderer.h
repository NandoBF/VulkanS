#pragma once
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLFW_INCLUDE_VULKAN
#include "VulkanContext.h"
#include "Swapchain.h"
#include "Pipeline.h"
#include "resources.h"
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


struct UniformBufferObject {
    glm::mat4 model;
    glm::mat4 view;
    glm::mat4 proj;
};


class Renderer {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    Pipeline* pipeline;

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

    uint32_t currentFrame = 0;
    uint32_t MAX_FRAMES_IN_FLIGHT = 2;

    // NOTE: This should be a unique_ptr
    Texture* whiteTexture; // Fallback Texture

    vk::raii::DescriptorSet whiteTextureDescriptorSet = nullptr;
    Mesh* testMesh;

    void CreateDescriptorPool();

    void CreateDescriptorSetLayout();
    void CreateDescriptorSets();
    void CreateUniformBuffers();
    void CreateCommandBuffers();
    void CreateSyncObjects();
    void RecordCommandBuffer();

    void UpdateUniformBuffer(uint32_t currentImage);

    void CreateFallbackTexture();

public:

    Renderer(VulkanContext* vkC, Swapchain* sc, Pipeline* pipeline);

    void Draw(GLFWwindow* window);
};
