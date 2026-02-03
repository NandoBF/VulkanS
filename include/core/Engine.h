#pragma once
#define GLFW_INCLUDE_VULKAN
#define STB_IMAGE_IMPLEMENTATION
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include "Renderer.h"
#include "VulkanContext.h"
#include "Swapchain.h"
#include "vulkan/vulkan_raii.hpp"
#include <memory>
#include <GLFW/glfw3.h>



class Engine {
private:

    std::unique_ptr<VulkanContext> vkContext; 
    std::unique_ptr<Swapchain> swapchain;
    std::unique_ptr<Pipeline> pipeline;
    std::unique_ptr<Renderer> renderer;

    // TODO: Implement everything in this paragraph
    std::unique_ptr<ResourceManager> resourceManager;

    GLFWwindow* window; // TODO: you know what
    void InitWindow();

public:
    bool frameBufferResized;
    void Init();
    void Render();


    // NOTE: DO NOT FREE THIS POINTER YOU FUCKING IDIOT
    ResourceManager* GetResourceManager(){ return resourceManager.get(); }
};
