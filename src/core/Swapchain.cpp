#include "core/Swapchain.h"
#include "GLFW/glfw3.h"
#include <iostream>
#include <limits>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>


vk::Format chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats);
vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities, GLFWwindow* window);
vk::PresentModeKHR chooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes);


Swapchain::Swapchain(VulkanContext* vkC, GLFWwindow* window)
: vkContext(vkC){

    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }

    CreateSwapChain(window);
    CreateImageViews();
    CreateDepthResources();
}


void Swapchain::CreateSwapChain(GLFWwindow* window){
    vk::raii::PhysicalDevice physicalDevice = vkContext->physicalDevice;
    vk::SurfaceKHR surface = vkContext->surface;

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    auto surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(surface);
    swapChainImageFormat = chooseSwapSurfaceFormat(physicalDevice.getSurfaceFormatsKHR(surface));
    swapChainExtent = chooseSwapExtent(surfaceCapabilities, window);
    minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
    minImageCount = ( surfaceCapabilities.maxImageCount > 0 && minImageCount > surfaceCapabilities.maxImageCount ) ? surfaceCapabilities.maxImageCount : minImageCount;

    if(surfaceCapabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()){
        swapChainExtent = surfaceCapabilities.currentExtent;
    } else {
        vk::Extent2D actualExtent = {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
        swapChainExtent = actualExtent;
    }


    vk::SwapchainCreateInfoKHR swapChainCreateInfo;
    swapChainCreateInfo.setFlags(vk::SwapchainCreateFlagsKHR())
        .setSurface(surface)
        .setMinImageCount(minImageCount)
        .setImageFormat(swapChainImageFormat).setImageColorSpace(vk::ColorSpaceKHR::eSrgbNonlinear)
        .setImageExtent(swapChainExtent).setImageArrayLayers(1).setImageUsage(vk::ImageUsageFlagBits::eColorAttachment)
        .setImageSharingMode(vk::SharingMode::eExclusive)
        .setPreTransform(surfaceCapabilities.currentTransform).setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque)
        .setPresentMode(chooseSwapPresentMode(physicalDevice.getSurfacePresentModesKHR(surface)))
        .setClipped(true).setOldSwapchain(nullptr);
    this->swapChain = vk::raii::SwapchainKHR(vkContext->device, swapChainCreateInfo);
    this->swapChainImages = swapChain.getImages();
    //std::cout << "Swap chain created " << swapChainImages.size() << std::endl;
}


void Swapchain::CreateImageViews(){

    swapChainImageViews.clear(); 

    vk::ImageViewCreateInfo imageViewCreateInfo;
    imageViewCreateInfo.setViewType(vk::ImageViewType::e2D).setFormat(swapChainImageFormat)
        .setSubresourceRange(vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0,1,0,1));

    for (auto image : swapChainImages) {
        imageViewCreateInfo.image = image;
        swapChainImageViews.emplace_back(vkContext->device, imageViewCreateInfo);
    }
}


void Swapchain::CreateDepthResources(){
    vk::Format depthFormat = FindDepthFormat();
    vkContext->createImage(swapChainExtent, depthFormat, vk::ImageUsageFlagBits::eDepthStencilAttachment, depthImage, depthImageMemory, 1);
    vkContext->createImageView(depthImage, depthFormat, depthImageView, vk::ImageAspectFlagBits::eDepth, 1); 
}

vk::Format Swapchain::FindSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features){
    for(const auto format : candidates) {
        vk::FormatProperties props = vkContext->physicalDevice.getFormatProperties(format);
        if (tiling == vk::ImageTiling::eLinear && 
            (props.linearTilingFeatures & features) == features) {
            return format;
        }

        if (tiling == vk::ImageTiling::eOptimal && 
            (props.optimalTilingFeatures & features) == features) {
            return format;
        } 
    }

    throw std::runtime_error("Failed to find supported format!");
}


vk::Format Swapchain::FindDepthFormat(){
    return FindSupportedFormat(
        {vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint},
        vk::ImageTiling::eOptimal,
        vk::FormatFeatureFlagBits::eDepthStencilAttachment
    );
}


void Swapchain::Recreate(GLFWwindow* window){
    int width = 0; int height = 0;
    glfwGetFramebufferSize(window, &width, &height);

    while(width == 0 || height == 0){
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }
    vkContext->device.waitIdle();

    Cleanup();

    CreateSwapChain(window);
    CreateImageViews();
    CreateDepthResources();
}

void Swapchain::Cleanup(){
    depthImageView.clear();
    depthImage.clear();
    depthImageMemory.clear();

    swapChainImageViews.clear();

    swapChain.clear();
}



// Helper functions
vk::Format chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats) {
    const auto formatIt = std::ranges::find_if(availableFormats,
    [](const auto& format) {
        return format.format == vk::Format::eB8G8R8A8Srgb &&
               format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
    });
    return formatIt != availableFormats.end() ? formatIt->format : availableFormats[0].format;
}


vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities, GLFWwindow* window){
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
        return capabilities.currentExtent;
    }
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    if (width == 0 || height == 0) {
        return vk::Extent2D{1, 1}; 
    }

    return {
        std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
        std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height),
    };
} 


vk::PresentModeKHR chooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes){
    for(const auto& availablePresentMode : availablePresentModes){
        if (availablePresentMode == vk::PresentModeKHR::eMailbox) {
            return availablePresentMode;
        }
    }

    return vk::PresentModeKHR::eFifo;
}



