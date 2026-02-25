#include "core/Engine.h"
#include "core/Camera.h"
#include "core/Components.h"
#include "interface/UI.h"
#include "dev/DebugOverlay.h"
#include "GLFW/glfw3.h"
#include "core/Resources.h"
#include <iostream>
#include <chrono>
#include <thread>


// FIX: High VRAM USAGE

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 800;

static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

void Engine::Init(){
    InitWindow();

    vkContext = std::make_unique<VulkanContext>();
    vkContext->Init(windowSystem.window);

    glfwSetInputMode(windowSystem.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetCursorPosCallback(windowSystem.window, mouse_callback);
    glfwSetMouseButtonCallback(windowSystem.window, mouse_button_callback);

    swapchain = std::make_unique<Swapchain>(vkContext.get(), windowSystem.window);
    pipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get());
    debugPipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get(), true);
    renderer = std::make_unique<Renderer>(vkContext.get(), swapchain.get(), pipeline.get(), debugPipeline.get());

    resourceManager = std::make_unique<ResourceManager>(vkContext.get());

    std::cout << "Finished Init!" << std::endl;
}


bool Engine::isRunning() const {
    return !glfwWindowShouldClose(windowSystem.window);
}



float Engine::BeginFrame(){
    frameStartTime = std::chrono::high_resolution_clock::now();

    std::chrono::duration<float> deltaDuration = frameStartTime - lastFrameTimePoint;
    float dt = deltaDuration.count();

    renderStats.deltaTime = dt;
    renderStats.fps = (dt > 0.0f) ? (1.0f / dt) : 0.0f;

    renderStats.Reset();
    lastFrameTimePoint = frameStartTime;

    glfwPollEvents();

    ProcessInput(dt);

    return dt; 
}

void Engine::EndFrame(){
    if(frameBufferResized){
        renderer->frameBufferResized = true;
        frameBufferResized = false;
    }


    renderer->Draw(windowSystem.window, renderStats, scenes);


    auto endTime = std::chrono::high_resolution_clock::now();
    auto frameTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - frameStartTime);

    if (frameTime < targetFrameTime) {
        std::this_thread::sleep_for(targetFrameTime - frameTime);
    }
}


// TODO: DO THIS
void Engine::Cleanup(){
    vkContext->device.waitIdle();
}


void Engine::InitWindow(){
    glfwInit();


    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);

    windowSystem.window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);
    glfwSetWindowUserPointer(windowSystem.window, this);
    glfwSetFramebufferSizeCallback(windowSystem.window, framebufferResizeCallback);
}

Scene* Engine::CreateScene(){
    scenes.emplace_back(std::make_unique<Scene>(vkContext.get()));
    Scene* newScene = scenes.back().get();
    newScene->AddInterface();

    return newScene; 
}


// TODO: Implement
Scene* Engine::GetScene(){
    return scenes[0].get();
}




void Engine::ProcessInput(float deltaTime){
    if(glfwGetKey(windowSystem.window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(windowSystem.window, true);

    float move = 2.5f;
    auto [camComp, transComp] = scenes[0]->GetActiveCamera();
    Camera* cam = camComp->GetHandle();
    if(glfwGetKey(windowSystem.window, GLFW_KEY_W) == GLFW_PRESS)
        transComp->position +=  cam->Front * move * deltaTime; 
    if(glfwGetKey(windowSystem.window, GLFW_KEY_S) == GLFW_PRESS)
        transComp->position -= cam->Front * move * deltaTime;
    if(glfwGetKey(windowSystem.window, GLFW_KEY_D) == GLFW_PRESS)
        transComp->position += cam->Right * move * deltaTime;
    if(glfwGetKey(windowSystem.window, GLFW_KEY_A) == GLFW_PRESS)
        transComp->position -= cam->Right * move * deltaTime;
    if(glfwGetKey(windowSystem.window, GLFW_KEY_SPACE) == GLFW_PRESS)
        transComp->position += cam->WorldUp * move * deltaTime;
    if(glfwGetKey(windowSystem.window, GLFW_KEY_C) == GLFW_PRESS)
        transComp->position -= cam->WorldUp * move * deltaTime;
    cam->dirtyView = true;
}

void Engine::mouse_button_callback(GLFWwindow* window, int button, int action, int mods){
    Engine* app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    auto [camComp, transComp] = app->GetScene()->GetActiveCamera();
    Camera* cam = camComp->GetHandle();

    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if(action == GLFW_PRESS){
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            cam->canMove = true;           
            app->firstMouse = true;
        }
        if(action == GLFW_RELEASE){
            cam->canMove = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    }

    if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS){
        if(app->renderer->debugOverlay->IsMouseOverWindow()) return;
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        int width, height;
        glfwGetWindowSize(window, &width, &height);

        glm::vec3 rayOrigin = cam->invViewMatrix[3];
        glm::vec3 rayDir = cam->CalculateRayDirection(xpos, ypos, width, height);

        Entity* ent = app->GetScene()->CastRay(rayOrigin, rayDir);
        // if(ent){
        //     std::cout << "Closes entity hit:" << ent->getName() << std::endl;
        // } else {
        //     std::cout << "No entity hit! For cursor on pos:" << rayOrigin.x << " " << rayOrigin.y  << " " << rayOrigin.z << std::endl;
        // }
    }
}

void Engine::mouse_callback(GLFWwindow* window, double xposIn, double yposIn){
    Engine* app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    Camera* cam = app->GetScene()->GetActiveCamera().first->GetHandle();
    if (!cam->canMove) return;

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if(app->firstMouse){
        app->lastX = xpos;
        app->lastY = ypos;
        app->firstMouse = false;
    }
    float xoffset = xpos - app->lastX;
    float yoffset = app->lastY - ypos;

    app->lastX = xpos;
    app->lastY = ypos;

    cam->ProcessMouseMovement(xoffset, yoffset);
}



// Helper Functions
static void framebufferResizeCallback(GLFWwindow* window, int width, int height){
    auto app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    app->frameBufferResized = true;

    app->GetScene()->GetActiveCamera().first->SetAspectRatio((float)width / (float)height);
}
