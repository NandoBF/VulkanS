#include "modules/Scene.h"
#include "core/Components.h"
#include "core/VulkanUtils.h"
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
    if(!renderDebug) return;
    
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

    if(renderDebug) debugRays.push_back(ray);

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

    selectedEntity = closestEntity;
    return closestEntity;
}

void Scene::AddDebugRay(Ray ray){
    debugRays.push_back(ray);
}

void Scene::FlushLines(vk::CommandBuffer cmd){
    if(!renderDebug) return;
    for (Ray r : debugRays) {
        lineBatcher->DrawRay(r.origin, r.direction, 100.0f, glm::vec3(1.0f));
    }
    lineBatcher->Flush(cmd);
}


void Scene::RenderInterface(vk::CommandBuffer cmd){
    interface->NewFrame();
    Entity* entityClicked = interface->DrawSceneEntities(entities);
    interface->DrawEntityEditor(selectedEntity);

    if(entityClicked != nullptr) selectedEntity = entityClicked;
}



void Scene::AddInterface(GLFWwindow* window, Swapchain* swapchain){
    interface = std::make_unique<SceneUI>(vkContext, window, swapchain);
}
