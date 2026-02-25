#pragma once
#include <cstddef>

struct RenderStats {
    float deltaTime = 0.0f;
    float fps = 0.0f;

    size_t drawCalls = 0;
    size_t vertexCount = 0;
    size_t triangleCount = 0;


    void Reset(){
        drawCalls = 0;
        vertexCount = 0;
        triangleCount = 0;
    }
};
