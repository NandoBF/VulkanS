#pragma once
#include "core/VulkanContext.h"
#include "core/Swapchain.h"
#include "modules/RenderTypes.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>


class DebugOverlay {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    GLFWwindow* window;
    vk::raii::DescriptorPool imguiPool = nullptr;

    float frameTimeSum = 0.0f;
    int frameCount = 0;
    float currentFPS = 0.0f;

    void UploadFonts();
    void InitInspector();

public:
    DebugOverlay(VulkanContext* vkC, GLFWwindow* window, Swapchain* swapchain);
    ~DebugOverlay();

    void NewFrame();

    void Render(vk::CommandBuffer cmd);
    void Cleanup();
    bool IsMouseOverWindow(){ return ImGui::GetIO().WantCaptureMouse; }

    void DrawFPSCounter(RenderStats renderStats);
};




