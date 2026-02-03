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

    resourceManager = std::make_unique<ResourceManager>();
    std::cout << "Finished Init!" << std::endl;

    Render();
}


void Engine::Render(){
    const auto targetFrameTime = std::chrono::microseconds(1000000 / 60);



    while(!glfwWindowShouldClose(window)){
        auto startTime = std::chrono::high_resolution_clock::now();

        glfwPollEvents();
        renderer->Draw(window);

        auto endTime = std::chrono::high_resolution_clock::now();
        auto frameTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
        if (frameTime < targetFrameTime) {
            std::this_thread::sleep_for(targetFrameTime - frameTime);
        
        }
    }
    vkContext->device.waitIdle();
}


void Engine::InitWindow(){
    glfwInit();


    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);

    window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);
}




static void framebufferResizeCallback(GLFWwindow* window, int width, int height){
    auto app = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    app->frameBufferResized = true;
}
