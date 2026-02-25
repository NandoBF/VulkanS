#pragma once
#include "modules/RenderTypes.h"
#include "interface/UI.h"
#include <imgui.h>


class DebugOverlay {
private:
    float frameTimeSum = 0.0f;
    int frameCount = 0;
    float currentFPS = 0.0f;

public:
    DebugOverlay(){};
    ~DebugOverlay() = default;
    bool IsMouseOverWindow(){ return ImGui::GetIO().WantCaptureMouse; }

    void DrawFPSCounter(RenderStats renderStats);
};




