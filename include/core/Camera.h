#pragma once
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/quaternion_geometric.hpp"
#include "glm/geometric.hpp"
#include "glm/trigonometric.hpp"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


enum CameraMovement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};


class Camera {
private:

    void updateCameraVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);

        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up = glm::normalize(glm::cross(Right, Front));
    }

public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw; float Pitch;

    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    float AspectRatio;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f),
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float yaw = -90.0f, float pitch = 0.0f, float aspectRatio = 1.77f) 
           : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(2.5f), MouseSensitivity(0.1f),
            Zoom(45.0f), AspectRatio(aspectRatio) 
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }


    // TODO: Optimize this with caching
    glm::mat4 GetViewMatrix() const {
        return glm::lookAt(Position, Position + Front, Up);
    }

    glm::mat4 GetProjectionMatrix() const {
        // Right handed, Zero to one depth
        glm::mat4 proj = glm::perspectiveRH_ZO(glm::radians(Zoom), AspectRatio, 0.1f, 1000.0f);
        proj[1][1] *= -1;
        return proj;
    }

    void ProcessKeyboard(CameraMovement direction, float deltaTime){
        float velocity = MovementSpeed * deltaTime;
        switch (direction) {
            case FORWARD: Position += Front * velocity; break;
            case BACKWARD: Position -= Front * velocity; break;
            case LEFT: Position -= Right * velocity; break;
            case RIGHT: Position += Right * velocity; break;
            case UP: Position += WorldUp * velocity; break;
            case DOWN: Position -= WorldUp * velocity; break;
            default:
                break;
        }
    }

    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true){
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        if(constrainPitch){
            if(Pitch > 89.0f) Pitch = 89.0f;
            if(Pitch < -89.0f) Pitch = -89.0f;
        }

        updateCameraVectors();
    }

    void SetAspectRatio(float width, float height){
        if(height > 0){
            AspectRatio = width / height;
        }
    }
};

