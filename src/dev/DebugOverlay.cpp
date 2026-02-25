#include "dev/DebugOverlay.h"
#include "imgui.h"
#include "modules/RenderTypes.h"


// TODO: Load and Save Scene from/to memory
// TODO: Add components to entity from UI

const ImVec4 COLOR_GREEN = {.0, 1., .0, 1.};
const ImVec4 COLOR_RED = {1., .0, .0, 1.};
const ImVec4 COLOR_BLUE = {.0, .0, .1, 1.};
const ImVec4 COLOR_YELLOW = {1., 1., .0, 1.};

void DebugOverlay::DrawFPSCounter(RenderStats renderStats){
    frameTimeSum += renderStats.deltaTime;
    frameCount++;

    if(frameTimeSum >= 0.5f){
        frameTimeSum = 0.0f;
        frameCount = 0;
    }
    currentFPS = renderStats.fps;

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

    window_pos.x = work_pos.x + work_size.x - PAD;
    window_pos.y = work_pos.y + PAD;
    window_pos_pivot.x = 1.0f;
    window_pos_pivot.y = 0.0f;
    
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background
    
    if (ImGui::Begin("Performance Overlay", nullptr, window_flags)) {
        
        ImVec4 fpsColor = (currentFPS >= 60.0f) ? COLOR_GREEN : 
                          (currentFPS >= 30.0f) ? COLOR_YELLOW: 
                                                  COLOR_RED;  

        ImGui::Text("FPS: ");
        ImGui::SameLine();
        ImGui::TextColored(fpsColor, "%.1f", currentFPS);
        
        float avgFrameTimeMs = (currentFPS > 0.0f) ? (1000.0f / currentFPS) : 0.0f;
        ImGui::Text("Frame Time: %.3f ms", avgFrameTimeMs);

        ImGui::Separator();

        ImGui::Text("Vertices: %zu", renderStats.vertexCount);

        if (ImGui::IsMousePosValid()) {
             ImGui::Text("Mouse: (%.1f, %.1f)", ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y);
        }
    }
    ImGui::End();

}


