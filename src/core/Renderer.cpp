#include "Renderer.h"
#include "Components.h"
#include "DebugOverlay.h"
#include "Swapchain.h"
#include "VulkanContext.h"
#include "glm/ext/quaternion_trigonometric.hpp"
#include "glm/fwd.hpp"
#include "glm/trigonometric.hpp"
#include "core/Resources.h"
#include "modules/Scene.h"
#include <iostream>
#include <utility>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <chrono>
#include <vulkan/vulkan_structs.hpp>






Renderer::Renderer(VulkanContext* vkC, Swapchain* sc, Pipeline* pipeline)
: vkContext(vkC), swapchain(sc), pipeline(pipeline){

    // NOTE: TEST AREA

    // this->testMesh = new Mesh("gtr.glb", vkContext); 
    // testMesh->Load();

    scene = new Scene();
    entity = new Entity("car");
    entity->AddComponent<MeshComponent>("gtr.glb", vkContext);

    glm::quat rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(1.0f, 0.f, 0.f));
    rotation *= glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.f));
    entity->AddComponent<TransformComponent>(glm::vec3(0, 0, 0),
                                             rotation,
                                             glm::vec3(1, 1, 1));
    scene->AddObject(entity);
    std::cout << "Entity added to scene!" << std::endl;
    // NOTE: TEST AREA END

    CreateUniformBuffers();
    CreateDescriptorPool();
    CreateDescriptorSets(); 
    CreateCommandBuffers(); 
    CreateSyncObjects();
    CreateFallbackTexture();
    //RecordCommandBuffer();
}


void Renderer::Draw(GLFWwindow* window){
    // if(!debugOver){
    //     debugOver = new DebugOverlay(vkContext, window, swapchain->swapChainImageFormat);
    // }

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

    std::vector<RenderObject> renderQueue;
    scene->GetRenderableObjects(renderQueue);

    //debugOver->NewFrame();
    //debugOver->DrawFPSCounter(0, 1);

    UpdateUniformBuffer(currentFrame);

    commandBuffers[currentFrame].reset();

    RecordCommandBuffer(renderQueue);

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
    // ubo.model = rotate(glm::mat4(1.0), glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    // ubo.model = rotate(ubo.model, time * glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    ubo.view = lookAt(glm::vec3(5.0f, 5.0f, 5.0f), glm::vec3(0., 0., 0.), glm::vec3(0., 0., 1.));
    ubo.proj = glm::perspective(glm::radians(45.0f),
                                static_cast<float>(swapchain->swapChainExtent.width) / static_cast<float>(swapchain->swapChainExtent.height),
                                0.1f, // near plane
                                1000.0f // far plane
                                );

    ubo.proj[1][1] *= -1;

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

        if(entity){
            const auto& meshTextures = entity->GetComponent<MeshComponent>()->GetMesh()->GetTextures();


            for(int j = 0; j < meshTextures.size(); j++){
                Texture* texture = meshTextures[j];

                // check if already created a set for this texture
                if(textureDescriptorSets.find(texture) != textureDescriptorSets.end()) continue;

                // allocate the descriptorter
                vk::DescriptorSetAllocateInfo texAlloc(descriptorPool, 1, &*pipeline->textureSetLayout);
                std::vector<vk::raii::DescriptorSet> allocated = vkContext->device.allocateDescriptorSets(texAlloc);

                vk::raii::DescriptorSet texSet = std::move(allocated.front()); // Only want the first


                vk::DescriptorImageInfo imageInfo;
                imageInfo.setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal)
                    .setImageView(*texture->imageView)
                    .setSampler(*texture->sampler);

                vk::WriteDescriptorSet texWrite;
                texWrite.setDstSet(texSet)
                    .setDstBinding(0)
                    .setDstArrayElement(0)
                    .setDescriptorCount(1)
                    .setDescriptorType(vk::DescriptorType::eCombinedImageSampler)
                    .setPImageInfo(&imageInfo);

                vkContext->device.updateDescriptorSets({texWrite}, {}); 
                textureDescriptorSets.insert({texture, std::move(texSet)});
            }
        }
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





void Renderer::RecordCommandBuffer(std::vector<RenderObject> renderables){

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

            if(textureDescriptorSets.count(tex)){
                commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, *textureDescriptorSets.at(tex), nullptr);
            }

        } else {
            commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, *whiteTextureDescriptorSet, nullptr);
        }

        commandBuffer.drawIndexed(r.indexCount, 1, r.firstIndex, 0, 0);
    }

    //debugOver->Render(commandBuffer);


    // testMesh->Bind(commandBuffer);
    // const auto& subMeshes = testMesh->GetSubMeshes();
    // const auto& textures = testMesh->GetTextures();
    //
    // for(const auto& subMesh : subMeshes){
    //     if(subMesh.indexCount == 0) continue; // ? this isnt supposed to happen
    //     if(subMesh.textureIndex >= 0 && subMesh.textureIndex < textures.size()){
    //         Texture* tex = textures[subMesh.textureIndex];
    //
    //         if(textureDescriptorSets.count(tex)){
    //             commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, *textureDescriptorSets.at(tex), nullptr);
    //         }
    //     } else {
    //         commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline->pipelineLayout, 1, *whiteTextureDescriptorSet, nullptr);
    //     }
    //
    //     commandBuffer.drawIndexed(subMesh.indexCount, 1, subMesh.firstIndex, 0, 0);
    // }

    //testMesh->Render(commandBuffer);
    //commandBuffer.drawIndexed(indices.size(), 1, 0, 0, 0);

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




// Helper functions


