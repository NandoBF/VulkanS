#pragma once
#include "core/VulkanContext.h"
#include <vulkan/vulkan_raii.hpp>






class Swapchain {
private:
    VulkanContext* vkContext;

    void CreateSwapChain(GLFWwindow* window);
    void CreateImageViews();
    void CreateDepthResources();

    vk::Format FindSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features);
    vk::Format FindDepthFormat();

public:
    vk::raii::SwapchainKHR swapChain = nullptr;
    std::vector<vk::Image> swapChainImages;
    std::vector<vk::raii::ImageView> swapChainImageViews;
    vk::Format swapChainImageFormat = vk::Format::eUndefined;
    vk::Extent2D swapChainExtent;

    vk::raii::Image depthImage                  = nullptr;
    vk::raii::DeviceMemory depthImageMemory     = nullptr; 
    vk::raii::ImageView depthImageView          = nullptr;

    uint32_t imageIndex;
    uint32_t minImageCount;

    Swapchain(VulkanContext* vkContext, GLFWwindow* window);
    ~Swapchain() = default;

    void Recreate(GLFWwindow* window);
    void Cleanup();
    

};
