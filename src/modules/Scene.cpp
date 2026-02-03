#include "modules/Scene.h"
#include "Components.h"





void Scene::GetRenderableObjects(std::vector<RenderObject>& outObjects){
    outObjects.reserve(entities.size());
    
    for(auto& entity : entities){
        if(!entity->IsActive()) continue;

        auto meshComp = entity->GetComponent<MeshComponent>();
        auto transComp = entity->GetComponent<TransformComponent>();

        if(meshComp && transComp){
            Mesh* mesh = meshComp->GetMesh();
            const auto& subMeshes = mesh->GetSubMeshes();
            glm::mat4 matrix = transComp->GetTransformMatrix();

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
