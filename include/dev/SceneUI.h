#pragma once
#include "core/Components.h"
#include "core/VulkanContext.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <vulkan/vulkan_raii.hpp>
#include <functional>

class Inspector;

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


class SceneUI {
private:
    VulkanContext* vkContext;
    Swapchain* swapchain;
    GLFWwindow* window;

    std::unique_ptr<Inspector> inspector = std::make_unique<Inspector>();
    vk::raii::DescriptorPool imguiPool = nullptr;

    void InitInspector();
    bool IsMouseOverWindow(){ return ImGui::GetIO().WantCaptureMouse; }

public:
    SceneUI(VulkanContext* vkC, GLFWwindow* window, Swapchain* swapchain);

    ~SceneUI() = default;
    void DrawEntityEditor(Entity* entity);
    Entity* DrawSceneEntities(const std::vector<Entity*> sceneEntities);
    void NewFrame();
    void Cleanup();
    void Render(vk::CommandBuffer cmd);
};





