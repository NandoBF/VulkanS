#pragma once
#include "core/VulkanContext.h"
#include "core/Swapchain.h"
#include "modules/RenderTypes.h"
#include "core/Components.h"
#include "modules/Scene.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <memory>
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
    void DrawSceneEntities(Scene* scene);

};

class Inspector {
private:
    using DrawFunction = std::function<void(Component*)>;

    std::unordered_map<size_t, DrawFunction> m_DrawFunctions;
    std::unordered_map<size_t, std::string> m_ComponentNames;

public:

    template<typename T>
    void RegisterComponent(const std::string& name, std::function<void(T&)> drawFunc){
       size_t typeID = Component::GetTypeID<T>(); 
        m_ComponentNames[typeID] = name;
        m_DrawFunctions[typeID] = [drawFunc](Component* compPtr){
            drawFunc(*static_cast<T*>(compPtr));
        };
    }


    template<typename T>
    void DrawComponentUI(size_t typeID, T* component){
        if(!component) return;
        
        auto it = m_DrawFunctions.find(typeID);
        if(it != m_DrawFunctions.end()){
            if(ImGui::CollapsingHeader(m_ComponentNames[typeID].c_str(), ImGuiTreeNodeFlags_DefaultOpen)){
                it->second(component);
            }
        } else {
            ImGui::Text("No inspector registered for %s", typeid(T).name());
        }
    }

};



