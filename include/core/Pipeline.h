#pragma once
#include "Swapchain.h"
#include "VulkanContext.h"
#include <vulkan/vulkan_raii.hpp>



class Pipeline {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    

    void CreateDescriptorSetLayout();
    void CreateGraphicsPipeline();

    vk::raii::ShaderModule CreateShaderModule(std::vector<char> shaderCode);

public:
    vk::raii::DescriptorSetLayout descriptorSetLayout   = nullptr; // 0
    vk::raii::DescriptorSetLayout textureSetLayout      = nullptr; // 1
    vk::raii::PipelineLayout pipelineLayout             = nullptr;
    vk::raii::Pipeline graphicsPipeline                 = nullptr;

    Pipeline(VulkanContext* vkC, Swapchain* sc) 
    : vkContext(vkC), swapchain(sc){
        CreateDescriptorSetLayout();
        CreateGraphicsPipeline();
    } 
};
