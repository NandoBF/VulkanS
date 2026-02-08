#include "Engine.h"
#include "Camera.h"
#include "Components.h"
#include "GLFW/glfw3.h"
#include "core/Resources.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 800;

// TODO: Implement Debug features!!!! Separate pipeline, yadayada
static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

void Engine::Init(){
    InitWindow();

    vkContext = std::make_unique<VulkanContext>();
    vkContext->Init(window);

    camera = std::make_unique<Camera>(glm::vec3(0.0f, 0.0f, 3.0f));
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);

    swapchain = std::make_unique<Swapchain>(vkContext.get(), window);
    pipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get());
    debugPipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get(), true);
    renderer = std::make_unique<Renderer>(vkContext.get(), swapchain.get(), pipeline.get(), debugPipeline.get());

    resourceManager = std::make_unique<ResourceManager>(vkContext.get());


    std::cout << "Finished Init!" << std::endl;
}


bool Engine::isRunning() const {
    return !glfwWindowShouldClose(window);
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


    renderer->Draw(window, renderStats, scenes, camera.get());


    auto endTime = std::chrono::high_resolution_clock::now();
    auto frameTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - frameStartTime);

    if (frameTime < targetFrameTime) {
        std::this_thread::sleep_for(targetFrameTime - frameTime);
    }
}


// TODO: DO THIS
void Engine::Cleanup(){
    vkContext->device.waitIdle();

    //glfwDestroyWindow(window);
    //glfwTerminate();
}


void Engine::InitWindow(){
    glfwInit();


    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);

    window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);
}

Scene* Engine::CreateScene(){
    scenes.emplace_back(std::make_unique<Scene>());

    return scenes.back().get();
}


// TODO: Implement
Scene* Engine::GetScene(){
    return nullptr;
}




void Engine::ProcessInput(float deltaTime){
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera->ProcessKeyboard(FORWARD, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera->ProcessKeyboard(BACKWARD, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera->ProcessKeyboard(RIGHT, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera->ProcessKeyboard(LEFT, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera->ProcessKeyboard(UP, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
        camera->ProcessKeyboard(DOWN, deltaTime);
}

void Engine::mouse_callback(GLFWwindow* window, double xposIn, double yposIn){
    Engine* app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));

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

    app->camera->ProcessMouseMovement(xoffset, yoffset);
}



// Helper Functions
static void framebufferResizeCallback(GLFWwindow* window, int width, int height){
    auto app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    app->frameBufferResized = true;

    app->camera->SetAspectRatio((float)width, (float)height);
}
