#pragma once
#include <chrono>
#define GLFW_INCLUDE_VULKAN
#define STB_IMAGE_IMPLEMENTATION
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include "core/Renderer.h"
#include "Swapchain.h"
#include "modules/RenderTypes.h"
#include <memory>
#include <GLFW/glfw3.h>


// Basically just for memory management
struct WindowSystem {
    GLFWwindow* window;

    ~WindowSystem(){
        glfwDestroyWindow(window);
        glfwTerminate();
    }
};


class Engine {
private:
    const int targetFrameRate = 60;
    RenderStats renderStats{};
    WindowSystem windowSystem{};
    std::unique_ptr<VulkanContext> vkContext; 

    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<Swapchain> swapchain;
    std::unique_ptr<Pipeline> pipeline;
    std::unique_ptr<Pipeline> debugPipeline;

    std::unique_ptr<ResourceManager> resourceManager;

    void InitWindow();

    std::chrono::high_resolution_clock::time_point lastFrameTimePoint;
    std::chrono::high_resolution_clock::time_point frameStartTime;
    const std::chrono::microseconds targetFrameTime = std::chrono::microseconds(1000000 / targetFrameRate);


    // 
    ScenesVector scenes;

    bool firstMouse = true;
    float lastX = 400, lastY = 300;

    void ProcessInput(float deltaTime);

    static void mouse_callback(GLFWwindow* window, double xpos, double ypos); 
    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);

public:
    bool frameBufferResized;

    ~Engine() = default;

    bool isRunning() const;

    float BeginFrame();
    void EndFrame();
    void Init();
    void Cleanup();



    // NOTE: DO NOT FREE THIS POINTER YOU FUCKING IDIOT
    /**
     * @brief Returns a pointer to the Engine's resource manager
     *
     * @pointer_lifetime The ruturned pointer's lifetime is managed by the engine and should not be freed.
     *
     * @return ResourceManager*
     */
    ResourceManager* GetResourceManager(){ return resourceManager.get(); }


    /**
     * @brief Creates a new scene in the engine and returns a pointer to it
     *
     * @pointer_lifetime The pointer is managed by the engine. Do not free it outside
     * @return Pointer to new scene 
     */
    Scene* CreateScene();
    Scene* GetScene();
};
