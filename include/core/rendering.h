#pragma once
#include "VulkanContext.h"
#include "core/components.h"
#include <functional>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>



class Camera;

class CullingSystem{
private:
    Camera* camera;
    std::vector<Entity*> visibleEntities;

public:
    explicit CullingSystem(Camera* cam) : camera(cam) {}

    void SetCamera(Camera* cam) {camera = cam; };
    void CullScene(const std::vector<Entity*>& allEntities);

    const std::vector<Entity*>& GetVisibleEntities() const {
        return visibleEntities;
    }
};


class Rendergraph {
private:

    struct ImageResource {
        std::string name;
        vk::Format format;
        vk::Extent2D extent;
        vk::ImageUsageFlags usage;
        vk::ImageLayout initialLayout;
        vk::ImageLayout finalLayout;

        vk::raii::Image image           = nullptr;
        vk::raii::DeviceMemory memory   = nullptr;
        vk::raii::ImageView view        = nullptr;


        ImageResource(ImageResource&&) = default;
        ImageResource& operator=(ImageResource&&) = default;
        ImageResource() = default;

        ImageResource Clone(VulkanContext* vkContext) const {
            ImageResource other;
            other.name = name + "_copy";
            other.format = format;
            other.extent = extent;
            other.usage = usage;
            other.initialLayout = initialLayout;
            other.finalLayout = finalLayout;
            
            vkContext->createImage(extent, format, usage, other.image, other.memory);
            vkContext->createImageView(*other.image, format, other.view, vk::ImageAspectFlagBits::eColor);
            
            return other;
        }
    };

    struct Pass {
        std::string name;
        std::vector<std::string> inputs; // Resources this pass reads from
        std::vector<std::string> outputs; // Resources this pass write to
        std::function<void(vk::raii::CommandBuffer&)> executeFunc;
    };

    std::unordered_map<std::string, ImageResource> resources; // All referenced resources
    std::vector<Pass> passes; // All passes in definition order
    std::vector<size_t> executionOrder; // Optimal execution order
    
    // Automatic synchronization management
    std::vector<vk::raii::Semaphore> semaphores;
    std::vector<std::pair<size_t, size_t>> semaphoreSignalWaitPairs; // (signaling pass, awaiting pass)

    uint32_t frameIndex = 0;
    std::vector<vk::raii::Fence> inFlightFences;
    vk::raii::SwapchainKHR swapChain = nullptr;
    
    VulkanContext* vkContext;

    void TransitionImageLayout(vk::raii::CommandBuffer& commandBuffer,
                               vk::Image image,
                               vk::Format format,
                               vk::ImageLayout oldLayout,
                               vk::ImageLayout newLayout);

public:
    explicit Rendergraph(VulkanContext* vkC) : vkContext(vkC){}

    void AddResource(const std::string& name,
                     vk::Format format,
                     vk::Extent2D extent,
                     vk::ImageUsageFlags usage,
                     vk::ImageLayout initialLayout,
                     vk::ImageLayout finalLayout);

    void AddPass(const std::string& name,
                 const std::vector<std::string> inputs,
                 const std::vector<std::string> outputs,
                 std::function<void(vk::raii::CommandBuffer&)> executeFunc);

    void Compile();
    ImageResource* GetResource(const std::string& name);

    void Execute(vk::raii::CommandBuffer& commandBuffer, vk::Queue queue);

    void RenderFrame(vk::Queue graphicsQueue, vk::Queue presentQueue);
};
