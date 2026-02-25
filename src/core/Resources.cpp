#include "core/Resources.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <iostream>
#include <string>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_enums.hpp>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_structs.hpp>
#include "glm/common.hpp"
#include "glm/detail/qualifier.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/fwd.hpp"
#include "glm/geometric.hpp"
#include "tiny_gltf.h"
#include "stb_image.h"

#include "core/VulkanContext.h"
#include "core/VulkanUtils.h"


#if defined (__INTELLISENSE__) || !defined (USE_CPP20_MODULES)
#include "vulkan/vulkan_raii.hpp"
#else
import vulkan_hpp;
#endif


// Function prototypes



/////////////

vk::VertexInputBindingDescription Vertex::getBindingDescription(){
    return {0, sizeof(Vertex), vk::VertexInputRate::eVertex};
}

std::array<vk::VertexInputAttributeDescription, 4> Vertex::getAttributeDescriptions(){
        return {
            vk::VertexInputAttributeDescription(0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, pos)),
            vk::VertexInputAttributeDescription(1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color)),
            vk::VertexInputAttributeDescription(2, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, normal)),
            vk::VertexInputAttributeDescription(3, 0, vk::Format::eR32G32Sfloat, offsetof(Vertex, texCoord))
        };
}


std::array<vk::VertexInputAttributeDescription, 2> Vertex::getDebugAttributeDescriptions(){
        return {
            vk::VertexInputAttributeDescription(0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, pos)),
            vk::VertexInputAttributeDescription(1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color))
        };
}


// Resource Class
bool Resource::Load(){
    if(loaded) return false;
    loaded = DoLoad();
    return loaded;
}

void Resource::Unload(){
    if(!loaded) return;
    DoUnload();
    loaded = false;
}

// ////////////////////7

// ResourceManager class 

// Function for major changes or system shutdowns
void ResourceManager::UnloadAll() {
    for(auto& [type, typeResources] : resources) {
        for (auto& [id, resource] : typeResources) {
            resource->Unload();
        }
        typeResources.clear();
    }
    refCounts.clear();
}

// ///////////////////////////////////////////////////////

// ResourceHandle class


// ///////////////////////////////////////////////////////


// Texture class 



bool Texture::DoLoad() {
    std::string filePath = "../textures/" + GetID();
    vk::Format format = vk::Format::eR8G8B8A8Srgb;

    stbi_uc* pixels = stbi_load(filePath.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if(!pixels) {
        std::cout << "Failed to load texture file " << filePath << std::endl;
        return false;
    } 

    mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(width, height)))) + 1;

    vk::DeviceSize imageSize = width * height * 4;
    
    vk::raii::Buffer stagingBuffer({});
    vk::raii::DeviceMemory stagingBufferMemory({});
    
    vkContext->createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, stagingBuffer, stagingBufferMemory);

    void* data = stagingBufferMemory.mapMemory(0, imageSize);
    memcpy(data, pixels, imageSize);
    stagingBufferMemory.unmapMemory();

    stbi_image_free(pixels);

    return CreateImageFromStagingBuffer(format, stagingBuffer);

}


bool Texture::LoadFromBuffer(void* buffer, int width, int height, int channels){
    this->width = width; this->height = height; this->channels = channels;
    vk::Format format = vk::Format::eR8G8B8A8Srgb;
    mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(width, height)))) + 1;
    std::cout << "Texture loaded from buffer with " << mipLevels << " mipLevels" << std::endl;

    vk::DeviceSize imageSize = width * height * 4;

    vk::raii::Buffer stagingBuffer({});
    vk::raii::DeviceMemory stagingBufferMemory({});
    
    vkContext->createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, stagingBuffer, stagingBufferMemory);

    void* data = stagingBufferMemory.mapMemory(0, imageSize);
    uint8_t* src = static_cast<uint8_t*>(buffer);
    uint8_t* dst = static_cast<uint8_t*>(data);


    for(int i = 0; i < width * height; i++){
        int dstIdx = i * 4;
        int srcIdx = i * channels;

        if (channels == 1) {
            // Grayscale -> R=G=B=Gray, A=255
            dst[dstIdx + 0] = src[srcIdx + 0];
            dst[dstIdx + 1] = src[srcIdx + 0];
            dst[dstIdx + 2] = src[srcIdx + 0];
            dst[dstIdx + 3] = 255;
        } 
        else if (channels == 2) {
            // Gray + Alpha -> R=G=B=Gray, A=Alpha
            dst[dstIdx + 0] = src[srcIdx + 0];
            dst[dstIdx + 1] = src[srcIdx + 0];
            dst[dstIdx + 2] = src[srcIdx + 0];
            dst[dstIdx + 3] = src[srcIdx + 1];
        } 
        else if (channels == 3) {
            // RGB -> RGBA
            dst[dstIdx + 0] = src[srcIdx + 0];
            dst[dstIdx + 1] = src[srcIdx + 1];
            dst[dstIdx + 2] = src[srcIdx + 2];
            dst[dstIdx + 3] = 255;
        } 
        else if (channels == 4) {
            // RGBA -> Direct Copy
            dst[dstIdx + 0] = src[srcIdx + 0];
            dst[dstIdx + 1] = src[srcIdx + 1];
            dst[dstIdx + 2] = src[srcIdx + 2];
            dst[dstIdx + 3] = src[srcIdx + 3];
        }
    }    
    stagingBufferMemory.unmapMemory();

    return CreateImageFromStagingBuffer(format, stagingBuffer);
}


bool Texture::CreateImageFromStagingBuffer(vk::Format format, vk::raii::Buffer& stagingBuffer){

    vkContext->createImage(vk::Extent2D((uint32_t)width, (uint32_t)height), format, vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferSrc, image, memory, mipLevels);

    auto commandBuffer = vkContext->beginSingleTimeCommands();
    vkContext->transition_image_layout(*image, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, {}, vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eTopOfPipe, vk::PipelineStageFlagBits2::eTransfer, vk::ImageAspectFlagBits::eColor, commandBuffer, mipLevels);
    vkContext->endSingleTimeCommands(commandBuffer);


    vkContext->copyBufferToImage(stagingBuffer, image, static_cast<uint32_t>(width), static_cast<uint32_t>(height));

    vkContext->generateMipmaps(image, format, width, height, mipLevels);


    // NOTE: Transition unnecessary since generateMipmaps transitions the image to eShader. Transition again when mipmaps are generated outside runtime

    // auto commandBuffer2 = vkContext->beginSingleTimeCommands();
    // vkContext->transition_image_layout(*image, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eTransferWrite, vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eTransfer, vk::PipelineStageFlagBits2::eFragmentShader, vk::ImageAspectFlagBits::eColor, commandBuffer2, mipLevels);
    // vkContext->endSingleTimeCommands(commandBuffer2);


    vkContext->createImageView(*image, format, imageView, vk::ImageAspectFlagBits::eColor, mipLevels);

    // Create sampler
    vk::SamplerCreateInfo samplerInfo;
    samplerInfo
        .setMagFilter(vk::Filter::eLinear)
        .setMinFilter(vk::Filter::eLinear)
        .setMipmapMode(vk::SamplerMipmapMode::eLinear)
        .setAddressModeU(vk::SamplerAddressMode::eRepeat)
        .setAddressModeV(vk::SamplerAddressMode::eRepeat)
        .setAddressModeW(vk::SamplerAddressMode::eRepeat);

    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = static_cast<float>(mipLevels);
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;

    sampler = vk::raii::Sampler(vkContext->device, samplerInfo);

    return true;
}

bool Texture::DoUnload(){return false;}


// ////////////////////////////////////////////


// Mesh Resource
//

void ProcessNode(tinygltf::Model& model, int nodeIndex, const glm::mat4& parentTransform, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices, std::vector<SubMesh>& subMeshes){
    const tinygltf::Node& node = model.nodes[nodeIndex];

    glm::mat4 localTransform = glm::mat4(1.0f);

    if(node.matrix.size() == 16){
        localTransform = glm::make_mat4(node.matrix.data());
    } else {
        //T * R * S
        if(node.translation.size() == 3){
            localTransform = glm::translate(localTransform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
        }
        if (node.rotation.size() == 4) {
                    glm::quat q(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
                    localTransform = localTransform * glm::mat4_cast(q);
                }
        if (node.scale.size() == 3) {
            localTransform = glm::scale(localTransform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
        }
    }

    glm::mat4 globalTransform = parentTransform * localTransform;

    // Vertex and Indice loading logic
    if(node.mesh > -1){
        const tinygltf::Mesh& mesh = model.meshes[node.mesh];

        for (const auto& primitive : mesh.primitives){
            SubMesh subMesh = {};
            subMesh.firstIndex = static_cast<uint32_t>(indices.size());
            subMesh.textureIndex = -1;

            if(primitive.material >= 0 && primitive.material < model.materials.size()){
                const auto& material = model.materials[primitive.material];

                int texIndex = material.pbrMetallicRoughness.baseColorTexture.index;
                if(texIndex >= 0){
                    subMesh.textureIndex = texIndex;
                }
            }

            uint32_t globalVertexOffset = static_cast<uint32_t>(vertices.size()); 

            const float* positionBuffer = nullptr;
            const float* normalBuffer = nullptr;
            const float* texCoordsBuffer = nullptr;
            size_t vertexCount = 0;
            int posStride = 0;
            int texStride = 0;
            int normStride = 0;

            // Get position data
            if(primitive.attributes.find("POSITION") != primitive.attributes.end()) {
                const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("POSITION")];
                const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];

                positionBuffer = reinterpret_cast<const float*>(
                    &model.buffers[bufferView.buffer]
                    .data[accessor.byteOffset + bufferView.byteOffset]
                );
                posStride = accessor.ByteStride(bufferView) ? (accessor.ByteStride(bufferView) / sizeof(float)) : 3;
                vertexCount = accessor.count;
            }

            // Get Texture Coord Data 
            if (primitive.attributes.find("TEXCOORD_0") != primitive.attributes.end()) {
                const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("TEXCOORD_0")];
                const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];

                texCoordsBuffer = reinterpret_cast<const float*>(
                    &model.buffers[bufferView.buffer]
                    .data[accessor.byteOffset + bufferView.byteOffset]
                );
                texStride = accessor.ByteStride(bufferView) ? (accessor.ByteStride(bufferView) / sizeof(float)) : 2;
            }

            // Get Normals Data 
            if (primitive.attributes.find("NORMAL") != primitive.attributes.end()) {
                const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("NORMAL")];
                const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];

                normalBuffer = reinterpret_cast<const float*>(
                    &model.buffers[bufferView.buffer]
                    .data[accessor.byteOffset + bufferView.byteOffset]
                );
                normStride = accessor.ByteStride(bufferView) ? (accessor.ByteStride(bufferView) / sizeof(float)) : 3;
            }



            // Fill vertices
            for(size_t i = 0; i < vertexCount; i++){

                glm::vec4 pos = {positionBuffer[i*posStride], positionBuffer[i*posStride + 1], positionBuffer[i*posStride + 2], 1.0f};
                pos = globalTransform * pos; 

                Vertex vertex{};
                vertex.pos = glm::vec3(pos);

                if(normalBuffer) {
                    glm::vec4 norm = {
                        normalBuffer[i*normStride], 
                        normalBuffer[i*normStride+1], 
                        normalBuffer[i*normStride+2], 
                        0.0f};
                    vertex.normal = glm::normalize(glm::vec3(globalTransform * norm));
                } else {
                    vertex.normal = glm::vec3(0.0f, 0.0f, 1.0f);
                }

                if (texCoordsBuffer) {
                    vertex.texCoord = {
                        texCoordsBuffer[i * texStride + 0],
                        texCoordsBuffer[i * texStride + 1]
                    };
                } else {
                    vertex.texCoord = {0.0f, 0.0f};
                }
                vertex.color = {1.0f, 1.0f, 1.0f};
                vertices.push_back(vertex);
            }

            // Fill Index
            if(primitive.indices >= 0){
                const tinygltf::Accessor& accessor = model.accessors[primitive.indices];
                const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
                const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

                if(accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT){
                    const uint16_t* buf = reinterpret_cast<const uint16_t*>(&buffer.data[accessor.byteOffset + bufferView.byteOffset]);
                    for(size_t i = 0; i < accessor.count; i++){
                        indices.push_back(static_cast<uint32_t>(buf[i]) + globalVertexOffset); 
                    }
                }
                else if(accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT){
                    const uint32_t* buf = reinterpret_cast<const uint32_t*>(&buffer.data[accessor.byteOffset + bufferView.byteOffset]);
                    for(size_t i = 0; i < accessor.count; i++){
                        indices.push_back(buf[i] + globalVertexOffset);
                    }
                }
                else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE){
                    const uint8_t* buf = reinterpret_cast<const uint8_t*>(&buffer.data[accessor.byteOffset + bufferView.byteOffset]);
                    for (size_t i = 0; i < accessor.count; i++) {
                        indices.push_back(static_cast<uint32_t>(buf[i]) + globalVertexOffset);
                    }
                }
            }

            subMesh.indexCount = static_cast<uint32_t>(indices.size()) - subMesh.firstIndex;
            subMeshes.push_back(subMesh);

        }
    }


    for(int childIdx : node.children){
        ProcessNode(model, childIdx, globalTransform, vertices, indices, subMeshes);
    }
}


// NOTE: Allocates Texture* to this->textures. Make sure to free memory
bool Mesh::DoLoad() {
    std::string filePath = "../models/" + GetID();

    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;

    bool ret = false;
    if(filePath.ends_with(".glb")) {
        ret = loader.LoadBinaryFromFile(&model, &err, &warn, filePath);
    } else {
        ret = loader.LoadASCIIFromFile(&model, &err, &warn, filePath);
    }

    if(!warn.empty()) std::cout << "Load Model Warn: " << warn << std::endl;
    if(!err.empty()) std::cout << "Load Model Err: " << err << std::endl;
    if(!ret) return false;

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    const tinygltf::Scene& scene = model.scenes[model.defaultScene > -1 ? model.defaultScene : 0];
    for(int nodeIdx : scene.nodes){
        ProcessNode(model, nodeIdx, glm::mat4(1.0f), vertices, indices, subMeshes);
    }


    // Calculate bounding box
    if(!vertices.empty()){
        boundingBox.min = vertices[0].pos;
        boundingBox.max = vertices[0].pos;

        for(const auto& v : vertices){
            boundingBox.min = glm::min(boundingBox.min, v.pos);
            boundingBox.max = glm::max(boundingBox.max, v.pos);
        }
    } else {
        boundingBox.min = glm::vec3(0.0f);
        boundingBox.max = glm::vec3(0.0f);
    }
    boundingBox.CreateRenderableMesh(this);

    // check for textures
    int textureCount = model.textures.size();
    textures.resize(textureCount);
    for(int i = 0; i < textureCount; i++){
        int textureIdx = model.textures[i].source;
        std::string texID = GetID() + "_tex_" + std::to_string(i);
        if(textureIdx >= 0 && textureIdx < model.images.size()){
            tinygltf::Image& gltfImage = model.images[textureIdx];

            textures[i] = new Texture(texID, vkContext);

            textures[i]->LoadFromBuffer(gltfImage.image.data(),
                                    gltfImage.width,
                                    gltfImage.height,
                                    gltfImage.component);
        }
    }

    
    std::cout << "Mesh loaded with " << vertices.size() << " vertices, " << indices.size() << " indices and " << textures.size() << " textures!" << std::endl;
    CreateVertexBuffer(vertices);
    CreateIndexBuffer(indices);

    return true;
}


bool Mesh::DoUnload(){
    for(int i = 0; i < textures.size(); i++){
        delete textures[i];
    }
    textures.clear();

    if(boundingBox.mesh){
        delete boundingBox.mesh;
        boundingBox.mesh = nullptr;
    }
    return true;
}


void Mesh::CreateVertexBuffer(std::vector<Vertex> vertices){
    vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();



    // create staging buffer
    vk::BufferCreateInfo stagingInfo({}, bufferSize, vk::BufferUsageFlagBits::eTransferSrc, vk::SharingMode::eExclusive);
    vk::raii::Buffer stagingBuffer(vkContext->device, stagingInfo);
    vk::MemoryRequirements memRequirementsStaging = stagingBuffer.getMemoryRequirements();
    vk::MemoryAllocateInfo memoryAllocateInfoStaging(memRequirementsStaging.size,
                                                     vkContext->findMemoryType(memRequirementsStaging.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));
    vk::raii::DeviceMemory stagingBufferMemory(vkContext->device, memoryAllocateInfoStaging);

    stagingBuffer.bindMemory(stagingBufferMemory, 0);
    void* dataStaging = stagingBufferMemory.mapMemory(0, stagingInfo.size);
    memcpy(dataStaging, vertices.data(), stagingInfo.size);
    
    vk::BufferCreateInfo bufferInfo({}, bufferSize, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::SharingMode::eExclusive);
    vB = vk::raii::Buffer(vkContext->device, bufferInfo);

    vkContext->createBuffer(bufferSize, 
                 vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
                 vk::MemoryPropertyFlagBits::eDeviceLocal,
                 vB, vBMemory);

    vkContext->copyBuffer(stagingBuffer, vB, stagingInfo.size);

    vertexCount = static_cast<uint32_t>(vertices.size());

};


void Mesh::CreateIndexBuffer(std::vector<uint32_t> indices){
    vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();

    vk::raii::Buffer stagingBuffer({});
    vk::raii::DeviceMemory stagingBufferMemory({});
    vkContext->createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc,
                 vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
                 stagingBuffer, stagingBufferMemory);

    void* data = stagingBufferMemory.mapMemory(0, bufferSize);
    memcpy(data, indices.data(), (size_t)bufferSize);
    stagingBufferMemory.unmapMemory();

    
    vkContext->createBuffer(bufferSize, 
                 vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eIndexBuffer,
                 vk::MemoryPropertyFlagBits::eDeviceLocal,
                 iB, iBMemory);

    vkContext->copyBuffer(stagingBuffer, iB, bufferSize);

    indexCount = static_cast<uint32_t>(indices.size());
}


void Mesh::Bind(vk::CommandBuffer cmd) const {
    vk::DeviceSize offsets[] = {0};
    cmd.bindVertexBuffers(0, 1, &*vB, offsets);
    cmd.bindIndexBuffer(iB, 0, vk::IndexType::eUint32);
}

void Mesh::Render(vk::CommandBuffer cmd) const {
    cmd.drawIndexed(indexCount, 1, 0, 0, 0);
}


// ////////////////////////////////////////////////////////



// DynamicMesh class


void DynamicMesh::UpdateBuffer(const void* data, size_t sizeBytes, size_t count){
    if(count == 0) return;

    size_t actualSize = std::min(sizeBytes, maxVertexCount * vertexStride);

    memcpy(mappedData, data, actualSize);

    currentVertexCount = static_cast<uint32_t>(count);
}


void DynamicMesh::Render(vk::CommandBuffer cmd){
    if(currentVertexCount == 0) return;

    vk::DeviceSize offsets[] = {0};
    cmd.bindVertexBuffers(0, 1, &*vertexBuffer, offsets);
    cmd.draw(currentVertexCount, 1, 0, 0);
}


void DynamicMesh::CreateBuffers(){
    vk::DeviceSize bufferSize = maxVertexCount * vertexStride;

    vk::BufferCreateInfo bufferInfo({}, bufferSize, vk::BufferUsageFlagBits::eVertexBuffer, vk::SharingMode::eExclusive);
    vertexBuffer = vk::raii::Buffer(vkContext->device, bufferInfo);


    vk::MemoryRequirements memReqs = vertexBuffer.getMemoryRequirements();
    uint32_t memTypeIndex = vkContext->findMemoryType(memReqs.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);

    vk::MemoryAllocateInfo allocInfo(memReqs.size, memTypeIndex);
    vertexMemory = vk::raii::DeviceMemory(vkContext->device, allocInfo);

    vertexBuffer.bindMemory(vertexMemory, 0);
    mappedData = vertexMemory.mapMemory(0, bufferSize);
}



// ///////////////



// Material Class



Material::Material(const std::string& name, VulkanContext* vkC, Pipeline* pipeline) 
    : Resource(name), vkContext(vkC), pipelineRef(pipeline){
    
    // Data, Albedo, Normal
    textures.resize(2, nullptr); // resize to match  the shader (only have 1 for now)
    
}





// Shader class
//

// TODO: Separate vertex and fragShaders into its own files
void Shader::CreateShaderModule(std::vector<char> shaderCode) {
    vk::ShaderModuleCreateInfo createInfo({}, shaderCode.size() * sizeof(char), reinterpret_cast<const uint32_t*>(shaderCode.data()));
    shaderModule = {vkContext->device, createInfo};
}

void Shader::LoadUniversal(){
    std::string filePath = "./shaders/" + GetID() + ".spv";
    std::vector<char> shaderCode;
    vkUtils::readFile(filePath, shaderCode);
    CreateShaderModule(shaderCode);
}


bool Shader::DoLoad() {
    std::string extension;

    // File extension based on stage
    switch(stage) {
        case vk::ShaderStageFlagBits::eVertex: extension = ".vert"; break;
        case vk::ShaderStageFlagBits::eFragment: extension = ".frag"; break;
        case vk::ShaderStageFlagBits::eCompute: extension = ".comp"; break;
        default: return false;
    }
    
    std::string filePath = "./shaders/" + GetID() + ".spv";

    // Read shader code
    std::vector<char> shaderCode;
    if(!vkUtils::readFile(filePath, shaderCode)) {
        return false;
    }

    CreateShaderModule(shaderCode);
    return true;
}


bool Shader::DoUnload(){return false;};





// ////////////////////////////////////////////////////////



// Helpers

void BoundingBox::CreateRenderableMesh(Mesh* mesh, glm::vec3 color){
    glm::vec3 min = this->min;
    glm::vec3 max = this->max;
    
    glm::vec3 normals = glm::vec3(0.0f, 1.0f, 0.0f); // Debug boxes so they shouldnt need normals

    std::vector<Vertex> vertices = {
        {{min.x, min.y, min.z}, color, normals, {0,0}}, // Bottom-Left-Front
        {{max.x, min.y, min.z}, color, normals, {1,0}}, // Bottom-Right-Front
        {{max.x, min.y, max.z}, color, normals, {1,1}}, // Botton-Right-Back
        {{min.x, min.y, max.z}, color, normals, {0,1}}, // Bottom-Left-Back

        {{min.x, max.y, min.z}, color, normals, {0,0}}, // Top-Left-Front
        {{max.x, max.y, min.z}, color, normals, {1,0}}, // Top-Right-Front
        {{max.x, max.y, max.z}, color, normals, {1,1}}, // Top-Right-Back
        {{min.x, max.y, max.z}, color, normals, {0,1}}  // Top-Left-Back 
    };

    // Indices for wireframe. I dont think Ill ever need a solid bounding box
    std::vector<uint32_t> indices = {
        0, 1, 1, 2, 2, 3, 3, 0, // Bottom loop
        4, 5, 5, 6, 6, 7, 7, 4, // Top loop
        0, 4, 1, 5, 2, 6, 3, 7  // Vertical sides
    };


    std::string bbID = mesh->GetID() + "_bb";
    this->mesh = new Mesh(bbID, mesh->vkContext);
    this->mesh->CreateVertexBuffer(vertices);
    this->mesh->CreateIndexBuffer(indices);
}



