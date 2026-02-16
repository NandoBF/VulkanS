#pragma once
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/geometric.hpp"
#include "glm/matrix.hpp"
#include "glm/trigonometric.hpp"
#include <cmath>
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

struct Plane {
    glm::vec3 normal;
    float distance;
    
    void normalize(){
        float length = glm::length(normal);
        normal /= length;
        distance /= length;
    }
};

struct Frustum {
    Plane top, bottom, right, left, far, near;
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
        dirtyView = true;
    }

public:
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw; float Pitch;

    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    float AspectRatio;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    glm::mat4 viewMatrix = glm::mat4(1.0f);
    glm::mat4 invViewMatrix = glm::mat4(1.0f);

    glm::mat4 projMatrix = glm::mat4(1.0f);
    glm::mat4 invProjMatrix = glm::mat4(1.0f);

    bool dirtyView = true;
    bool dirtyProj = true;
    bool canMove = false;

    Camera(glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float yaw = -90.0f, float pitch = 0.0f, float aspectRatio = 1.77f) 
           : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(2.5f), MouseSensitivity(0.1f),
            Zoom(45.0f), AspectRatio(aspectRatio) 
    {
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }


    glm::mat4 GetViewMatrix(glm::vec3 position) {
        if(dirtyView){
            viewMatrix = glm::lookAt(position, position + Front, Up);
            invViewMatrix = glm::inverse(viewMatrix);
            dirtyView = false;
        } 
        return viewMatrix;
    }

    glm::mat4 GetProjectionMatrix(float aspectRatio, float fov, float nearPlane, float farPlane) {
        // Right handed, Zero to one depth
        projMatrix = glm::perspectiveRH_ZO(glm::radians(fov), aspectRatio, nearPlane, farPlane);
        projMatrix[1][1] *= -1;

        invProjMatrix = glm::inverse(projMatrix);

        return projMatrix;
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

    Frustum GetFrustum(glm::mat4 view, glm::mat4 proj) {
        Frustum f;

        glm::mat4 vp = proj * view;


        glm::vec4 row0 = glm::vec4(vp[0][0], vp[1][0], vp[2][0], vp[3][0]);
        glm::vec4 row1 = glm::vec4(vp[0][1], vp[1][1], vp[2][1], vp[3][1]);
        glm::vec4 row2 = glm::vec4(vp[0][2], vp[1][2], vp[2][2], vp[3][2]);
        glm::vec4 row3 = glm::vec4(vp[0][3], vp[1][3], vp[2][3], vp[3][3]);


        // Extract Planes (Gribb-Hartmann Method)
        // x: -w to w, y: -w to w, z: 0 to w
        
        // Left Plane: x >= -w (Row3 + Row0)
        f.left.normal       = glm::vec3(row3 + row0);
        f.left.distance     = (row3 + row0).w;

        // Right Plane: x <= w (Row3 - Row0)
        f.right.normal      = glm::vec3(row3 - row0);
        f.right.distance    = (row3 - row0).w;
        
        // Bottom Plane: y >= -w (Row3 + Row1)
        f.bottom.normal     = glm::vec3(row3 + row1);
        f.bottom.distance   = (row3 + row1).w;

        // Top Plane: y <= w (Row3 - Row1)
        f.top.normal        = glm::vec3(row3 - row1);
        f.top.distance      = (row2 - row1).w;

        // Near Plane: z >= 0 (Row2)
        f.near.normal       = glm::vec3(row2);
        f.near.distance     = row2.w;

        // Far Plane: z <= w (Row3 - Row2)
        f.far.normal        = glm::vec3(row3 - row2);
        f.far.distance      = (row3 - row2).w;

        f.left.normalize();
        f.right.normalize();
        f.bottom.normalize();
        f.top.normalize();
        f.near.normalize();
        f.far.normalize();

        return f;

    }


    glm::vec3 CalculateRayDirection(double mouseX, double mouseY, int screenWidth, int screenHeight){
        float x = (2.0f * mouseX) / screenWidth - 1.0f;
        float y = 1.0f - (2.0f * mouseY) / screenHeight;
        float z = 1.0f;

        // Convert to clip space
        glm::vec3 ray_nds = glm::vec3(x,y,z);
        glm::vec4 ray_clip = glm::vec4(x, y, -1.0f, 1.0f);

        // Converto to view space
        glm::vec4 ray_eye = invProjMatrix * ray_clip;

        // Z to -1 to point forward. W = 0.0f to treat it as a direction not point
        ray_eye = glm::vec4(ray_eye.x, ray_eye.y, -1.0f, 0.0f);

        // Convert to world space
        glm::vec3 ray_wor = invViewMatrix * ray_eye;

        ray_wor = glm::normalize(ray_wor);
        return ray_wor;
    }

};

