#include "core/rendering.h"
#include "VulkanContext.h"
#include <unordered_map>
#include <iostream>
#include <typeindex>
#include <string>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <vulkan/vulkan_structs.hpp>


// // Culling Class
// // HACK: Pointer chasing due to calling GetComponenet in loop. Try to optimize
// void CullingSystem::CullScene(const std::vector<Entity*>& allEntities){
//     visibleEntities.clear();
//
//     if(!camera) return;
//
//     Frustum frustum = camera->GetFrustum();
//
//     for(auto entity : allEntities){
//         if (!entity->IsActive()) return;
//
//         auto meshComponent = entity->GetComponent<MeshComponent>();
//         if(!meshComponent) return;
//
//         auto transformComponent = entity->GetComponent<TransformComponent>();
//         if(!transformComponent) return;
//
//         // Get Bounding Box
//         BoundingBox boundingBox = meshComponent->GetBoundingBox();
//
//         // Transform bounding box by entity transform
//         boundingBox.Transform(transformComponent->GetTransformMatrix());
//
//         if(frustum.Intersects(boundingBox)){
//             visibleEntities.push_back(entity);
//         }
//     }
// }

// Rendergraph class


void Rendergraph::AddResource(const std::string& name,
                 vk::Format format,
                 vk::Extent2D extent,
                 vk::ImageUsageFlags usage,
                 vk::ImageLayout initialLayout,
                 vk::ImageLayout finalLayout){
    ImageResource resource;
    resource.name = name;
    resource.format = format;
    resource.extent = extent;
    resource.usage = usage;
    resource.initialLayout = initialLayout;
    resource.finalLayout = finalLayout;

    resources[resource.name] = std::move(resource);
}


void Rendergraph::AddPass(const std::string& name,
             const std::vector<std::string> inputs,
             const std::vector<std::string> outputs,
             std::function<void(vk::raii::CommandBuffer&)> executeFunc){
    Pass pass;
    pass.name = name;
    pass.inputs = inputs;
    pass.outputs = outputs;
    pass.executeFunc = executeFunc;

    passes.push_back(pass);
}

// Rendergraph compilation - transforms descriptions into executable pipeline
void Rendergraph::Compile(){
    
    // Dependency graph construction. Bidirectional Dependency relationship
    // Each pass knows what it depends on and what depends on it
    std::vector<std::vector<size_t>> dependencies(passes.size()); // Each pass's dependencies
    std::vector<std::vector<size_t>> dependents(passes.size()); // what depends on each pass


    // Which resource each pass produces
    std::unordered_map<std::string, size_t> resourceWriters;

    // Analyze each pass to determine data flow relationships
    for (size_t i = 0; i < passes.size(); i++){
        const auto& pass = passes[i];

        // process input dependencies
        for (const auto& input : pass.inputs){
            auto it = resourceWriters.find(input);
            if (it != resourceWriters.end()) {
                // Found the pass that produces this input - create dependency
                dependencies[i].push_back(it->second); // this pass depends on this produces
                dependents[it->second].push_back(i); // this producer has this pass as dependent
            }
        }

        // Register output production - subsequent passes may depend on these
        for(const auto& output : pass.outputs) {
            resourceWriters[output] = i; // record this pass as producer
        }
    }

    // Sort for optimal execution order
    // DFS search
    std::vector<bool> visited(passes.size(), false); // repeated nodes
    std::vector<bool> inStack(passes.size(), false); // current recursion path

    std::function<void(size_t)> visit = [&](size_t node) {
        if (inStack[node]) {
            // Detected cycle
            throw std::runtime_error("Cycle detected in error graph");
        }

        if(visited[node]) return; // Already processed

        inStack[node] = true; 
        for(auto dependent : dependents[node]){
            visit(dependent);
        }

        inStack[node] = false; // remove from current path
        visited[node] = true;
        executionOrder.push_back(node);
    }; 

    // process unvisited nodes
    for(size_t i = 0; i < passes.size(); i++){
        if(!visited[i]){
            visit(i);
        }
    }


    // Generate semaphores for all dependencies identified during analysis
    for (size_t i = 0; i < passes.size(); i++){
        for(auto dep : dependencies[i]){
            semaphores.emplace_back(vkContext->device.createSemaphore({}));
            semaphoreSignalWaitPairs.emplace_back(dep, 1); // (producer, consumer) pair
        }
    }

    // Physical resource allocation and creation
    for(auto& [name, resource] : resources){
        vkContext->createImage(resource.extent, resource.format, resource.usage, resource.image, resource.memory);
        vkContext->createImageView(*resource.image, resource.format, resource.view, vk::ImageAspectFlagBits::eColor);
    }

}

Rendergraph::ImageResource* Rendergraph::GetResource(const std::string& name){
    auto it = resources.find(name);
    return (it != resources.end()) ? &it->second : nullptr;
}


// HACK: Best if it uses single continuous command stream ? No need for queue submit inside loop 
void Rendergraph::Execute(vk::raii::CommandBuffer& commandBuffer, vk::Queue queue){
    // Execution state management for dynamic sync
    std::vector<vk::CommandBuffer> cmdBuffers;
    std::vector<vk::Semaphore> waitSemaphores;      // Sync dependencies for current pass
    std::vector<vk::PipelineStageFlags> waitStages; // Pipeline stages to wait on
    std::vector<vk::Semaphore> signalSemaphores;    // Semaphores to signal after pass


    // Ordered pass execution with dependency management
    for(auto passIdx : executionOrder) {
        const auto& pass = passes[passIdx];

        waitSemaphores.clear();
        waitStages.clear();

        for(size_t i = 0; i < semaphoreSignalWaitPairs.size(); ++i){
            if (semaphoreSignalWaitPairs[i].second == passIdx) {
                // this pass depends on the completion of another pass
                waitSemaphores.push_back(*semaphores[i]); // wait for dependency
                waitStages.push_back(vk::PipelineStageFlagBits::eColorAttachmentOutput); // wait at output stage
            }
        }

        // Collect the semaphores that this pass will signal for dependent pass
        signalSemaphores.clear();
        for(size_t i = 0; i < semaphoreSignalWaitPairs.size(); ++i){
            if (semaphoreSignalWaitPairs[i].first == passIdx) {
                // this pass is signaling and has other passes depending on it
                signalSemaphores.push_back(*semaphores[i]); // signal completion for dependents
            }
        }

        commandBuffer.begin({});

        for(const auto& input : pass.inputs){
            auto& resource = resources[input];

            TransitionImageLayout(commandBuffer, *resource.image, resource.format, resource.initialLayout, vk::ImageLayout::eShaderReadOnlyOptimal);
        }

        // Transition output resources to render target layout
        for (const auto& output : pass.outputs) {
            auto& resource = resources[output];

            TransitionImageLayout(commandBuffer, *resource.image, resource.format, resource.initialLayout, vk::ImageLayout::eColorAttachmentOptimal);
        }

        // Pass Execution
        pass.executeFunc(commandBuffer);

        // Final layout transition - transition output resources to their final requried layouts
        for(const auto& output : pass.outputs){
            auto& resource = resources[output];
            TransitionImageLayout(commandBuffer, *resource.image, resource.format, vk::ImageLayout::eColorAttachmentOptimal, resource.finalLayout);
        }

        // Command submission
        commandBuffer.end();

        vk::SubmitInfo submitInfo;
        submitInfo.setWaitSemaphoreCount(static_cast<uint32_t>(waitSemaphores.size()))
            .setPWaitSemaphores(waitSemaphores.data())
            .setPWaitDstStageMask(waitStages.data())
            .setCommandBufferCount(1)
            .setPCommandBuffers(&*commandBuffer)
            .setSignalSemaphoreCount(static_cast<uint32_t>(signalSemaphores.size()))
            .setPSignalSemaphores(signalSemaphores.data());

        queue.submit(1, &submitInfo, nullptr);
    }
}



void Rendergraph::TransitionImageLayout(vk::raii::CommandBuffer& cmd, vk::Image image, 
                                        vk::Format format, vk::ImageLayout oldLayout, 
                                        vk::ImageLayout newLayout) {
    vk::ImageMemoryBarrier barrier;
    barrier.setOldLayout(oldLayout)
           .setNewLayout(newLayout)
           .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
           .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
           .setImage(image)
           .setSubresourceRange({ vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 });

    // Handle Depth/Stencil aspects automatically
    if (newLayout == vk::ImageLayout::eDepthStencilAttachmentOptimal) {
        barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eDepth;
        // Check if format has stencil...
    }

    vk::PipelineStageFlags sourceStage;
    vk::PipelineStageFlags destinationStage;

    // 1. Undefined -> Transfer Dst (Upload)
    if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal) {
        barrier.srcAccessMask = {};
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;
        sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
        destinationStage = vk::PipelineStageFlagBits::eTransfer;
    }
    // 2. Transfer Dst -> Shader Read (Upload Complete)
    else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
        barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
        barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
        sourceStage = vk::PipelineStageFlagBits::eTransfer;
        destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
    }
    // 3. Color Attachment -> Shader Read (Post-Processing)
    else if (oldLayout == vk::ImageLayout::eColorAttachmentOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
        barrier.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
        barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
        sourceStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
    }
    // 4. Undefined -> Color Attachment (Start of Frame)
    else if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eColorAttachmentOptimal) {
        barrier.srcAccessMask = {};
        barrier.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
        sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
        destinationStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    }
    // 5. Shader Read -> Color Attachment (Ping-Pong rendering)
    else if (oldLayout == vk::ImageLayout::eShaderReadOnlyOptimal && newLayout == vk::ImageLayout::eColorAttachmentOptimal) {
        barrier.srcAccessMask = vk::AccessFlagBits::eShaderRead;
        barrier.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
        sourceStage = vk::PipelineStageFlagBits::eFragmentShader;
        destinationStage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    }
    else {
        throw std::invalid_argument("Unsupported layout transition!");
    }

    cmd.pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
}


void Rendergraph::RenderFrame(vk::Queue graphicsQueue, vk::Queue presentQueue){


    // Sync with previous frame 
    vk::Result result = vkContext->device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);

    if(result != vk::Result::eSuccess){
        throw std::runtime_error("failed to wait for fence");
    }


    // Reset fence
    vkContext->device.resetFences(*inFlightFences[frameIndex]);
}
