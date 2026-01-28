#pragma once
#if defined (__INTELLISENSE__) || !defined (USE_CPP20_MODULES)
#include "vulkan/vulkan_raii.hpp"
#else
import vulkan_hpp;
#endif


// TODO: Create the definitions for these functions
class VulkanContext {
public:
    vk::raii::Device& device;   // Reference to the logical device 
    vk::raii::PhysicalDevice& physicalDevice; // for mallocs
    vk::raii::CommandPool& commandPool; // needed for copy commands
    vk::raii::Queue& transferQueue;     // actually submit the commands
    
    VulkanContext(vk::raii::Device& ld,
                  vk::raii::PhysicalDevice& pd,
                  vk::raii::CommandPool& cp,
                  vk::raii::Queue& tq)
    : device(ld), physicalDevice(pd), commandPool(cp), transferQueue(tq){}


    void copyBuffer(vk::raii::Buffer& srcBuffer, vk::raii::Buffer& dstBuffer, vk::DeviceSize size);

    void createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties, vk::raii::Buffer& buffer, vk::raii::DeviceMemory& bufferMemory);


    template<typename T>
    void createDeviceLocalBuffer(const std::vector<T>& data,
                                 vk::BufferUsageFlags usage,
                                 vk::raii::Buffer& dstBuffer,
                                 vk::raii::DeviceMemory& dstMemory);

    uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);

    void createImage(vk::Extent2D extent, vk::Format format, vk::ImageUsageFlags usage, vk::raii::Image& image, vk::raii::DeviceMemory& imageMemory);

    void createImageView(vk::Image image, vk::Format format, vk::raii::ImageView& imageView);

};
