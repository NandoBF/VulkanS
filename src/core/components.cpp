#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/components.h"
#include "core/resources.h"

class Entity;


template<typename T>
size_t ComponentTypeIDSystem::GetTypeID(){
    static size_t typeID = nextTypeID++;
    return typeID;
}

size_t ComponentTypeIDSystem::nextTypeID = 0;



// Component Class
Component::~Component() {
    if(state != State::Destroyed){
        OnDestroy();
        state = State::Destroyed;
    }
}

void Component::Initialize(){
    if(state == State::Uninitialized) {
        state = State::Initializing;
        OnInitialize();
        state = State::Active;
    }
}

void Component::Destroy() {
    if (state == State::Active) {
        state = State::Destroying;
        OnDestroy();
        state = State::Destroyed;
    
    }
}

// /////////////////////////////////////////


// TransformComponent class
void TransformComponent::SetPosition(const glm::vec3& pos) {
    position        = pos;
    transformDirty  = true;
}

void TransformComponent::SetRotation(const glm::quat& rot) {
    rotation = rot;
    transformDirty = true;
}

void TransformComponent::SetScale(const glm::vec3& s) {
    scale = s;
    transformDirty = true;
}


glm::mat4 TransformComponent::GetTransformMatrix() {
    if(transformDirty){

        glm::mat4 translationM  = glm::translate(glm::mat4(1.0f), position);
        glm::mat4 rotationM     = glm::mat4_cast(rotation);
        glm::mat4 scaleM        = glm::scale(glm::mat4(1.0f), scale);

        transformMatrix = translationM * rotationM * scaleM;
        transformDirty = false;
    }
    return transformMatrix;
}
// ////////////////////

// MeshComponent class
void MeshComponent::Render(vk::CommandBuffer cmd) {
    if(!mesh || !material) return;

    // only renders if it has a transform component
    auto transform = GetOwner()->GetComponent<TransformComponent>();
    if(!transform) return;

    // render mesh with material and transform
    material->Bind();
    material->SetUniform("modelMatrix", transform->GetTransformMatrix());
    mesh->Render(cmd);
}
// /////////////////////////////////////////

// Entity class

void Entity::Initialize() {
    for (auto& component : components) {
        component->Initialize();
    }
}

void Entity::Update(float deltaTime){
    if(!active) return;


    for(auto& component : components) {
        component->Update(deltaTime);
    }
}

void Entity::Render(vk::CommandBuffer cmd){
    if(!active) return;

    for(auto& component : components){
        component->Render(cmd);
    }
}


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


template<typename T>
T* Entity::GetComponent(){
    size_t typeID = Component::GetTypeID<T>();
    auto it = componentMap.find(typeID);
    if (it != componentMap.end()) {
        return static_cast<T*>(it->second);
    }
    return nullptr;
}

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

// ////////////////
