#include <iostream>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/Components.h"
#include "VulkanContext.h"
#include "core/Resources.h"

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
        std::cout << "Dirty matrix! Recalculating" << '\n'; 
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

MeshComponent::MeshComponent(Mesh* mesh, Material* mat)
: mesh(mesh), material(mat){
    this->mesh->Load();
}

MeshComponent::MeshComponent(const std::string& id, VulkanContext* vkC){
    mesh = new Mesh(id, vkC);
    mesh->Load();
}


void MeshComponent::Render(vk::CommandBuffer cmd) {
    if(!mesh || !material) return;

    // only renders if it has a transform component
    auto transform = GetOwner()->GetComponent<TransformComponent>();
    if(!transform) return;

    // render mesh with material and transform
    //material->Bind(cmd);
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





// ////////////////
// Instantiations because C++
