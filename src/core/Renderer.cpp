#include "Renderer.h"
#include "DebugOverlay.h"
#include "Swapchain.h"
#include "VulkanContext.h"
#include "glm/fwd.hpp"
#include "core/Resources.h"
#include "imgui.h"
#include "modules/Scene.h"
#include <iostream>
#include <utility>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <chrono>
#include <vulkan/vulkan_structs.hpp>






Renderer::Renderer(VulkanContext* vkC, Swapchain* sc, Pipeline* pipeline, Pipeline* debugPipeline)
: vkContext(vkC), swapchain(sc), pipeline(pipeline), debugPipeline(debugPipeline){
    CreateUniformBuffers();
    CreateDescriptorPool();
    CreateDescriptorSets(); 
    CreateCommandBuffers(); 
    CreateSyncObjects();
    CreateFallbackTexture();
    //RecordCommandBuffer();
}


void Renderer::Draw(GLFWwindow* window, RenderStats& renderStats, const ScenesVector& scenes){
    if(!debugOverlay){
         debugOverlay = new DebugOverlay(vkContext, window, swapchain);
    }

    // Camera Things
    auto [camComp, transComp] = scenes[0]->GetActiveCamera(); 

    if(!camComp || !transComp){
        std::cout << "No camera! Skipping render!" << std::endl;
        return;
    }
    glm::mat4 view = camComp->GetView(transComp->GetPosition());
    glm::mat4 proj = camComp->GetProjection();
    ///

    
    // Handle resizing
    if(frameBufferResized){
        frameBufferResized = false;
        swapchain->Recreate(window);

        UpdateUniformBuffer(currentFrame, view, proj);
        return;
    }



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

    // Get the Renderable Objects in the scene
    if(scenes.empty()){
        throw std::runtime_error("It seems you don't have any scene? Did you create one?");
    }

    std::vector<RenderObject> renderQueue;
    scenes[0]->GetRenderableObjects(renderQueue);

    std::vector<RenderObject> renderQueueDebug;
    scenes[0]->GetRenderableDebugObjects(renderQueueDebug);

    //debugOver->DrawFPSCounter(0, 1);

    UpdateUniformBuffer(currentFrame, view, proj);

    commandBuffers[currentFrame].reset();

    RecordCommandBuffer(renderQueue, renderQueueDebug, renderStats, scenes[0].get());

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



void Renderer::UpdateUniformBuffer(uint32_t currentImage, glm::mat4 camView, glm::mat4 camProj){
    static auto startTime = std::chrono::high_resolution_clock::now();
    auto currentTime = std::chrono::high_resolution_clock::now();
    float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

    //calculate here to prevent divide by zero
    float width = (float)swapchain->swapChainExtent.width;
    float height = (float)swapchain->swapChainExtent.height;
    float aspectRatio = (height > 0) ? width / height : 1.0f;


    UniformBufferObject ubo;
    ubo.view = camView;
    ubo.proj = camProj; 

    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}



// FIX: Need to account for the pool to fill up. 
// Check for OutOfPoolMemory and create new pool when the error triggers
void Renderer::CreateDescriptorPool(){
    std::array poolSize {
        vk::DescriptorPoolSize(vk::DescriptorType::eUniformBuffer, 100),
        vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler, 100)
    };

    vk::DescriptorPoolCreateInfo poolInfo(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, 1000, poolSize.size(), poolSize.data());

    descriptorPool = vk::raii::DescriptorPool(vkContext->device, poolInfo);

}

void Renderer::CreateDescriptorSetLayout(){
    std::array bindings = {
    vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr),
    vk::DescriptorSetLayoutBinding(1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr)
    };


    vk::DescriptorSetLayoutCreateInfo layoutInfo({}, bindings.size(), bindings.data());
    descriptorSetLayout = vk::raii::DescriptorSetLayout(vkContext->device, layoutInfo);
}



void Renderer::CreateDescriptorSets(){
    CreateDescriptorSetLayout();

    std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *pipeline->descriptorSetLayout);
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
        vkContext->device.updateDescriptorSets({descriptorWrite}, {});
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





void Renderer::RecordCommandBuffer(std::vector<RenderObject> renderables, std::vector<RenderObject> renderablesDebug, RenderStats& renderStats, Scene* scene){

    auto &commandBuffer = commandBuffers[currentFrame];

    commandBuffer.begin( {} );
    vkContext->transition_image_layout( 
        swapchain->swapChainImages[swapchain->imageIndex],
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,
        {},
        vk::AccessFlagBits2::eColorAttachmentWrite,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::ImageAspectFlagBits::eColor,
        commandBuffer,
        1
    );

    // new transition for depth image
    vkContext->transition_image_layout(
        swapchain->depthImage,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthAttachmentOptimal,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::ImageAspectFlagBits::eDepth,
        commandBuffer,
        1
    );

    vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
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
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline->graphicsPipeline);

    commandBuffer.setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(swapchain->swapChainExtent.width), static_cast<float>(swapchain->swapChainExtent.height), 0.0f, 1.0f));
    commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), swapchain->swapChainExtent));

    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 0, *descriptorSets[currentFrame], nullptr);


    Mesh* lastMesh = nullptr;
    for(auto& r : renderables){
        Mesh* mesh = r.mesh; 
        const auto& textures = mesh->GetTextures();
        const uint8_t* dataPtr = reinterpret_cast<const uint8_t*>(&r.transform);
        vk::ArrayProxy<const uint8_t> proxy(sizeof(glm::mat4), dataPtr); 
        
        commandBuffer.pushConstants(*pipeline->pipelineLayout,vk::ShaderStageFlagBits::eVertex,0, proxy);

        mesh->Bind(commandBuffer);

        if(r.indexCount == 0) continue;
        if(r.textureIndex >= 0 && r.textureIndex < textures.size()){
            Texture* tex = textures[r.textureIndex];
            vk::DescriptorSet texSet = GetDescriptorSetForTexture(tex);

            if(texSet){
                commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, texSet, nullptr);
            } else {
                std::cout << "Did you pass a null texture ?" << std::endl;
            }

        } else {
            commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, *whiteTextureDescriptorSet, nullptr);
        }

        commandBuffer.drawIndexed(r.indexCount, 1, r.firstIndex, 0, 0);
        renderStats.drawCalls++;
        if(lastMesh != mesh){
            renderStats.vertexCount += mesh->GetVertexCount();
        }
        lastMesh = mesh;
    }

    // PASS 2: Debug Objects
    if(!renderablesDebug.empty()){
        commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *debugPipeline->graphicsPipeline);

        // Rebind descriptorSets
        commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, debugPipeline->pipelineLayout, 0, *descriptorSets[currentFrame], nullptr);

        Mesh* lastMesh = nullptr;
        for(const auto& r : renderablesDebug){

            const uint8_t* dataPtr = reinterpret_cast<const uint8_t*>(&r.transform);
            vk::ArrayProxy<const uint8_t> proxy(sizeof(glm::mat4), dataPtr); 
            commandBuffer.pushConstants(*pipeline->pipelineLayout,vk::ShaderStageFlagBits::eVertex,0, proxy);

            if(r.mesh != lastMesh){
                r.mesh->Bind(commandBuffer);
                lastMesh = r.mesh;
            }

            commandBuffer.drawIndexed(r.indexCount, 1, r.firstIndex, 0, 0);
        }

    }

    // Reset the transform matrix
    glm::mat4 identityModel = glm::mat4(1.0f);
    const uint8_t* dataPtr = reinterpret_cast<const uint8_t*>(&identityModel);
    vk::ArrayProxy<const uint8_t> proxy(sizeof(glm::mat4), dataPtr); 
    commandBuffer.pushConstants(*pipeline->pipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, proxy);

    scene->FlushLines(commandBuffer);

    if(debugOverlay){
        debugOverlay->NewFrame();
        debugOverlay->DrawFPSCounter(renderStats);
        debugOverlay->DrawEntityEditor(scene->GetSelectedEntity());
        debugOverlay->DrawSceneEntities(scene);
        debugOverlay->Render(commandBuffer);
    }


    commandBuffer.endRendering();

    vkContext->transition_image_layout(
        swapchain->swapChainImages[swapchain->imageIndex],
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::ImageLayout::ePresentSrcKHR,
        vk::AccessFlagBits2::eColorAttachmentWrite,
        {},
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eBottomOfPipe,
        vk::ImageAspectFlagBits::eColor,
        commandBuffer,
        1
    );


    commandBuffer.end();
}

// MEM: Creates Texture as pointer, dont forget to free (its only 1 texture so the problem is very minimal, but i dont like it, its pissing me off)
void Renderer::CreateFallbackTexture(){
    whiteTexture = new Texture("texture.jpg", vkContext);
    
    uint32_t whitePixel = 0xFFFFFFFF; 
    
    whiteTexture->LoadFromBuffer(&whitePixel, 1, 1, 4);
    //whiteTexture->Load();
    
    vk::DescriptorSetAllocateInfo allocInfo(descriptorPool, 1, &*pipeline->textureSetLayout);
    whiteTextureDescriptorSet = std::move(vkContext->device.allocateDescriptorSets(allocInfo).front());

    vk::DescriptorImageInfo imageInfo;
    imageInfo.setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal)
             .setImageView(*whiteTexture->imageView)
             .setSampler(*whiteTexture->sampler);

    vk::WriteDescriptorSet texWrite;
    texWrite.setDstSet(*whiteTextureDescriptorSet)
            .setDstBinding(0) 
            .setDstArrayElement(0).setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eCombinedImageSampler)
            .setPImageInfo(&imageInfo);

    vkContext->device.updateDescriptorSets({texWrite}, {});
}


vk::DescriptorSet Renderer::GetDescriptorSetForTexture(Texture* texture){
    auto it = textureDescriptorSets.find(texture);
    
    //Check cache
    if(it != textureDescriptorSets.end()){
        return *it->second; // Found it, return the descriptorSet handle
    }
    
    // Didnt find texture... Create descriptorSets for it
    // NOTE: Should check if the descriptorPool is full
    vk::DescriptorSetAllocateInfo texAlloc(descriptorPool, 1, &*pipeline->textureSetLayout);
    std::vector<vk::raii::DescriptorSet> allocated = vkContext->device.allocateDescriptorSets(texAlloc);

    vk::raii::DescriptorSet texSet = std::move(allocated.front());

    vk::DescriptorImageInfo imageInfo;
    imageInfo.setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal);
    imageInfo.setImageView(*texture->imageView);
    imageInfo.setSampler(*texture->sampler);

    vk::WriteDescriptorSet texWrite;
    texWrite.setDstSet(*texSet);
    texWrite.setDstBinding(0);
    texWrite.setDstArrayElement(0);
    texWrite.setDescriptorCount(1);
    texWrite.setDescriptorType(vk::DescriptorType::eCombinedImageSampler);
    texWrite.setPImageInfo(&imageInfo);

    vkContext->device.updateDescriptorSets({texWrite}, {});
    vk::DescriptorSet rawHandle = *texSet; // before moving?
    textureDescriptorSets.insert({texture, std::move(texSet)});

    return rawHandle;

}




// Helper functions


