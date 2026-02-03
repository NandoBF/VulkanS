#pragma once
#include "Components.h"
#include "core/Resources.h"
#include "glm/fwd.hpp"


struct RenderObject {
    Mesh* mesh;
    uint32_t firstIndex; // Submesh handling
    uint32_t indexCount; // Submesh handling
    uint32_t textureIndex;
    Material* material;
    glm::mat4 transform;
};


class Scene {
private:

    std::vector<Entity*> entities;

public:

    void GetRenderableObjects(std::vector<RenderObject>& outObjects);
    void AddObject(Entity* entity){entities.push_back(entity);};
};
