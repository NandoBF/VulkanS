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


// NOTE: Static entities should cache this
glm::mat4 TransformComponent::GetTransformMatrix() {
    //std::cout << "Dirty matrix! Recalculating" << '\n'; 
    glm::mat4 translationM  = glm::translate(glm::mat4(1.0f), position);
    glm::mat4 rotationM     = glm::mat4_cast(rotation);
    glm::mat4 scaleM        = glm::scale(glm::mat4(1.0f), scale);

    transformMatrix = translationM * rotationM * scaleM;
    transformDirty = false;
    return transformMatrix;
}
// ////////////////////

// MeshComponent class

MeshComponent::MeshComponent(Mesh* mesh, Material* mat)
: mesh(mesh), material(mat){
    //this->mesh->Load();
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

// NOTE: As before this should be cached if the entity is static, dynamic entities may not need this
BoundingBox MeshComponent::GetWorldAABB(const glm::mat4& model){
    //if(!dirtyBox) return worldAABB;


    BoundingBox localBounds = mesh->GetBoundingBox();
    glm::vec3 localCenter = (localBounds.min + localBounds.max) * 0.5f;
    glm::vec3 localExtent = (localBounds.max - localBounds.min) * 0.5f;


    // transform center to world space
    glm::vec3 worldCenter = glm::vec3(model * glm::vec4(localCenter, 1.0f));

    //transform extent

    glm::vec3 worldExtent;
    worldExtent.x = 
        std::abs(model[0][0]) * localExtent.x +
        std::abs(model[1][0]) * localExtent.y +
        std::abs(model[2][0]) * localExtent.z;

    worldExtent.y = 
        std::abs(model[0][1]) * localExtent.x +
        std::abs(model[1][1]) * localExtent.y +
        std::abs(model[2][1]) * localExtent.z;

    worldExtent.z = 
        std::abs(model[0][2]) * localExtent.x +
        std::abs(model[1][2]) * localExtent.y +
        std::abs(model[2][2]) * localExtent.z;

    this->worldAABB = {worldCenter - worldExtent, worldCenter + worldExtent};
    dirtyBox = false;

    return this->worldAABB;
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
