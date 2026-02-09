#pragma once
#include <glm/glm.hpp>
#include "GLFW/glfw3.h"


class Input {
private:
    static GLFWwindow* window;

public:
    static void Init(GLFWwindow* windowHandle){
        window = windowHandle;
    }

    static bool IsKeyPressed(int keycode){
        auto state = glfwGetKey(window, keycode);
        return state == GLFW_PRESS || state == GLFW_REPEAT;
    }

    static bool IsMouseButtonPressed(int button){
        auto state = glfwGetMouseButton(window, button);
        return state == GLFW_PRESS;
    }

    static glm::vec2 GetMousePosition(){
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        return { (float)xpos, (float)ypos };
    }
};
