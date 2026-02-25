#pragma once
#include "core/VulkanContext.h"
#include "core/Swapchain.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>


// Singleton implementation by Loki Astari & ShadowRanger
// at
// https://stackoverflow.com/questions/1008019/how-do-you-implement-the-singleton-design-pattern

class UIInstance{
private:
    UIInstance(VulkanContext* vkC, GLFWwindow* window, Swapchain* swapchain);
    
    VulkanContext* vkContext;
    GLFWwindow* window;
    Swapchain* swapchain;
    vk::raii::DescriptorPool imguiPool = nullptr;

    void UploadFonts();

    ~UIInstance(){
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();

        ImGui::DestroyContext();
    }

public:
    static UIInstance& getInstance(VulkanContext* vkC = nullptr,
                           GLFWwindow* window = nullptr,
                           Swapchain* swapchain = nullptr){
        static UIInstance instance{ vkC, window, swapchain };
        return instance;
    }

    UIInstance(UIInstance const&) = delete;
    void operator=(UIInstance const&) = delete;

    void Render(vk::CommandBuffer cmd);
    void NewFrame();
};

