#include "Engine.h"
#include "GLFW/glfw3.h"
#include <iostream>
#include <memory>

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 800;

static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

void Engine::Init(){
    InitWindow();

    vkContext = std::make_unique<VulkanContext>();
    vkContext->Init(window);

    swapchain = std::make_unique<Swapchain>(vkContext.get(), window);
    pipeline = std::make_unique<Pipeline>(vkContext.get(), swapchain.get());
    renderer = std::make_unique<Renderer>(vkContext.get(), swapchain.get(), pipeline.get());
    std::cout << "Finished Init!" << std::endl;
    Render();
}


void Engine::Render(){
    while(!glfwWindowShouldClose(window)){
        glfwPollEvents();
        renderer->Draw(window);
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
