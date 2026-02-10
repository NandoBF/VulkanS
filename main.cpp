#include "Components.h"
#include "Engine.h"
#include "glm/fwd.hpp"
#include <cstdlib>
#include <exception>
#include <iostream>


int main(void) {
    try{
        Engine engine = Engine();
        engine.Init();
        ResourceManager* resManager = engine.GetResourceManager();

        ResourceHandle<Mesh> carMeshH = resManager->Load<Mesh>("gtr.glb");

        Scene* mainScene = engine.CreateScene();
        Entity* carEntity = new Entity("car");
        Entity* camEntity = new Entity("cam");
        carEntity->AddComponent<MeshComponent>(carMeshH.Get(), nullptr);

        camEntity->AddComponent<CameraComponent>();
        camEntity->AddComponent<TransformComponent>();

        //glm::quat rotation = glm::vec3(0.0f);
        glm::quat rotation = glm::angleAxis(glm::radians(30.0f), glm::vec3(1.0f, 0.f, 0.f));
        //rotation *= glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.f));
        carEntity->AddComponent<TransformComponent>(
                                            glm::vec3(0, 0, 0),
                                            rotation,
                                            glm::vec3(1, 1, 1));
        
        DebugEntity* carDebug = new DebugEntity("carAABB", carEntity);
        carDebug->AddComponent<MeshComponent>(carEntity->GetComponent<MeshComponent>()->GetMesh()->GetBoundingBoxMesh(), nullptr);
        carDebug->TrackParentComponent<TransformComponent>();


        mainScene->AddObject(carEntity);
        mainScene->AddObject(camEntity);
        mainScene->AddDebugObject(carDebug);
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
