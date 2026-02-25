#pragma once
#if defined (__INTELLISENSE__) || !defined (USE_CPP20_MODULES)
#include "vulkan/vulkan_raii.hpp"
#else
import vulkan_hpp;
#endif

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};


const std::vector<const char*> deviceExtensions = {
    vk::KHRSwapchainExtensionName,
    vk::KHRSpirv14ExtensionName,
    vk::KHRSynchronization2ExtensionName,
    vk::KHRCreateRenderpass2ExtensionName
};



class VulkanContext {
private:
    void CreateInstance();
    void SetupDebugMessenger();
    void CreateSurface(GLFWwindow* window);
    void PickPhysicalDevice();
    void CreateLogicalDevice();
    void CreateCommandPool();


public:
    // Ensure correct order so that Vulkan doesnt shit itself
    vk::raii::Context context;
    vk::raii::Instance instance = nullptr;

    // Device
    vk::raii::Device device = nullptr;   // Reference to the logical device 
    vk::raii::PhysicalDevice physicalDevice = nullptr; // for mallocs

    // Core
    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
    vk::raii::SurfaceKHR surface                    = nullptr;

    
    // Queue
    vk::raii::Queue graphicsQueue = nullptr;
    vk::raii::Queue presentQueue = nullptr;
    uint32_t graphicsIndex = ~0;
    uint32_t presentIndex = ~0;
    
    vk::raii::CommandPool commandPool = nullptr; // needed for copy commands
    
    VulkanContext(){};

    void Init(GLFWwindow* window);


    vk::raii::CommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(vk::raii::CommandBuffer& commandBuffer);

    void copyBuffer(vk::raii::Buffer& srcBuffer, vk::raii::Buffer& dstBuffer, vk::DeviceSize size);

    void copyBufferToImage(const vk::raii::Buffer& buffer, vk::raii::Image& image, uint32_t width, uint32_t height);

    void createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties, vk::raii::Buffer& buffer, vk::raii::DeviceMemory& bufferMemory);


    template<typename T>
    void createDeviceLocalBuffer(const std::vector<T>& data,
                                 vk::BufferUsageFlags usage,
                                 vk::raii::Buffer& dstBuffer,
                                 vk::raii::DeviceMemory& dstMemory);

    uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);

    void createImage(vk::Extent2D extent, vk::Format format, vk::ImageUsageFlags usage, vk::raii::Image& image, vk::raii::DeviceMemory& imageMemory, uint32_t mipLevels=1);

    void createImageView(vk::Image image, vk::Format format, vk::raii::ImageView& imageView, vk::ImageAspectFlags aspectFlags=vk::ImageAspectFlagBits::eColor, uint32_t mipLevels=1);

    void transition_image_layout(
        vk::Image image,
        vk::ImageLayout oldLayout,
        vk::ImageLayout newLayout,
        vk::AccessFlags2 srcAccessMask,
        vk::AccessFlags2 dstAccessMask,
        vk::PipelineStageFlags2 srcStageMask,
        vk::PipelineStageFlags2 dstStageMask,
        vk::ImageAspectFlags imageAspectFlags,
        vk::CommandBuffer currentBuffer,
        uint32_t mipLevels
    );

    void generateMipmaps(vk::raii::Image& image, vk::Format imageFormat, int32_t width, int32_t height, uint32_t mipLevels);

};
