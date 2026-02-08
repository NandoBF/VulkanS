#include "Engine.h"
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
        carEntity->AddComponent<MeshComponent>(carMeshH.Get(), nullptr);


        glm::quat rotation = glm::vec3(0.0f);
        //glm::quat rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(1.0f, 0.f, 0.f));
        //rotation *= glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.f));
        carEntity->AddComponent<TransformComponent>(
                                            glm::vec3(0, 0, 0),
                                            rotation,
                                            glm::vec3(1, 1, 1));
        mainScene->AddObject(carEntity);
        mainScene->AddDebugObject(carEntity->GetComponent<MeshComponent>()->GetMesh()->GetBoundingBoxMesh());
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
