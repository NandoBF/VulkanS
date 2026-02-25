#pragma once
#include "core/Swapchain.h"
#include "core/VulkanContext.h"
#include <vulkan/vulkan_raii.hpp>



class Pipeline {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    bool debug;
    

    void CreateDescriptorSetLayout();
    void CreateGraphicsPipeline();

    vk::raii::ShaderModule CreateShaderModule(std::vector<char> shaderCode);

public:
    vk::raii::DescriptorSetLayout descriptorSetLayout   = nullptr; // 0
    vk::raii::DescriptorSetLayout textureSetLayout      = nullptr; // 1
    vk::raii::PipelineLayout pipelineLayout             = nullptr;
    vk::raii::Pipeline graphicsPipeline                 = nullptr;

    Pipeline(VulkanContext* vkC, Swapchain* sc, bool debug = false) 
    : vkContext(vkC), swapchain(sc), debug(debug){
        CreateDescriptorSetLayout();
        CreateGraphicsPipeline();
    } 
};
