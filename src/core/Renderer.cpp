#include "Renderer.h"
#include "Swapchain.h"
#include "VulkanContext.h"
#include "resources.h"
#include <iostream>
#include <utility>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <chrono>



void transition_image_layout(
    vk::Image image,
    vk::ImageLayout oldLayout,
    vk::ImageLayout newLayout,
    vk::AccessFlags2 srcAccessMask,
    vk::AccessFlags2 dstAccessMask,
    vk::PipelineStageFlags2 srcStageMask,
    vk::PipelineStageFlags2 dstStageMask,
    vk::ImageAspectFlags imageAspectFlags,
    vk::CommandBuffer currentBuffer
);




Renderer::Renderer(VulkanContext* vkC, Swapchain* sc, Pipeline* pipeline)
: vkContext(vkC), swapchain(sc), pipeline(pipeline){

    this->testMesh = new Mesh("viking_room.obj", vkContext); 
    testMesh->DoLoad();

    CreateUniformBuffers();
    CreateDescriptorPool();
    CreateDescriptorSets(); 
    CreateCommandBuffers(); 
    CreateSyncObjects();
    //RecordCommandBuffer();
}


void Renderer::Draw(GLFWwindow* window){

    auto fenceResult = vkContext->device.waitForFences(*inFlightFences[currentFrame], vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        throw std::runtime_error("failed to wait for fence");
    }

    auto acquireResult = swapchain->swapChain.acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[currentFrame], nullptr);
    vk::Result result = acquireResult.first;
    swapchain->imageIndex = acquireResult.second;


    // recreate swap chain when it becomes incompatible with the surface
    if (result == vk::Result::eErrorOutOfDateKHR) {
        swapchain->Recreate(window);
        return;
    }

    // can still be used but the surface doesnt match exactly
    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
        throw std::runtime_error("Failed to acquire swap chain image!");
    }

    // reset only if we are actually doing something
    vkContext->device.resetFences(*inFlightFences[currentFrame]);

    UpdateUniformBuffer(currentFrame);

    commandBuffers[currentFrame].reset();
    RecordCommandBuffer();

    vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);

    const vk::SubmitInfo submitInfo(
                                1, 
                                &*presentCompleteSemaphores[currentFrame],
                                &waitDestinationStageMask,
                                1,
                                &*commandBuffers[currentFrame],
                                1,
                                &*renderFinishedSemaphores[swapchain->imageIndex]);

    vkContext->graphicsQueue.submit(submitInfo, *inFlightFences[currentFrame]);

    const vk::PresentInfoKHR presentInfoKHR(1, &*renderFinishedSemaphores[swapchain->imageIndex], 1, &*swapchain->swapChain, &(swapchain->imageIndex));
    result = vkContext->presentQueue.presentKHR(presentInfoKHR);

    // NOTE: How tf do I do this
    // if (result == vk::Result::eErrorOutOfDateKHR ||
    //     result == vk::Result::eSuboptimalKHR ||
    //     frameBufferResized) {
    //     frameBufferResized = false;
    //     RecreateSwapChain();
    // }

    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;

}



void Renderer::UpdateUniformBuffer(uint32_t currentImage){
    static auto startTime = std::chrono::high_resolution_clock::now();
    auto currentTime = std::chrono::high_resolution_clock::now();
    float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

    UniformBufferObject ubo;
    ubo.model = rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    ubo.view = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0., 0., 0.), glm::vec3(0., 0., 1.));
    ubo.proj = glm::perspective(glm::radians(45.0f),
                                static_cast<float>(swapchain->swapChainExtent.width) / static_cast<float>(swapchain->swapChainExtent.height),
                                0.1f, // near plane
                                10.0f // far plane
                                );
    ubo.proj[1][1] *= -1;

    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}



void Renderer::CreateDescriptorPool(){
    std::array poolSize {
        vk::DescriptorPoolSize(vk::DescriptorType::eUniformBuffer, MAX_FRAMES_IN_FLIGHT),
        vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler, MAX_FRAMES_IN_FLIGHT)
    };

    vk::DescriptorPoolCreateInfo poolInfo(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, MAX_FRAMES_IN_FLIGHT, poolSize.size(), poolSize.data());

    descriptorPool = vk::raii::DescriptorPool(vkContext->device, poolInfo);
}

void Renderer::CreateDescriptorSetLayout(){
    std::array bindings = {
    vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr)
    //vk::DescriptorSetLayoutBinding(1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr)
    };


    vk::DescriptorSetLayoutCreateInfo layoutInfo({}, bindings.size(), bindings.data());
    descriptorSetLayout = vk::raii::DescriptorSetLayout(vkContext->device, layoutInfo);
}



void Renderer::CreateDescriptorSets(){
    CreateDescriptorSetLayout();

    std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *descriptorSetLayout);
    vk::DescriptorSetAllocateInfo allocInfo(descriptorPool,
                                            static_cast<uint32_t>(layouts.size()),
                                            layouts.data());
    descriptorSets.clear();
    descriptorSets = vkContext->device.allocateDescriptorSets(allocInfo);

    for(size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vk::DescriptorBufferInfo bufferInfo(uniformBuffers[i], 0, sizeof(UniformBufferObject));

        vk::WriteDescriptorSet descriptorWrite;
        descriptorWrite.setDstSet(descriptorSets[i])
            .setDstBinding(0).setDstArrayElement(0).setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eUniformBuffer)
            .setPBufferInfo(&bufferInfo);

        std::array descriptorWrites{
            descriptorWrite
        };

        vkContext->device.updateDescriptorSets(descriptorWrites, {});
    }
}

void Renderer::CreateUniformBuffers(){

    uniformBuffers.clear();
    uniformBuffersMemory.clear();
    uniformBuffersMapped.clear();

    for(size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
        vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
        vk::raii::Buffer buffer({});
        vk::raii::DeviceMemory bufferMem({});
        vkContext->createBuffer(bufferSize, vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, buffer, bufferMem);

        uniformBuffers.emplace_back(std::move(buffer));
        uniformBuffersMemory.emplace_back(std::move(bufferMem));
        uniformBuffersMapped.emplace_back(uniformBuffersMemory[i].mapMemory(0, bufferSize));
    }
}


void Renderer::CreateCommandBuffers(){
    commandBuffers.clear();

    vk::CommandBufferAllocateInfo allocInfo;
    allocInfo.setCommandPool(vkContext->commandPool)
        .setLevel(vk::CommandBufferLevel::ePrimary).setCommandBufferCount(MAX_FRAMES_IN_FLIGHT);

    commandBuffers = vk::raii::CommandBuffers(vkContext->device, allocInfo); 
}

void Renderer::CreateSyncObjects(){
        assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && inFlightFences.empty());

        for(size_t i = 0; i < swapchain->swapChainImages.size(); i++){
            renderFinishedSemaphores.emplace_back(vkContext->device, vk::SemaphoreCreateInfo());
        }

        for(size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++){
            presentCompleteSemaphores.emplace_back(vkContext->device, vk::SemaphoreCreateInfo());
            inFlightFences.emplace_back(vkContext->device, vk::FenceCreateInfo(vk::FenceCreateFlagBits::eSignaled));
        }
}


// TODO: Decide on where to place the vertex and index buffer bindings
// NOTE: Verify pointers
void Renderer::RecordCommandBuffer(){

    auto &commandBuffer = commandBuffers[currentFrame];

    commandBuffer.begin( {} );
    transition_image_layout( 
        swapchain->swapChainImages[swapchain->imageIndex],
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,
        {},
        vk::AccessFlagBits2::eColorAttachmentWrite,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::ImageAspectFlagBits::eColor,
        commandBuffer
    );

    // new transition for depth image
    transition_image_layout(
        swapchain->depthImage,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthAttachmentOptimal,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::ImageAspectFlagBits::eDepth,
        commandBuffer
    );

    vk::ClearValue clearColor = vk::ClearColorValue(1.0f, 0.0f, 0.0f, 1.0f);
    vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);
    vk::RenderingAttachmentInfo attachmentInfo;
    attachmentInfo.setImageView(swapchain->swapChainImageViews[swapchain->imageIndex])
        .setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
        .setLoadOp(vk::AttachmentLoadOp::eClear)
        .setStoreOp(vk::AttachmentStoreOp::eStore)
        .setClearValue(clearColor);

    vk::RenderingAttachmentInfo depthAttachmentInfo;
    depthAttachmentInfo.setImageView(swapchain->depthImageView)
        .setImageLayout(vk::ImageLayout::eDepthAttachmentOptimal)
        .setLoadOp(vk::AttachmentLoadOp::eClear)
        .setStoreOp(vk::AttachmentStoreOp::eDontCare)
        .setClearValue(clearDepth);

    vk::RenderingInfo renderingInfo;
    renderingInfo.setRenderArea(vk::Rect2D({0,0}, swapchain->swapChainExtent))
        .setLayerCount(1)
        .setColorAttachmentCount(1)
        .setPColorAttachments(&attachmentInfo)
        .setPDepthAttachment(&depthAttachmentInfo);


 

    commandBuffer.beginRendering(renderingInfo);

    // binds
    testMesh->Bind(commandBuffer);


    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline->graphicsPipeline);
    //commandBuffer.bindVertexBuffers(0, *vertexBuffer, {0});
    //commandBuffer.bindIndexBuffer(*indexBuffer, 0, vk::IndexType::eUint32);

    commandBuffer.setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(swapchain->swapChainExtent.width), static_cast<float>(swapchain->swapChainExtent.height), 0.0f, 1.0f));
    commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), swapchain->swapChainExtent));

    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 0, *descriptorSets[currentFrame], nullptr);

    testMesh->Render(commandBuffer);
    //commandBuffer.drawIndexed(indices.size(), 1, 0, 0, 0);

    commandBuffer.endRendering();

    transition_image_layout(
        swapchain->swapChainImages[swapchain->imageIndex],
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::ImageLayout::ePresentSrcKHR,
        vk::AccessFlagBits2::eColorAttachmentWrite,
        {},
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eBottomOfPipe,
        vk::ImageAspectFlagBits::eColor,
        commandBuffer 
    );


    commandBuffer.end();
}





// Helper functions
void transition_image_layout(
    vk::Image image,
    vk::ImageLayout oldLayout,
    vk::ImageLayout newLayout,
    vk::AccessFlags2 srcAccessMask,
    vk::AccessFlags2 dstAccessMask,
    vk::PipelineStageFlags2 srcStageMask,
    vk::PipelineStageFlags2 dstStageMask,
    vk::ImageAspectFlags imageAspectFlags,
    vk::CommandBuffer currentBuffer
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
        .setSubresourceRange(vk::ImageSubresourceRange(imageAspectFlags, 0,1,0,1));

    vk::DependencyInfo dependencyInfo;
    dependencyInfo.setDependencyFlags({})
        .setImageMemoryBarrierCount(1)
        .setPImageMemoryBarriers(&barrier);

    currentBuffer.pipelineBarrier2(dependencyInfo);
}

