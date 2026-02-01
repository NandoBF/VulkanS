#include "core/resources.h"
#include <memory>
#include <unordered_map>
#include <iostream>
#include <typeindex>
#include <string>
#include <vulkan/vulkan_enums.hpp>
#include "tiny_gltf.h"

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

std::array<vk::VertexInputAttributeDescription, 3> Vertex::getAttributeDescriptions(){
        return {
            vk::VertexInputAttributeDescription(0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, pos)),
            vk::VertexInputAttributeDescription(1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color)),
            vk::VertexInputAttributeDescription(2, 0, vk::Format::eR32G32Sfloat, offsetof(Vertex, texCoord))
        };
}



// Resource Class
bool Resource::Load(){
    loaded = DoLoad();
    return loaded;
}

void Resource::Unload(){
    DoUnload();
    loaded = false;
}

// ////////////////////7

// ResourceManager class 

template<typename T>
ResourceHandle<T> ResourceManager::Load(const std::string& resourceID) {
    static_assert(std::is_base_of<Resource, T>::value, "T must derive from Resource");

    std::type_index typeIdx = std::type_index(typeid(T)); // get typekey

    // Check cache
    auto& typeResources = resources[std::type_index(typeid(T))];
    auto it = typeResources.find(resourceID);

    if(it != typeResources.end()){
        // resource is in cache
        refCounts[typeIdx][resourceID].refCount++;
        return ResourceHandle<T>(resourceID, this);
    }

    // Create new resource instance and attempt loading
    auto resource = std::make_shared<T>(resourceID);
    if(!resource->Load()) {
        // failed, return invalid handle
        return ResourceHandle<T>();
    }

    // Cache resource and initialize reference tracking
    typeResources[resourceID] = resource;
    ResourceData& data = refCounts[typeIdx][resourceID];
    data.resource = resource;
    data.refCount = 1;

    return ResourceHandle<T>(resourceID, this);
}    


template<typename T>
T* ResourceManager::GetResource(const std::string& resourceID){
    auto& typeResources = resources[std::type_index(typeid(T))];
    auto it = typeResources.find(resourceID);

    if(it != typeResources.end()) {
        return static_cast<T*>(it->second.get());
    }

    return nullptr;
}



template<typename T>
bool ResourceManager::HasResource(const std::string& resourceID){
    auto resourceIt = resources.find(std::type_index(typeid(T)));
    return resourceIt != resources.end();
}


template<typename T>
void ResourceManager::Release(const std::string& resourceID) {
    std::type_index typeIdx = std::type_index(typeid(T));

    // Check if exist counts for this type
    if(refCounts.find(typeIdx) == refCounts.end()) return;

    auto& innerMap = refCounts[typeIdx];
    auto it = innerMap.find(resourceID);
    if (it != innerMap.end()) {
        it->second.refCount--;

        
        if (it->second.refCount <= 0) {
            // Resource is unreferenced
            for(auto& [type, typeResources] : resources){
                auto resourceIt = typeResources.find(resourceID);
                if (resourceIt != typeResources.end()) {
                    resourceIt->second->Unload();
                    typeResources.erase(resourceIt);
                    break;
                }
            }
        }
        innerMap.erase(it);

        resources[typeIdx].erase(resourceID);
    }
}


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

template<typename T>
T* ResourceHandle<T>::Get() const {
    if (!resourceManager) return nullptr;
    return resourceManager->GetResource<T>(resourceID);
}

template<typename T>
bool ResourceHandle<T>::IsValid() const {
    return resourceManager && resourceManager->HasResource<T>(resourceID);
}

template<typename T>
const std::string& ResourceHandle<T>::GetID() const {
    return resourceID;
}

// ///////////////////////////////////////////////////////


// Texture class 
bool Texture::Load() {
    std::string filePath = "textures/" + GetID() + ".ktx";

}

// ////////////////////////////////////////////


// Mesh Resource

    // NOTE: This function assumes the data is tightly packed. May need to account for byte strides if models look glitchy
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

    for(const auto& mesh : model.meshes) {
        for ( const auto& primitive : mesh.primitives) {
            const float* positionBuffer = nullptr;
            const float* texCoordsBuffer = nullptr;
            size_t vertexCount = 0;

            // Get position data
            if(primitive.attributes.find("POSITION") != primitive.attributes.end()) {
                const tinygltf::Accessor& accessor = model.accessors[primitive.attributes.at("POSITION")];
                const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];

                positionBuffer = reinterpret_cast<const float*>(
                    &model.buffers[bufferView.buffer]
                    .data[accessor.byteOffset + bufferView.byteOffset]
                );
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
            }

            // Fill vertices
            for(size_t i = 0; i < vertexCount; i++){
                Vertex vertex{};

                vertex.pos = {
                    positionBuffer[i * 3 + 0],
                    positionBuffer[i * 3 + 1],
                    positionBuffer[i * 3 + 2]
                };

                if (texCoordsBuffer) {
                    vertex.texCoord = {
                        texCoordsBuffer[i * 2 + 0],
                        texCoordsBuffer[i * 2 + 1]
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

                // Cast gltf indices

                // if its uint16_t
                if(accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT){
                    const uint16_t* buf = reinterpret_cast<const uint16_t*>(
                        &buffer.data[accessor.byteOffset + bufferView.byteOffset]);
                    
                    for(size_t i = 0; i < accessor.count; i++){
                        indices.push_back(static_cast<uint32_t>(buf[i]));
                    }
                }

                // if its uint32_t
                else if(accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT){
                    const uint32_t* buf = reinterpret_cast<const uint32_t*>(
                        &buffer.data[accessor.byteOffset + bufferView.byteOffset]);
                    
                    for(size_t i = 0; i < accessor.count; i++){
                        indices.push_back(buf[i]);
                    }
                }

                // if its byte LMAO, who uses models with 255 indices?
                else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_BYTE){
                    const uint8_t* buf = reinterpret_cast<const uint8_t*>(
                        &buffer.data[accessor.byteOffset + bufferView.byteOffset]
                    );

                    for (size_t i = 0; i < accessor.count; i++) {
                        indices.push_back(static_cast<uint32_t>(buf[i])); 
                    }
                } 
            }
        }
    }

    CreateVertexBuffer(vertices);
    CreateIndexBuffer(indices);

    indexCount = static_cast<uint32_t>(indices.size());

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


// Shader class
//

void Shader::CreateShaderModule(std::vector<char> shaderCode) {
    vk::ShaderModuleCreateInfo createInfo({}, shaderCode.size() * sizeof(char), reinterpret_cast<const uint32_t*>(shaderCode.data()));
    shaderModule = {vkContext->device, createInfo};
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
    
    std::string filePath = "../shaders/" + GetID() + extension + ".spv";

    // Read shader code
    std::vector<char> shaderCode;
    if(!vkUtils::readFile(filePath, shaderCode)) {
        return false;
    }

    CreateShaderModule(shaderCode);
    return true;
}

// ////////////////////////////////////////////////////////
