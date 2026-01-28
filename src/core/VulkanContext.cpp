#include "core/VulkanContext.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_structs.hpp>


template<typename T>
void VulkanContext::createDeviceLocalBuffer(
                             const std::vector<T>& data,
                             vk::BufferUsageFlags usage,
                             vk::raii::Buffer& dstBuffer,
                             vk::raii::DeviceMemory& dstMemory)
{

    vk::DeviceSize bufferSize = sizeof(data[0]) * data.size();

    vk::raii::Buffer stagingBuffer = nullptr;
    vk::raii::DeviceMemory stagingBufferMemory = nullptr;

    createBuffer(bufferSize, 
                 vk::BufferUsageFlagBits::eTransferSrc,
                 vk::MemoryPropertyFlagBits::eHostVisible |
                 vk::MemoryPropertyFlagBits::eHostCoherent,
                 stagingBuffer, stagingBufferMemory);

    void* dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
    memcpy(dataStaging, data.data(), static_cast<size_t>(bufferSize));

    createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferDst | usage, vk::MemoryPropertyFlagBits::eDeviceLocal, dstBuffer, dstMemory);

    copyBuffer(stagingBuffer, dstBuffer, bufferSize);


}

void VulkanContext::createImage(vk::Extent2D extent, vk::Format format, vk::ImageUsageFlags usage, vk::raii::Image& image, vk::raii::DeviceMemory& imageMemory){
    vk::ImageCreateInfo imageInfo;
    imageInfo.setImageType(vk::ImageType::e2D)
        .setFormat(format)
        .setExtent({extent.width, extent.height, 1})
        .setMipLevels(1)
        .setArrayLayers(1)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setTiling(vk::ImageTiling::eOptimal)
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setInitialLayout(vk::ImageLayout::eUndefined);
    
    image = device.createImage(imageInfo);

    // allocate memory for the image
    vk::MemoryRequirements memReq = image.getMemoryRequirements();
    vk::MemoryAllocateInfo allocInfo;
    allocInfo.setAllocationSize(memReq.size)
        .setMemoryTypeIndex(findMemoryType(memReq.memoryTypeBits,
                                                      vk::MemoryPropertyFlagBits::eDeviceLocal));

    imageMemory = device.allocateMemory(allocInfo);
    image.bindMemory(*imageMemory, 0);
}

void VulkanContext::createImageView(vk::Image image, vk::Format format, vk::raii::ImageView& imageView){
    vk::ImageViewCreateInfo viewInfo;

    viewInfo.setImage(image)
        .setViewType(vk::ImageViewType::e2D)
        .setFormat(format)
        .setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});

    imageView = device.createImageView(viewInfo);
}

