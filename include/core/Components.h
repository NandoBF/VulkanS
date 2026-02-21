#pragma once
#include "VulkanContext.h"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include "core/Resources.h"
#include "core/Camera.h"

class Entity;

class ComponentTypeIDSystem{
private:
    static size_t nextTypeID;

public:
    template<typename T>
    static size_t GetTypeID();

};



/**
 * @class Component
 * @brief Components are an inherent part of the engine. Made to promote code reusability. Components are identified by a TypeID that is dictated by the ComponentTypeIDSystem class.
 *
 */
class Component{
public:
    enum class State {
        Uninitialized,
        Initializing,
        Active,
        Destroying,
        Destroyed
    };

protected:
    State state = State::Uninitialized;
    Entity* owner = nullptr;

    virtual void OnInitialize() {}
    virtual void OnDestroy() {}
    virtual void Update(float deltaTime) {}
    virtual void Render(vk::CommandBuffer cmd) {}

    friend class Entity;

public:
    virtual ~Component();

    template<typename T>
    static size_t GetTypeID(){ return ComponentTypeIDSystem::GetTypeID<T>(); }

    void Initialize();
    void Destroy();

    bool IsActive() const { return state == State::Active; }
    void SetOwner(Entity* entity) { owner = entity; }
    Entity* GetOwner() const { return owner; }
};

class TransformComponent : public Component {
private:
    
    // cached
    mutable glm::mat4 transformMatrix   = glm::mat4(1.0f);
    //
public:    
    glm::quat rotation  = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec3 scale     = glm::vec3(1.0f);
    glm::vec3 position  = glm::vec3(0.0f);
    mutable bool transformDirty         = true; // true when transformMatrix needs to be updated

    TransformComponent(glm::vec3 pos, glm::quat rot, glm::vec3 s) 
    : position(pos), rotation(rot), scale(s) {}

    TransformComponent(glm::vec3 pos)
    : position(pos){}
    TransformComponent(){}
    void SetPosition(const glm::vec3& pos);
    void SetRotation(const glm::quat& rot);
    void SetScale(const glm::vec3& s);

    const glm::vec3& GetPosition() const { return position; }
    const glm::quat& GetRotation() const { return rotation; }
    const glm::vec3& GetScale() const { return scale; }

    glm::mat4 GetTransformMatrix();
};



class MeshComponent : public Component {
private:
    Mesh* mesh          = nullptr;
    Material* material  = nullptr;

    BoundingBox worldAABB;
    bool dirtyBox = true; // TODO: Dont forget to update the dirty flag when moving

public:
    MeshComponent(Mesh* m, Material* mat);
    void SetMesh(Mesh* m) { mesh = m; }
    void SetMaterial(Material* mat) { material = mat; }

    Mesh* GetMesh() const { return mesh; }
    Material* GetMaterial() const { return material; }
    void Render(vk::CommandBuffer cmd) override;

    void MarkDirtyBox() { dirtyBox = true; }
    BoundingBox GetWorldAABB(const glm::mat4& transformMatrix);
};


class CameraComponent : public Component {
private:
    Camera* camera = new Camera();
    float fov = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
    float aspectRatio = 1.77;
    bool isPrimary = true;

public:
    glm::mat4 GetProjection() const {
        return camera->GetProjectionMatrix(aspectRatio, fov, nearPlane, farPlane);
    }

    glm::mat4 GetView(glm::vec3 position) const {
        return camera->GetViewMatrix(position);
    }

    void SetAspectRatio(float aspectRatio){ this->aspectRatio = aspectRatio; }
    void Off(){ isPrimary = false; }
    void On(){ isPrimary = true; }
    bool IsPrimary() { return isPrimary; }

    Camera* GetHandle(){ return camera; }

    Frustum GetFrustum(glm::mat4 view, glm::mat4 proj){
        return camera->GetFrustum(view, proj); 
    }
};


class Entity {
private:
    std::string name;
    bool active = true;

    std::vector<std::unique_ptr<Component>> components;
    std::unordered_map<size_t, Component*> componentMap;
public:
    explicit Entity(const std::string& entityName) : name(entityName){}

    const std::string& getName() const { return name; }
    bool IsActive() const { return active; }
    void SetActive(bool isActive) { active = isActive; } 

    void Initialize();
    void Update(float deltaTime);
    void Render(vk::CommandBuffer cmd);

    template<typename T, typename... Args>
    T* AddComponent(Args&&... args);

    template<typename T>
    T* GetComponent();

    template<typename T>
    bool HasComponent();

    template<typename T>
    bool RemoveComponent();

    std::unordered_map<size_t, Component*> GetAllComponents() { return componentMap; }

};


// MEM: This entity does not have a way to manage its lifetime, when the parent entity is deleted its DebugEntity's should be as well.
class DebugEntity : public Entity{
private:
    std::unordered_map<size_t, Component*> trackedComponents;
    Entity* parentEntity;

public:
    explicit DebugEntity(const std::string& name, Entity* parent)
    : Entity(name), parentEntity(parent){};

    template<typename T>
    void TrackParentComponent();

    template<typename T>
    void StopTrackingParentComponent();

    template<typename T>
    T* GetTrackedComponent();
};


// Templates 



template<typename T>
size_t ComponentTypeIDSystem::GetTypeID(){
    static size_t typeID = nextTypeID++;
    return typeID;
}


/**
 * @brief Adds a component to an Entity. This creates a new component using its contructor
 *
 * @tparam T The type of the component 
 * @tparam Args The Arguments needed for the constructor of the entity
 * @param args Multiple arguments needed 
 * @pointer_lifetime The component lifetime is handled bu the Entity, as such the returned pointer should not be freed.
 * @return A pointer to the created component. 
 */
template<typename T, typename... Args>
T* Entity::AddComponent(Args&&... args){
    static_assert(std::is_base_of<Component, T>::value, "T must derive of Component");

    size_t typeID = Component::GetTypeID<T>();

    // Check if component of this type already exists
    auto it = componentMap.find(typeID);
    if (it != componentMap.end()) {
        return static_cast<T*>(it->second);
    }

    // Create new component
    auto component = std::make_unique<T>(std::forward<Args>(args)...);
    T* componentPtr = component.get();
    componentMap[typeID] = componentPtr;
    components.push_back(std::move(component));
    return componentPtr;
}



/**
 * @brief Gets a component from the Entity
 *
 * @tparam T The type of component 
 * @return A pointer to the component. Returns nullptr if the entity does not have the component. 
 */
template<typename T>
T* Entity::GetComponent(){
    size_t typeID = Component::GetTypeID<T>();
    auto it = componentMap.find(typeID);
    if (it != componentMap.end()) {
        return static_cast<T*>(it->second);
    }
    return nullptr;
}


/**
 * @brief Looks for a component inside the Entity
 *
 * @tparam T The type of component 
 * @return Whether the entity has the component. 
 */
template<typename T>
bool Entity::HasComponent(){
    size_t typeID = Component::GetTypeID<T>();
    auto it = componentMap.find(typeID);
    if(it != componentMap.end()) return true;
    return false;
}




/**
 * @brief Removes a component from the Entity. It erases it from the componentsMap and destroys the Component itself from the 'components' vector.
 *
 * @tparam T The type of component to Remove 
 * @return True if successfully removed. False otherwise, including if the component does not exist.
 */
template<typename T>
bool Entity::RemoveComponent() {
    size_t typeID = Component::GetTypeID<T>();
    auto it = componentMap.find(typeID);
    if (it != componentMap.end()) {
        Component* componentPtr = it->second;
        componentMap.erase(it);

        for (auto compIt = components.begin(); compIt != components.end(); ++compIt){
            if (compIt->get() == componentPtr) {
                components.erase(compIt);
                return true;
            }
        }    
    }
    return false;
}



/**
 * @brief Start tracking a component from the parent Entity
 *
 * @tparam T The type of component to track
 */
template<typename T>
void DebugEntity::TrackParentComponent(){
    auto comp = parentEntity->GetComponent<T>();
    if (!comp) return;
    size_t typeID = Component::GetTypeID<T>();
    trackedComponents[typeID] = comp;
}


/**
 * @brief Stop tracking a component from the parent Entity. This simply removes the Component* from the 'trackedComponents' class member. It does not free or delete the parent Component
 *
 * @tparam T The type of component to stop tracking 
 */
template<typename T>
void DebugEntity::StopTrackingParentComponent(){
    size_t typeID = Component::GetTypeID<T>();
    auto it = trackedComponents.find(typeID);
    if(it != trackedComponents.end()){
        trackedComponents.erase(it); // It still belongs to parent, so we just remove from map
    }
}




template<typename T>
T* DebugEntity::GetTrackedComponent(){
    size_t typeID = Component::GetTypeID<T>();
    auto it = trackedComponents.find(typeID);
    if(it != trackedComponents.end()){
        return static_cast<T*>(it->second);
    }

    return nullptr;
}
