#pragma once
#include "core/VulkanContext.h"
#include "core/Swapchain.h"
#include "modules/RenderTypes.h"
#include "core/Components.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <functional>
#include <vulkan/vulkan_handles.hpp>
#include <vulkan/vulkan_raii.hpp>


class Inspector;

class DebugOverlay {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    GLFWwindow* window;
    std::unique_ptr<Inspector> inspector = std::make_unique<Inspector>();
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
    void DrawEntityEditor(Entity* entity);

};

class Inspector {
private:
    using DrawFunction = std::function<void(void*)>;

    std::unordered_map<std::type_index, DrawFunction> m_DrawFunctions;

public:

    template<typename T>
    void RegisterComponent(std::function<void(T&)> drawFunc){
        m_DrawFunctions[typeid(T)] = [drawFunc](void* compPtr){
            drawFunc(*static_cast<T*>(compPtr));
        };
    }


    template<typename T>
    void DrawComponentUI(T* component){
        if(!component) return;
        
        auto it = m_DrawFunctions.find(typeid(T));
        if(it != m_DrawFunctions.end()){
            if(ImGui::CollapsingHeader(typeid(T).name(), ImGuiTreeNodeFlags_DefaultOpen)){
                it->second(component);
            }
        } else {
            ImGui::Text("No inspector registered for %s", typeid(T).name());
        }
    }

};



