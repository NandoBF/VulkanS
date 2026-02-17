#include "modules/Scene.h"
#include "Camera.h"
#include "Components.h"
#include "Resources.h"
#include "VulkanContext.h"
#include "VulkanUtils.h"
#include <limits>





void Scene::GetRenderableObjects(std::vector<RenderObject>& outObjects){
    outObjects.reserve(entities.size());
    
    for(auto& entity : entities){
        if(!entity->IsActive()) continue;

        auto meshComp = entity->GetComponent<MeshComponent>();
        auto transComp = entity->GetComponent<TransformComponent>();
        Frustum frustum = GetActiveCameraFrustum();

        if(meshComp && transComp){
            Mesh* mesh = meshComp->GetMesh();
            const auto& subMeshes = mesh->GetSubMeshes();
            glm::mat4 matrix = transComp->GetTransformMatrix();

            // Frustum Culling //
            BoundingBox aabb = meshComp->GetWorldAABB(matrix);

            if(!vkUtils::IsAABBInFrustum(frustum, aabb)){
                continue;
            }
            // //////////////////

            for(int i = 0; i < subMeshes.size(); i++){
                const auto& sub = subMeshes[i];

                RenderObject obj;
                obj.mesh = mesh;
                obj.firstIndex = sub.firstIndex;
                obj.indexCount = sub.indexCount;
                obj.textureIndex = sub.textureIndex;
                obj.transform = matrix;

                obj.material = meshComp->GetMaterial();
                outObjects.push_back(obj);
            }
        }
    }
}



void Scene::GetRenderableDebugObjects(std::vector<RenderObject>& outObjects){
    
    for(DebugEntity* e : debugEntities){
        if(!e->IsActive()) continue;
        auto meshComp = e->GetComponent<MeshComponent>();
        auto transComp = e->GetTrackedComponent<TransformComponent>();
        if(!transComp) transComp = e->GetComponent<TransformComponent>(); // if its not tracking the parents transform then it needs to have its own
        if(!meshComp || !transComp) continue;

        Mesh* mesh = meshComp->GetMesh();
        RenderObject obj;
        obj.mesh = mesh;
        obj.firstIndex = 0;
        obj.indexCount = mesh->GetIndexCount();
        obj.textureIndex = 0;
        obj.transform = transComp->GetTransformMatrix();
        outObjects.push_back(obj);
    }
}

std::pair<CameraComponent*, TransformComponent*> Scene::GetActiveCamera(){
    for(auto& entity : entities){
        auto cam = entity->GetComponent<CameraComponent>();
        if(cam){
            if(cam->IsPrimary()){
                return { cam, entity->GetComponent<TransformComponent>() };
            }
        }
    }
    return { nullptr, nullptr };
}


Entity* Scene::GetActiveCameraEntity(){
    for(auto& entity : entities){
        auto cam = entity->GetComponent<CameraComponent>();
        if(cam){
            if(cam->IsPrimary()) return entity;
        }
    }
    return nullptr;
}


Frustum Scene::GetActiveCameraFrustum(){
    const auto camPair = GetActiveCamera();
    const auto viewMatrix = camPair.first->GetView(camPair.second->GetPosition());
    const auto projMatrix = camPair.first->GetProjection();
    return camPair.first->GetFrustum(viewMatrix, projMatrix);
}


Entity* Scene::CastRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir){
    Entity* closestEntity = nullptr;
    float minDistance = std::numeric_limits<float>::max();

    Ray ray;
    ray.origin = rayOrigin;
    ray.direction = rayDir;
    ray.invDirection = 1.0f / rayDir;
    //DebugEntity* ray_entity = new DebugEntity("ray", GetActiveCameraEntity()); 
    //auto transComp = GetActiveCamera().second;

    debugRays.push_back(ray);
    //AddDebugRay(ray);

    //debugEntities.push_back(ray_entity);
    for(auto& entity : entities) {
        if(!entity->IsActive()) continue;

        auto meshComp = entity->GetComponent<MeshComponent>();
        auto transComp = entity->GetComponent<TransformComponent>();

        if(meshComp && transComp){
            const BoundingBox& aabb = meshComp->GetWorldAABB(transComp->GetTransformMatrix());

            float t = 0.0f;

            if(vkUtils::IntersectRayAABB(ray, aabb, t)){
                if(t < minDistance) {
                    minDistance = t;
                    closestEntity = entity;
                }
            }
        }
    }

    return closestEntity;
}

void Scene::AddDebugRay(Ray ray){
    debugRays.push_back(ray);

    //lineBatcher->DrawRay(rayOrigin, rayDir, 100.0f, glm::vec3{1.0f});

    // DebugEntity* ray_entity = new DebugEntity("ray", GetActiveCameraEntity()); 
    // auto transComp = GetActiveCamera().second;
    // ray_entity->AddComponent<TransformComponent>(glm::vec3(0.0f, 0.0f, 0.0f), glm::quat(0.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f));
    //
    // glm::vec3 color = {1.0f, 1.0f, 1.0f};
    // glm::vec3 ray_end = rayOrigin + (rayDir * 100.0f);
    // std::vector<Vertex> ray_v = { 
    //     {rayOrigin, color, glm::vec3{0.0f, 1.0f, 0.0f}, {0,0}},
    //     {ray_end, color, glm::vec3{0.0f, 1.0f, 0.0f}, {0,1}}
    // };
    //
    // std::vector<uint32_t> ray_i = {0,1};
    // Mesh* rayMesh = new Mesh("ray", vkContext);
    // rayMesh->CreateVertexBuffer(ray_v);
    // rayMesh->CreateIndexBuffer(ray_i);
    // ray_entity->AddComponent<MeshComponent>(rayMesh, nullptr);
}

void Scene::FlushLines(vk::CommandBuffer cmd){
    for (Ray r : debugRays) {
        lineBatcher->DrawRay(r.origin, r.direction, 100.0f, glm::vec3(1.0f));
    }

    glm::mat4 identityModel = glm::mat4(1.0f); // So it does not use the last transformationMatrix

    lineBatcher->Flush(cmd);
}
