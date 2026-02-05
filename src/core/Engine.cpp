#include "Engine.h"
#include "Components.h"
#include "GLFW/glfw3.h"
#include "core/Resources.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 800;

// TODO: implement the resizing
static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

void Engine::Init(){
    InitWindow();

    vkContext = std::make_unique<VulkanContext>();
    vkContext->Init(window);

    swapchain = std::make_unique<Swapchain>(vkContext.get(), window);
    pipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get());
    renderer = std::make_unique<Renderer>(vkContext.get(), swapchain.get(), pipeline.get());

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

    return dt; 
}

void Engine::EndFrame(){
    if(frameBufferResized){
        renderer->frameBufferResized = true;
        frameBufferResized = false;
    }


    renderer->Draw(window, renderStats, scenes);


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



// Helper Functions
static void framebufferResizeCallback(GLFWwindow* window, int width, int height){
    auto app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    app->frameBufferResized = true;
}
