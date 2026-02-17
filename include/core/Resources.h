#pragma once
#include "core/VulkanContext.h"
#include "core/Pipeline.h"
#include <utility>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unordered_map>
#include <typeindex>
#include <memory>

#include "glm/fwd.hpp"

class Mesh;

struct Vertex {
    glm::vec3 pos;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 texCoord;

    static vk::VertexInputBindingDescription getBindingDescription();
    static std::array<vk::VertexInputAttributeDescription, 4> getAttributeDescriptions();
    static std::array<vk::VertexInputAttributeDescription, 2> getDebugAttributeDescriptions();
    bool operator==(const Vertex& other) const {
        return pos == other.pos && color == other.color && texCoord == other.texCoord;
    }
};


struct LineVertex {
    glm::vec3 pos;
    glm::vec3 color;
};


class Resource {
private:
    std::string resourceID;
    bool loaded = false;

public:
    explicit Resource(const std::string& id) : resourceID(id) {}
    virtual ~Resource() = default;

    const std::string& GetID() const { return resourceID; }
    bool IsLoaded() const { return loaded; }

    bool Load();
    void Unload();

protected:
    virtual bool DoLoad() = 0;
    virtual bool DoUnload() = 0;
};


class ResourceManager;

template<typename T>
class ResourceHandle {
private:
    std::string resourceID;
    ResourceManager* resourceManager;

public:
    ResourceHandle() : resourceManager(nullptr){}

    ResourceHandle(const std::string& id, ResourceManager* manager)
        : resourceID(id), resourceManager(manager) {}

    T* Get() const;
    bool IsValid() const;
    const std::string& GetID() const;

    // Convenience operators
    T* operator->() const {
        return Get();
    }

    T& operator*() const {
        return *Get();
    }

    operator bool() const {
        return IsValid();
    }
};



class ResourceManager {
private:
    std::unordered_map<std::type_index, std::unordered_map<std::string, std::shared_ptr<Resource>>> resources;

    struct ResourceData {
        std::shared_ptr<Resource> resource; // the resource itself
        int refCount;                       // reference count for this resource
    };

    std::unordered_map<std::type_index, std::unordered_map<std::string, ResourceData>> refCounts;

    VulkanContext* vkContext;
public:
    ResourceManager(VulkanContext* vkC) : vkContext(vkC){}
    
    template<typename T, typename... Args>
    ResourceHandle<T> Load(const std::string& resourceID, Args&&... args);

    template<typename T>
    T* GetResource(const std::string& resourceID);

    template<typename T>
    bool HasResource(const std::string& resourceID);

    template<typename T>
    void Release(const std::string& resourceID);

    void UnloadAll();
};


class Texture : public Resource {
private:

    VulkanContext* vkContext;

    bool CreateImageFromStagingBuffer(vk::Format format, vk::raii::Buffer& stagingBuffer);

public:
    vk::raii::Image image           = nullptr;  // GPU image
    vk::raii::DeviceMemory memory   = nullptr;  // GPU malloc
    vk::DeviceSize offset;          // Offset within the memory
    vk::raii::ImageView imageView   = nullptr;  // Shader view
    vk::raii::Sampler sampler       = nullptr;  // Sampling config 

    int width = 0;
    int height = 0;
    int channels = 0;
    uint32_t mipLevels = 0;


    explicit Texture(const std::string& id, VulkanContext* vkC) 
    : Resource(id), vkContext(vkC){}

    ~Texture() override {
        Unload();
    }

    bool DoLoad() override;
    bool DoUnload() override;
    bool LoadFromBuffer(void* buffer, int width, int height, int channels);
};


struct SubMesh {
    uint32_t firstIndex;
    uint32_t indexCount;
    int textureIndex;
};

struct BoundingBox {
    glm::vec3 min;
    glm::vec3 max;
    Mesh* mesh;

    void CreateRenderableMesh(Mesh* mesh, glm::vec3 color = glm::vec3(1.0f, 1.0f, 1.0f));

    glm::vec3 getCenter() const { return (min + max) * 0.5f; }
    glm::vec3 getExtent() const { return (max - min) * 0.5f;}
};



/**
 * @brief Transforms a BoundingBox into world space
 *
 * @param localBounds The BoundingBox in local space
 * @param model The transformation matrix to apply 
 * @return World space aligned BoundingBox
 */




class Mesh : public Resource {
private:
    vk::raii::Buffer vB                     = nullptr; // Vertex buffer
    vk::raii::DeviceMemory vBMemory         = nullptr;
    vk::DeviceSize vBOffset                 ;
    vk::DeviceSize vBSize                   ;
    uint32_t vertexCount                    = 0;

    vk::raii::Buffer iB                     = nullptr; // Index buffer
    vk::raii::DeviceMemory iBMemory         = nullptr;
    vk::DeviceSize iBOffset                 ;
    vk::DeviceSize iBSize                   ;
    uint32_t indexCount                     = 0;

    std::vector<Texture*> textures; // NOTE: Its probably better to use unique_ptr
    std::vector<SubMesh> subMeshes;
    BoundingBox boundingBox{};




public:
    VulkanContext* vkContext;
    explicit Mesh(const std::string& id, VulkanContext* vkC) 
    : Resource(id), vkContext(vkC) {}

    ~Mesh() override {
        Unload();
    }

    void Bind(vk::CommandBuffer cmd) const; 
    void Render(vk::CommandBuffer cmd) const;

    const vk::raii::Buffer& GetVertexBuffer() const { return vB; }
    const vk::raii::Buffer& GetIndexBuffer() const { return iB; }
    uint32_t GetIndexCount() const { return indexCount; }

    const std::vector<Texture*> GetTextures(){return textures;}
    const std::vector<SubMesh> GetSubMeshes(){return subMeshes;}
    const uint32_t GetVertexCount(){ return vertexCount; }

    Mesh* GetBoundingBoxMesh() { return boundingBox.mesh; }
    BoundingBox GetBoundingBox() { return boundingBox; }

    void CreateVertexBuffer(std::vector<Vertex> vertices);
    void CreateIndexBuffer(std::vector<uint32_t> indices);


protected:
    bool DoLoad() override;
    bool DoUnload() override; 
};



// NOTE: This is only for debugging now so I will not be bothered with double buffering
class DynamicMesh : public Resource {
private:
    VulkanContext* vkContext;
    vk::raii::Buffer vertexBuffer = nullptr;
    vk::raii::DeviceMemory vertexMemory = nullptr;
    size_t maxVertexCount       = 0;
    size_t currentVertexCount   = 0;
    size_t vertexStride;

    void* mappedData = nullptr;

    void CreateBuffers();

public:

    DynamicMesh(const std::string& id, VulkanContext* vkC, size_t maxVertices, size_t stride)
    : Resource(id), vkContext(vkC), maxVertexCount(maxVertices), vertexStride(stride)
    { CreateBuffers(); }

    ~DynamicMesh(){
        if(*vertexMemory && mappedData){
            vertexMemory.unmapMemory();
        }
    } 

    void UpdateBuffer(const void* data, size_t sizeBytes, size_t count);
    
    void Render(vk::CommandBuffer cmd);

protected:
    bool DoLoad() override { return false; }
    bool DoUnload() override { return false; }
};



struct MaterialData {
    glm::vec4  baseColorFactor = glm::vec4(1.0f); // Tint
};


class Material : public Resource {
private:
    VulkanContext* vkContext;
    Pipeline* pipelineRef = nullptr;

    MaterialData materialData;
    std::vector<Texture*> textures;


    vk::raii::DescriptorSet descriptorSet = nullptr;

    vk::raii::Buffer uniformBuffer = nullptr;
    vk::raii::DeviceMemory uniformMemory = nullptr;

    void CreateUniformBuffer();
    void UpdateUniformBuffer(); // Upload to GPU
public:
    explicit Material(const std::string& name, VulkanContext* vkContext, Pipeline* pipeline); 
    ~Material() override { Unload(); }

    void SetTexture(uint32_t binding, Texture* tex);
    void SetBaseColor(glm::vec4 color);

    void UpdateDescriptorSet();
    void Bind(vk::CommandBuffer cmd, vk::PipelineLayout layout) const {};

    vk::DescriptorSet GetDescriptorSet() const { return *descriptorSet; }

protected:
    bool DoLoad() override {return false;}
    bool DoUnload() override {return false;}
};





class Shader : public Resource {
private:
    vk::raii::ShaderModule shaderModule = nullptr;
    vk::ShaderStageFlagBits stage;

    VulkanContext* vkContext;

    void CreateShaderModule(std::vector<char> shaderCode);

    bool DoLoad() override;
    bool DoUnload() override;
public:

    explicit Shader(const std::string& id, VulkanContext* vkC, vk::ShaderStageFlagBits stage)
    : Resource(id), vkContext(vkC), stage(stage){}


    vk::ShaderModule GetShaderModule() const { return shaderModule; }
    vk::ShaderStageFlagBits GetStage() const { return stage; }
    void LoadUniversal(); // TODO: Delete this
};


// Templates

// ResourceHandle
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

// //////////////////////


// ResourceManager
template<typename T, typename... Args>
ResourceHandle<T> ResourceManager::Load(const std::string& resourceID, Args&&... args) {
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
    std::shared_ptr<T> resource;
    if constexpr (std::is_constructible_v<T, std::string, VulkanContext*, Args...>){
        resource = std::make_shared<T>(resourceID, vkContext, std::forward<Args>(args)...);
    } else {
        resource = std::make_shared<T>(resourceID, std::forward<Args>(args)...);
    }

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

// //////////////////////
