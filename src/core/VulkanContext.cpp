#include "core/VulkanContext.h"
#include <iostream>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <vulkan/vulkan_structs.hpp>

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

uint32_t findQueueFamilies(vk::raii::PhysicalDevice physicalDevice);
static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity, 
    vk::DebugUtilsMessageTypeFlagsEXT type, 
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData, 
    void *);




vk::raii::CommandBuffer VulkanContext::beginSingleTimeCommands() {
    vk::CommandBufferAllocateInfo allocInfo(commandPool, vk::CommandBufferLevel::ePrimary, 1);
    vk::raii::CommandBuffer commandBuffer = std::move(device.allocateCommandBuffers(allocInfo).front());

    vk::CommandBufferBeginInfo beginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);
    commandBuffer.begin(beginInfo);

    return commandBuffer;
}


void VulkanContext::endSingleTimeCommands(vk::raii::CommandBuffer& commandBuffer){
    commandBuffer.end();
    vk::SubmitInfo submitInfo;
    submitInfo.setCommandBufferCount(1).setPCommandBuffers(&*commandBuffer);
    graphicsQueue.submit(submitInfo, nullptr);
    graphicsQueue.waitIdle();
}





void VulkanContext::Init(GLFWwindow* window){
    CreateInstance();
    SetupDebugMessenger();
    CreateSurface(window);
    PickPhysicalDevice();
    CreateLogicalDevice();
    CreateCommandPool();
}






/**
 * @brief Creates a Vulkan Instance using the requires validation layers and glfw extensions
 */
void VulkanContext::CreateInstance(){
    constexpr vk::ApplicationInfo appInfo(
        "First Engine",
        VK_MAKE_VERSION(1, 0, 0),
        "No Engine",
        VK_MAKE_VERSION(1, 0, 0),
        vk::ApiVersion14
    );

    // Layers job
    std::vector<char const*> requiredLayers;
    if(enableValidationLayers) {
        requiredLayers.assign(validationLayers.begin(), validationLayers.end());
    }
    
    // Check if supported by the vulkan implementation
    auto layerProperties = context.enumerateInstanceLayerProperties();
    if(std::ranges::any_of(requiredLayers, [&layerProperties](auto const& requiredLayer){
        return std::ranges::none_of(layerProperties,
                                    [requiredLayer](auto const& layerProperty)
                                    { return strcmp(layerProperty.layerName, requiredLayer) == 0; });
    }))
    {
        throw std::runtime_error("One or more required layers are not supported!");
    }

    // get required instance from glfw
    uint32_t glfwExtensionCount = 0;
    auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

    if (enableValidationLayers) {
        extensions.push_back(vk::EXTDebugUtilsExtensionName);
    }

    // check if its supported by the vulkan implementation 
    auto extensionProperties = context.enumerateInstanceExtensionProperties();
    for(uint32_t i = 0; i < glfwExtensionCount; ++i){
        if(std::ranges::none_of(extensionProperties,
                                [glfwExtension = glfwExtensions[i]](auto const& extensionProperty)
                                {return strcmp(extensionProperty.extensionName, glfwExtension) == 0; }))
        {
            throw std::runtime_error("Required GLFW extension not supported: " + std::string(glfwExtensions[i]));
        }
    }

    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo             = &appInfo;
    createInfo.enabledLayerCount            = static_cast<uint32_t>(requiredLayers.size());
    createInfo.ppEnabledLayerNames          = requiredLayers.data();
    createInfo.enabledExtensionCount        = extensions.size();
    createInfo.ppEnabledExtensionNames      = extensions.data();

    instance = vk::raii::Instance(context, createInfo);
}



/**
 * @brief Sets up de debug messenger so that error messages are more verbose
 */
void VulkanContext::SetupDebugMessenger(){
    std::cout << "Validation Layers: " << enableValidationLayers << std::endl;
    if(!enableValidationLayers) return;

    vk::DebugUtilsMessageSeverityFlagsEXT severityFlags( vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError );
    vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags( vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation );

    vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT;
    debugUtilsMessengerCreateInfoEXT.messageSeverity = severityFlags;
    debugUtilsMessengerCreateInfoEXT.messageType = messageTypeFlags;
    debugUtilsMessengerCreateInfoEXT.pfnUserCallback = &debugCallback;

    debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
}



/**
 * @brief Creates a vulkan surface, attempting to create it first onto a temporary variable
 *
 * @param window The GLFW window
 */
void VulkanContext::CreateSurface(GLFWwindow* window){
    VkSurfaceKHR _surface;
    if(glfwCreateWindowSurface(*instance, window, nullptr, &_surface) != 0){
        throw std::runtime_error("Failed to create window surface");
    }
    surface = vk::raii::SurfaceKHR(instance, _surface);
}


void VulkanContext::PickPhysicalDevice(){
    std::vector<vk::raii::PhysicalDevice> devices = instance.enumeratePhysicalDevices();
    const auto devIter = std::ranges::find_if(devices,[&](auto const& device){
        auto queueFamilies = device.getQueueFamilyProperties();
        bool isSuitable = device.getProperties().apiVersion >= VK_API_VERSION_1_3;

        const auto qfpIter = std::ranges::find_if(queueFamilies,
        [](vk::QueueFamilyProperties const & qfp){
            return (qfp.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0); 
        });
        isSuitable = isSuitable && (qfpIter != queueFamilies.end());
        auto extensions = device.enumerateDeviceExtensionProperties();
        bool found = true;

        for(auto const& extension : deviceExtensions){
            auto extensionIter = std::ranges::find_if(extensions, [extension](auto const& ext){ return strcmp(ext.extensionName, extension) == 0; });
            found = found && extensionIter != extensions.end();
        }
        isSuitable = isSuitable && found;

        if (isSuitable) {
            physicalDevice = device;
        }
        return isSuitable;
    });

    if(devIter == devices.end()){
        throw std::runtime_error("Failed to find a suitable GPU");
    }
}


void VulkanContext::CreateLogicalDevice()
{
    std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();
    graphicsIndex = findQueueFamilies(physicalDevice);


    // determine a QueueFamily that supports present
    auto presentIndex = physicalDevice.getSurfaceSupportKHR(graphicsIndex, *surface) ? graphicsIndex : static_cast<uint32_t>(queueFamilyProperties.size());
    if (presentIndex == queueFamilyProperties.size()) {
        // Doesnt support? Look for another family
        for (size_t i = 0; i < queueFamilyProperties.size(); i++ ) {
            if ((queueFamilyProperties[i].queueFlags & vk::QueueFlagBits::eGraphics) &&
                physicalDevice.getSurfaceSupportKHR(static_cast<uint32_t>(i), *surface)) 
            {
                graphicsIndex = static_cast<uint32_t>( i );
                presentIndex = graphicsIndex;
                break;
            }
        }
        if (presentIndex == queueFamilyProperties.size()) {
            // Nothing supports graphics and present? Look for one that supports present
            for(size_t i = 0; i < queueFamilyProperties.size(); i++){
                if (physicalDevice.getSurfaceSupportKHR(static_cast<uint32_t>( i ), *surface)) {
                    presentIndex = static_cast<uint32_t>( i );
                    break;
                }
            }
        }
    }
    if ((graphicsIndex == queueFamilyProperties.size()) || (presentIndex == queueFamilyProperties.size())) {
        throw std::runtime_error("Could not find a queue for graphics or present -> terminating");
    }

    vk::StructureChain<
    vk::PhysicalDeviceFeatures2, 
    vk::PhysicalDeviceVulkan11Features,
    vk::PhysicalDeviceVulkan13Features, 
    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
    > featureChain(
        vk::PhysicalDeviceFeatures2()
            .setFeatures(vk::PhysicalDeviceFeatures().setFillModeNonSolid(true)),

        vk::PhysicalDeviceVulkan11Features()
            .setShaderDrawParameters(true),

        vk::PhysicalDeviceVulkan13Features()
            .setDynamicRendering(true)
            .setSynchronization2(true),

        vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT()
            .setExtendedDynamicState(true)
    );

    float queuePriority = 0.5;
    vk::DeviceQueueCreateInfo deviceQueueCreateInfo; 
    deviceQueueCreateInfo.queueFamilyIndex = graphicsIndex;
    deviceQueueCreateInfo.queueCount = 1;
    deviceQueueCreateInfo.pQueuePriorities = &queuePriority;

    vk::DeviceCreateInfo deviceCreateInfo;
    deviceCreateInfo.setPNext(&featureChain.get<vk::PhysicalDeviceFeatures2>())
        .setQueueCreateInfoCount(1)
        .setPQueueCreateInfos(&deviceQueueCreateInfo)
        .setEnabledExtensionCount(static_cast<uint32_t>(deviceExtensions.size()))
        .setPpEnabledExtensionNames(deviceExtensions.data());

    device = vk::raii::Device(physicalDevice, deviceCreateInfo);
    graphicsQueue = vk::raii::Queue(device, graphicsIndex, 0);
    presentQueue = vk::raii::Queue(device, presentIndex, 0);
}



void VulkanContext::CreateCommandPool(){
    vk::CommandPoolCreateInfo poolInfo;
    poolInfo.setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer)
        .setQueueFamilyIndex(graphicsIndex);

    commandPool = vk::raii::CommandPool(device, poolInfo);
}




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

void VulkanContext::createImage(vk::Extent2D extent, vk::Format format, vk::ImageUsageFlags usage, vk::raii::Image& image, vk::raii::DeviceMemory& imageMemory, uint32_t mipLevels){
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
        .setInitialLayout(vk::ImageLayout::eUndefined)
        .setMipLevels(mipLevels);
    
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

void VulkanContext::createImageView(vk::Image image, vk::Format format, vk::raii::ImageView& imageView, vk::ImageAspectFlags aspectFlags, uint32_t mipLevels){
    vk::ImageViewCreateInfo viewInfo;

    viewInfo.setImage(image)
        .setViewType(vk::ImageViewType::e2D)
        .setFormat(format)
        .setSubresourceRange({aspectFlags, 0, mipLevels, 0, 1});

    imageView = device.createImageView(viewInfo);
}




// Helper Functions

uint32_t findQueueFamilies(vk::raii::PhysicalDevice physicalDevice) {
    std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

    auto graphicsQueueFamilyProperty =
      std::find_if( queueFamilyProperties.begin(),
                    queueFamilyProperties.end(),
                    []( vk::QueueFamilyProperties const & qfp ) { return qfp.queueFlags & vk::QueueFlagBits::eGraphics; } );

    return static_cast<uint32_t>( std::distance( queueFamilyProperties.begin(), graphicsQueueFamilyProperty ) );
}


static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, 
                                                      vk::DebugUtilsMessageTypeFlagsEXT type, 
                                                      const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData, 
                                                      void *)
{
        if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError || severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
        {
            std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
        }

        return vk::False;
}



void VulkanContext::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties, vk::raii::Buffer& buffer, vk::raii::DeviceMemory& bufferMemory){

    vk::BufferCreateInfo bufferInfo({}, size, usage, vk::SharingMode::eExclusive);
    buffer = vk::raii::Buffer(device, bufferInfo);
    vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();
    vk::MemoryAllocateInfo allocInfo(memRequirements.size, findMemoryType(memRequirements.memoryTypeBits, properties));
    bufferMemory = vk::raii::DeviceMemory(device, allocInfo);
    buffer.bindMemory(*bufferMemory, 0);

}


void VulkanContext::copyBuffer(vk::raii::Buffer& srcBuffer, vk::raii::Buffer& dstBuffer, vk::DeviceSize size){


    vk::CommandBufferAllocateInfo allocInfo(commandPool, vk::CommandBufferLevel::ePrimary, 1);
    vk::raii::CommandBuffer commandCopyBuffer = std::move(device.allocateCommandBuffers(allocInfo).front());

    vk::CommandBufferBeginInfo beginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);
    commandCopyBuffer.begin(beginInfo);


    commandCopyBuffer.copyBuffer(srcBuffer, dstBuffer, vk::BufferCopy(0, 0, size));

    commandCopyBuffer.end();
    vk::SubmitInfo submitInfo;
    submitInfo.setCommandBufferCount(1).setPCommandBuffers(&*commandCopyBuffer);
    graphicsQueue.submit(submitInfo, nullptr);
    graphicsQueue.waitIdle();
}


uint32_t VulkanContext::findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties){
    vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();
    for(uint32_t i = 0; i < memProperties.memoryTypeCount; i++){
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) { // check if bit is set to 1
            return i;
        }
    }

    throw std::runtime_error("Failed to find suitable memory type.");
}


void VulkanContext::transition_image_layout(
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
){


    vk::ImageMemoryBarrier2 barrier;
    barrier.setSrcStageMask(srcStageMask)
        .setSrcAccessMask(srcAccessMask)
        .setDstStageMask(dstStageMask)
        .setDstAccessMask(dstAccessMask)
        .setOldLayout(oldLayout)
        .setNewLayout(newLayout)
        .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
        .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
        .setImage(image)
        .setSubresourceRange(vk::ImageSubresourceRange(imageAspectFlags, 0, mipLevels,0,1));

    vk::DependencyInfo dependencyInfo;
    dependencyInfo.setDependencyFlags({})
        .setImageMemoryBarrierCount(1)
        .setPImageMemoryBarriers(&barrier);

    currentBuffer.pipelineBarrier2(dependencyInfo);
}




void VulkanContext::copyBufferToImage(const vk::raii::Buffer& buffer, vk::raii::Image& image, uint32_t width, uint32_t height) {
    auto commandBuffer = beginSingleTimeCommands();

    vk::BufferImageCopy region(0, 0, 0,
                               vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1),
                               {0,0,0},
                               {width, height, 1});

    commandBuffer.copyBufferToImage(buffer, image, vk::ImageLayout::eTransferDstOptimal, {region});
    endSingleTimeCommands(commandBuffer);
}


// TODO: Generate mipmaps outside runtime!
void VulkanContext::generateMipmaps(vk::raii::Image& image, vk::Format imageFormat, int32_t width, int32_t height, uint32_t mipLevels){

    // check if the image format supports linear blit-ing
    vk::FormatProperties formatProperties = physicalDevice.getFormatProperties(imageFormat);
    if(!(formatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eSampledImageFilterLinear)){
        throw std::runtime_error("Texture image format does not support linear blitting! Cannot create mipmaps");
    }


    std::unique_ptr<vk::raii::CommandBuffer> commandBuffer = std::make_unique<vk::raii::CommandBuffer>(beginSingleTimeCommands());

    vk::ImageMemoryBarrier barrier(
        vk::AccessFlagBits::eTransferWrite,     // src mask
        vk::AccessFlagBits::eTransferRead,      // dst mask
        vk::ImageLayout::eTransferDstOptimal,   // old layout
        vk::ImageLayout::eTransferSrcOptimal,   // new layout
        vk::QueueFamilyIgnored,
        vk::QueueFamilyIgnored,
        *image
    );

    barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;
    barrier.subresourceRange.levelCount = 1;

    int32_t mipWidth = width;
    int32_t mipHeight = height;

    for(uint32_t i = 1; i < mipLevels; i++){
        barrier.subresourceRange.baseMipLevel = i - 1;
        barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
        barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
        barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
        
        commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

        vk::ArrayWrapper1D<vk::Offset3D, 2> offsets, dstOffsets;
        offsets[0] = vk::Offset3D(0, 0, 0);
        offsets[1] = vk::Offset3D(mipWidth, mipHeight, 1);
        dstOffsets[0] = vk::Offset3D(0,0);
        dstOffsets[1] = vk::Offset3D(
            mipWidth > 1 ? mipWidth / 2 : 1,
            mipHeight > 1 ? mipHeight / 2 : 1,
            1);
        vk::ImageBlit blit({}, offsets, {}, dstOffsets);
        blit.srcSubresource = vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, i - 1, 0, 1);
        blit.dstSubresource = vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, i, 0, 1);

        commandBuffer->blitImage(image, vk::ImageLayout::eTransferSrcOptimal, image, vk::ImageLayout::eTransferDstOptimal, {blit}, vk::Filter::eLinear); // NOTE: Needs to be submitted to a queue with graphics capabilities

        barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
        barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
        barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
        barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

        commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

        if(mipWidth > 1) mipWidth /= 2;
        if(mipHeight > 1) mipHeight /= 2; 
    }

    barrier.subresourceRange.baseMipLevel = mipLevels - 1;
    barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
    barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
    barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

    commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

    endSingleTimeCommands(*commandBuffer.get());
}
