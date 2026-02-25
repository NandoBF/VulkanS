#include "dev/SceneUI.h"
#include <GLFW/glfw3.h>

const ImVec4 COLOR_GREEN = {.0, 1., .0, 1.};
const ImVec4 COLOR_RED = {1., .0, .0, 1.};
const ImVec4 COLOR_BLUE = {.0, .0, .1, 1.};
const ImVec4 COLOR_YELLOW = {1., 1., .0, 1.};

Entity* SceneUI::DrawSceneEntities(const std::vector<Entity*> sceneEntities){
    if(sceneEntities.empty()) return nullptr;

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing | 
        ImGuiWindowFlags_NoNav;

    const float PAD = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos = viewport->WorkPos;
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;

    window_pos.x = 350 + PAD;
    window_pos.y = work_size.y / 2;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background

    Entity* clickedEntity = nullptr;
    if (ImGui::Begin("Scene Entities", nullptr, window_flags)) {
        int i = 0;
        for(auto& entity : sceneEntities){
            bool clicked = ImGui::Button(entity->getName().c_str());
            if(clicked) clickedEntity = entity;
        }
        ImGui::Separator();

    }
    ImGui::End();

    return clickedEntity;
}



void SceneUI::DrawEntityEditor(Entity* entity){
    if(entity == nullptr) return;

    ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;
    const float PAD = 10.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos = viewport->WorkPos;
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;

    window_pos.x = 350 + PAD;
    window_pos.y = PAD;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;

    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowSize(ImVec2(350, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background
    //
    if (ImGui::Begin("EntityDisplay", nullptr, window_flags)) {

        ImGui::Text("Entity: ");
        ImGui::SameLine();
        ImGui::TextColored(COLOR_GREEN, "%s", entity->getName().c_str());
        
        ImGui::Separator();

        const auto& components = entity->GetAllComponents();
        for(const auto& [typeID, baseComponent] : entity->GetAllComponents()){
            inspector->DrawComponentUI(typeID, baseComponent);
        }

    }
    ImGui::End();

}


// Inspection UI for entity components
void SceneUI::InitInspector(){

    inspector->RegisterComponent<TransformComponent>("Transform", [](TransformComponent& transform){
        ImGui::DragFloat3("Position", &transform.position.x, 0.1f);

        // convert quaternion to euler
        glm::vec3 euler = glm::degrees(glm::eulerAngles(transform.rotation));
        if(ImGui::DragFloat3("Rotation", &euler.x, 0.1f)){
            transform.rotation = glm::quat(glm::radians(euler));
        }

        ImGui::DragFloat3("Scale", &transform.scale.x, 0.1f);
    });

    
    inspector->RegisterComponent<MeshComponent>("Mesh", [](MeshComponent& meshComp){
    });
}




