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
    
    VulkanContext* vkContext;
    GLFWwindow* window;
    Swapchain* swapchain;
    vk::raii::DescriptorPool imguiPool = nullptr;

    void UploadFonts();


public:

    UIInstance(VulkanContext* vkC, GLFWwindow* window, Swapchain* swapchain);

    ~UIInstance(){
        vkContext->device.waitIdle();

        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();

        ImGui::DestroyContext();
    }

    void Render(vk::CommandBuffer cmd);
    void NewFrame();
};

