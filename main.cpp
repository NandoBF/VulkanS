#include "Components.h"
#include "Engine.h"
#include "glm/fwd.hpp"
#include <array>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>


int main(void) {
    int entityNum = 5;
    Entity* entities[5];

    try{
        Engine engine = Engine();
        engine.Init();
        ResourceManager* resManager = engine.GetResourceManager();

        ResourceHandle<Mesh> carMeshH = resManager->Load<Mesh>("gtr.glb");

        Scene* mainScene = engine.CreateScene();


        glm::quat rotation = glm::angleAxis(glm::radians(30.0f), glm::vec3(1.0f, 0.f, 0.f));
        //glm::quat rotation = glm::vec3(0.0f);
        //rotation *= glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.f));
        for(int i = 0; i < entityNum; i++){
            Entity* carEntity = new Entity("car_" + std::to_string(i));
            carEntity->AddComponent<MeshComponent>(carMeshH.Get(), nullptr);


            carEntity->AddComponent<TransformComponent>(
                                                glm::vec3(3 * i, 0, 0),
                                                rotation,
                                                glm::vec3(1, 1, 1));

            mainScene->AddObject(carEntity);
            DebugEntity* carDebug = new DebugEntity("car_" + std::to_string(i) + "_aabb", carEntity);
            carDebug->AddComponent<MeshComponent>(carEntity->GetComponent<MeshComponent>()->GetMesh()->GetBoundingBoxMesh(), nullptr);

            carDebug->TrackParentComponent<TransformComponent>();

            mainScene->AddDebugObject(carDebug);
            entities[i] = carEntity;
        }
        Entity* camEntity = new Entity("cam");

        camEntity->AddComponent<CameraComponent>();
        camEntity->AddComponent<TransformComponent>();

        //DebugEntity* carDebug = new DebugEntity("carAABB", carEntity);
        //carDebug->AddComponent<MeshComponent>(carEntity->GetComponent<MeshComponent>()->GetMesh()->GetBoundingBoxMesh(), nullptr);
        //carDebug->TrackParentComponent<TransformComponent>();


        mainScene->AddObject(camEntity);
        //mainScene->AddDebugObject(carDebug);
        std::cout << "Entity added to Scene" << std::endl;


        while(engine.isRunning()){
            float deltaTime = engine.BeginFrame();

            engine.EndFrame();
        }
        engine.Cleanup();

    } catch(const std::exception& e){
        std::cerr << "Critical error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
