#include "core/Pipeline.h"
#include "core/Resources.h"
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_structs.hpp>


vk::Format findDepthFormat(vk::raii::PhysicalDevice physicalDevice);


void Pipeline::CreateDescriptorSetLayout(){

    vk::DescriptorSetLayoutBinding uboBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex);
    vk::DescriptorSetLayoutCreateInfo globalInfo({}, 1, &uboBinding);
    descriptorSetLayout = vk::raii::DescriptorSetLayout(vkContext->device, globalInfo);

    if(debug) return; // no need for textures if its a debug Pipeline
    
    vk::DescriptorSetLayoutBinding texBinding(0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr);
    vk::DescriptorSetLayoutCreateInfo texInfo({}, 1, &texBinding);
    textureSetLayout = vk::raii::DescriptorSetLayout(vkContext->device, texInfo);
}


void Pipeline::CreateGraphicsPipeline(){
    // std::vector<char> shaderCode;
    // vkUtils::readFile("./shaders/slang.spv", shaderCode);
    // vk::raii::ShaderModule shaderModule = CreateShaderModule(shaderCode);
    std::string inputFile;
    std::string vertexName;
    std::string fragName;
    if(!debug) {
        inputFile = "shader";
        vertexName = "vertMain";
        fragName = "fragMain";
    }
    else {
        inputFile = "debug";
        vertexName = "vertMain";
        fragName = "fragMain";

    }
    Shader* vertexShader = new Shader(inputFile, vkContext, vk::ShaderStageFlagBits::eVertex);
    vertexShader->Load();

    Shader* fragShader = new Shader(inputFile, vkContext, vk::ShaderStageFlagBits::eFragment);
    fragShader->Load();

    // vertex Shader
    vk::PipelineShaderStageCreateInfo vertShaderStageInfo;
    vertShaderStageInfo.setStage(vk::ShaderStageFlagBits::eVertex)
        .setModule(vertexShader->GetShaderModule()).setPName(vertexName.c_str());

    // fragment Shader
    vk::PipelineShaderStageCreateInfo fragShaderStageInfo;
    fragShaderStageInfo.setStage(vk::ShaderStageFlagBits::eFragment)
        .setModule(fragShader->GetShaderModule()).setPName(fragName.c_str());


    vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

    vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly; 
    vk::VertexInputBindingDescription bindingDescription = Vertex::getBindingDescription();
    std::vector<vk::VertexInputAttributeDescription> attributeDescriptions;

    if(!debug){
        auto attrs = Vertex::getAttributeDescriptions();
        // Copy the 4 attributes into the vector
        attributeDescriptions.assign(attrs.begin(), attrs.end());
        
        inputAssembly.setTopology(vk::PrimitiveTopology::eTriangleList);
    } else {
        auto attrs = Vertex::getDebugAttributeDescriptions();
        // Copy the 2 attributes into the vector
        attributeDescriptions.assign(attrs.begin(), attrs.end());
        
        inputAssembly.setTopology(vk::PrimitiveTopology::eLineList);
    }

    vertexInputInfo.setVertexBindingDescriptionCount(1)
        .setPVertexBindingDescriptions(&bindingDescription) 
        .setVertexAttributeDescriptionCount(static_cast<uint32_t>(attributeDescriptions.size()))
        .setPVertexAttributeDescriptions(attributeDescriptions.data()); 

    vk::PipelineViewportStateCreateInfo viewportState;
    viewportState.setViewportCount(1).setScissorCount(1);


    // Push constant
    vk::PushConstantRange pushConstantRange(vk::ShaderStageFlagBits::eVertex, 0, sizeof(glm::mat4));


    vk::PipelineRasterizationStateCreateInfo rasterizer({}, vk::False, vk::False, vk::PolygonMode::eFill, vk::CullModeFlagBits::eBack, vk::FrontFace::eCounterClockwise, vk::False, 0.0f, 0.0f, 1.0f, 1.0f);

    
    if(debug){ 
        rasterizer.polygonMode = vk::PolygonMode::eLine;
        rasterizer.cullMode = vk::CullModeFlagBits::eNone; // So I can see it everywhere
    }

    
    vk::PipelineMultisampleStateCreateInfo multisampling;
    multisampling.setRasterizationSamples(vk::SampleCountFlagBits::e1).setSampleShadingEnable(vk::False);

    vk::PipelineColorBlendAttachmentState colorBlendAttachment;
    colorBlendAttachment.setBlendEnable(vk::False)
        .setColorWriteMask(vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA);

    vk::PipelineColorBlendStateCreateInfo colorBlending;
    colorBlending.setLogicOpEnable(vk::False).setLogicOp(vk::LogicOp::eCopy).setAttachmentCount(1).setPAttachments(&colorBlendAttachment);

    vk::PipelineDepthStencilStateCreateInfo depthStencil;
    depthStencil.setDepthTestEnable(vk::True).setDepthWriteEnable(vk::True)
        .setDepthCompareOp(vk::CompareOp::eLess).setDepthBoundsTestEnable(vk::False)
        .setStencilTestEnable(vk::False);

    std::vector dynamicStates = {
        vk::DynamicState::eViewport,
        vk::DynamicState::eScissor};
    vk::PipelineDynamicStateCreateInfo dynamicState;
    dynamicState.setDynamicStateCount(static_cast<uint32_t>(dynamicStates.size())).setPDynamicStates(dynamicStates.data());

        
    std::array<vk::DescriptorSetLayout, 2> setLayouts = {*descriptorSetLayout, *textureSetLayout};

    vk::PipelineLayoutCreateInfo pipelineLayoutInfo;
    if(!debug){
        pipelineLayoutInfo
            .setSetLayoutCount(static_cast<uint32_t>(setLayouts.size()))
            .setPSetLayouts(setLayouts.data())
            .setPushConstantRangeCount(1)
            .setPPushConstantRanges(&pushConstantRange);
    } else {
        pipelineLayoutInfo
            .setSetLayoutCount(static_cast<uint32_t>(1))
            .setPSetLayouts(&setLayouts[0])
            .setPushConstantRangeCount(1)
            .setPPushConstantRanges(&pushConstantRange);
    }

    pipelineLayout = vk::raii::PipelineLayout(vkContext->device, pipelineLayoutInfo);

    vk::Format depthFormat = findDepthFormat(vkContext->physicalDevice);

    vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain(
        vk::GraphicsPipelineCreateInfo()
            .setStageCount(2).setPStages(shaderStages).setPVertexInputState(&vertexInputInfo).setPInputAssemblyState(&inputAssembly)
            .setPViewportState(&viewportState).setPRasterizationState(&rasterizer).setPMultisampleState(&multisampling).setPDepthStencilState(&depthStencil)
            .setPColorBlendState(&colorBlending).setPDynamicState(&dynamicState).setLayout(pipelineLayout).setRenderPass(nullptr),

        vk::PipelineRenderingCreateInfo()
            .setColorAttachmentCount(1).setPColorAttachmentFormats(&swapchain->swapChainImageFormat)
        .setDepthAttachmentFormat(depthFormat)
    );
    
    graphicsPipeline = vk::raii::Pipeline(vkContext->device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());

    delete vertexShader; 
    delete fragShader;

}

vk::raii::ShaderModule Pipeline::CreateShaderModule(std::vector<char> shaderCode){
    vk::ShaderModuleCreateInfo createInfo({}, shaderCode.size() * sizeof(char), reinterpret_cast<const uint32_t*>(shaderCode.data()));
    return {vkContext->device, createInfo};
}




vk::Format findSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features, vk::raii::PhysicalDevice physicalDevice){
    for(const auto format : candidates) {
        vk::FormatProperties props = physicalDevice.getFormatProperties(format);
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

vk::Format findDepthFormat(vk::raii::PhysicalDevice physicalDevice){
    return findSupportedFormat(
        {vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint},
        vk::ImageTiling::eOptimal,
        vk::FormatFeatureFlagBits::eDepthStencilAttachment,
        physicalDevice
    );
}
