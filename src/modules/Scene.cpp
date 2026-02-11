#include "modules/Scene.h"
#include "Camera.h"
#include "Components.h"
#include "Resources.h"
#include "VulkanUtils.h"





void Scene::GetRenderableObjects(std::vector<RenderObject>& outObjects){
    outObjects.reserve(entities.size());
    
    for(auto& entity : entities){
        if(!entity->IsActive()) continue;

        auto meshComp = entity->GetComponent<MeshComponent>();
        auto transComp = entity->GetComponent<TransformComponent>();
        Frustum frustum; // TODO: Function to get frustum directly
        {
            const auto camPair = GetActiveCamera();
            const auto viewMatrix = camPair.first->GetView(camPair.second->GetPosition());
            const auto projMatrix = camPair.first->GetProjection();
            frustum = camPair.first->GetFrustum(viewMatrix, projMatrix);
        }

        if(meshComp && transComp){
            Mesh* mesh = meshComp->GetMesh();
            const auto& subMeshes = mesh->GetSubMeshes();
            glm::mat4 matrix = transComp->GetTransformMatrix();

            // Frustum Culling //
            // NOTE: AABB Should probably be cached
            BoundingBox aabb = vkUtils::CreateWorldAABB(mesh->GetBoundingBox(), matrix);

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
