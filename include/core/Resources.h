#pragma once
#include "core/VulkanContext.h"
#include "core/Pipeline.h"
#include <vulkan/vulkan_core.h>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unordered_map>
#include <typeindex>

#include "glm/fwd.hpp"


struct Vertex {
    glm::vec3 pos;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 texCoord;

    static vk::VertexInputBindingDescription getBindingDescription();
    static std::array<vk::VertexInputAttributeDescription, 4> getAttributeDescriptions();
    bool operator==(const Vertex& other) const {
        return pos == other.pos && color == other.color && texCoord == other.texCoord;
    }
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
    
    template<typename T>
    ResourceHandle<T> Load(const std::string& resourceID);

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

    VulkanContext* vkContext;


    void CreateVertexBuffer(std::vector<Vertex> vertices);
    void CreateIndexBuffer(std::vector<uint32_t> indices);

public:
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

protected:
    bool DoLoad() override;
    bool DoUnload() override; 
};




// TODO: Do this
class Material : public Resource {
private:
    glm::vec4 colorTint;
    std::vector<Texture*> textures;


    vk::raii::DescriptorSet descriptorSet = nullptr;
    Pipeline* pipelineRef = nullptr;
public:
    explicit Material(const std::string& name) : Resource(name){}
    void Bind(vk::CommandBuffer cmd) const {};
    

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


