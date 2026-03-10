#ifndef INPUT_CONTROLLER_H
#define INPUT_CONTROLLER_H

#include <algorithm>
#include <iostream>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <scene_layout.h>

namespace input_controller
{
    constexpr float MIN_AMBIENT_INTENSITY = 0.0f;
    constexpr float MAX_AMBIENT_INTENSITY = 1.0f;
    constexpr float MIN_LINEAR_ATTENUATION = 0.0f;
    constexpr float MAX_LINEAR_ATTENUATION = 1.0f;
    constexpr float MIN_QUADRATIC_ATTENUATION = 0.0f;
    constexpr float MAX_QUADRATIC_ATTENUATION = 1.0f;
    constexpr float CAMERA_SPEED = 5.5f;
    constexpr float FAST_CAMERA_MULTIPLIER = 2.0f;
    constexpr float LIGHT_MOVE_SPEED = 4.0f;
    constexpr float MOUSE_SENSITIVITY = 0.09f;
    constexpr float MIN_CAMERA_PITCH = -89.0f;
    constexpr float MAX_CAMERA_PITCH = 89.0f;
    constexpr float AMBIENT_SPEED = 0.45f;
    constexpr float ATTENUATION_SPEED = 0.35f;

    struct AppState
    {
        glm::vec3 cameraPosition = glm::vec3(0.0f, 1.9f, 9.5f);
        glm::vec3 cameraFront = glm::vec3(0.0f, -0.14f, -0.99f);
        glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
        float cameraYaw = -90.0f;
        float cameraPitch = -8.0f;
        glm::vec3 lightPosition = glm::vec3(2.5f, 4.3f, 5.5f);
        float ambientIntensity = 0.22f;
        float linearAttenuation = 0.10f;
        float quadraticAttenuation = 0.045f;
        scene_layout::LightingModel lightingModel = scene_layout::LightingModel::Lambert;
        scene_layout::ShadingMode shadingMode = scene_layout::ShadingMode::Phong;
        bool firstMouseSample = true;
        bool cursorCaptured = true;
        double lastMouseX = 0.0;
        double lastMouseY = 0.0;
        bool key1Latch = false;
        bool key2Latch = false;
        bool key3Latch = false;
        bool key4Latch = false;
        bool key5Latch = false;
        bool key6Latch = false;
        bool tabLatch = false;
    };

    inline void updateCameraFront(AppState& appState)
    {
        const float yawRadians = glm::radians(appState.cameraYaw);
        const float pitchRadians = glm::radians(appState.cameraPitch);

        glm::vec3 front;
        front.x = std::cos(yawRadians) * std::cos(pitchRadians);
        front.y = std::sin(pitchRadians);
        front.z = std::sin(yawRadians) * std::cos(pitchRadians);
        appState.cameraFront = glm::normalize(front);
    }

    inline bool pressedOnce(GLFWwindow* window, int key, bool& latch)
    {
        const bool isPressed = glfwGetKey(window, key) == GLFW_PRESS;
        const bool triggered = isPressed && !latch;
        latch = isPressed;
        return triggered;
    }

    inline void printLightingSelection(const AppState& appState)
    {
        const char* lightingLabel = "Lambert";
        switch (appState.lightingModel)
        {
        case scene_layout::LightingModel::Lambert:
            lightingLabel = "Lambert";
            break;
        case scene_layout::LightingModel::Phong:
            lightingLabel = "Phong";
            break;
        case scene_layout::LightingModel::BlinnPhong:
            lightingLabel = "Blinn-Phong";
            break;
        case scene_layout::LightingModel::Toon:
            lightingLabel = "Toon";
            break;
        }

        const char* shadingLabel = appState.shadingMode == scene_layout::ShadingMode::Gouraud ? "Gouraud" : "Phong";
        std::cout
            << "Lighting: " << lightingLabel
            << ", shading: " << shadingLabel
            << ", ambient: " << appState.ambientIntensity
            << ", linear: " << appState.linearAttenuation
            << ", quadratic: " << appState.quadraticAttenuation
            << std::endl;
    }

    inline void processMouseLook(AppState& appState, double mouseX, double mouseY)
    {
        if (!appState.cursorCaptured)
        {
            return;
        }

        if (appState.firstMouseSample)
        {
            appState.lastMouseX = mouseX;
            appState.lastMouseY = mouseY;
            appState.firstMouseSample = false;
            return;
        }

        const float xOffset = static_cast<float>(mouseX - appState.lastMouseX) * MOUSE_SENSITIVITY;
        const float yOffset = static_cast<float>(appState.lastMouseY - mouseY) * MOUSE_SENSITIVITY;

        appState.lastMouseX = mouseX;
        appState.lastMouseY = mouseY;

        appState.cameraYaw += xOffset;
        appState.cameraPitch = std::clamp(appState.cameraPitch + yOffset, MIN_CAMERA_PITCH, MAX_CAMERA_PITCH);
        updateCameraFront(appState);
    }

    inline void processInput(GLFWwindow* window, float deltaTime, AppState& appState)
    {
        const float speedMultiplier = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ? FAST_CAMERA_MULTIPLIER : 1.0f;
        const float cameraSpeed = CAMERA_SPEED * speedMultiplier * deltaTime;
        const float lightMoveSpeed = LIGHT_MOVE_SPEED * speedMultiplier * deltaTime;
        const float ambientSpeed = AMBIENT_SPEED * deltaTime;
        const float attenuationSpeed = ATTENUATION_SPEED * deltaTime;
        const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
        const glm::vec3 right = glm::normalize(glm::cross(appState.cameraFront, worldUp));

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
        }

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) appState.cameraPosition += appState.cameraFront * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) appState.cameraPosition -= appState.cameraFront * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) appState.cameraPosition -= right * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) appState.cameraPosition += right * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) appState.cameraPosition -= worldUp * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) appState.cameraPosition += worldUp * cameraSpeed;

        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) appState.lightPosition.x -= lightMoveSpeed;
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) appState.lightPosition.x += lightMoveSpeed;
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) appState.lightPosition.y += lightMoveSpeed;
        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) appState.lightPosition.y -= lightMoveSpeed;
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) appState.lightPosition.z -= lightMoveSpeed;
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) appState.lightPosition.z += lightMoveSpeed;

        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) appState.ambientIntensity += ambientSpeed;
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) appState.ambientIntensity -= ambientSpeed;
        if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) appState.linearAttenuation += attenuationSpeed;
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) appState.linearAttenuation -= attenuationSpeed;
        if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS) appState.quadraticAttenuation += attenuationSpeed;
        if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) appState.quadraticAttenuation -= attenuationSpeed;

        if (pressedOnce(window, GLFW_KEY_TAB, appState.tabLatch))
        {
            appState.cursorCaptured = !appState.cursorCaptured;
            appState.firstMouseSample = true;
            glfwSetInputMode(window, GLFW_CURSOR, appState.cursorCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        }

        if (pressedOnce(window, GLFW_KEY_1, appState.key1Latch))
        {
            appState.lightingModel = scene_layout::LightingModel::Lambert;
            printLightingSelection(appState);
        }
        if (pressedOnce(window, GLFW_KEY_2, appState.key2Latch))
        {
            appState.lightingModel = scene_layout::LightingModel::Phong;
            printLightingSelection(appState);
        }
        if (pressedOnce(window, GLFW_KEY_3, appState.key3Latch))
        {
            appState.lightingModel = scene_layout::LightingModel::BlinnPhong;
            printLightingSelection(appState);
        }
        if (pressedOnce(window, GLFW_KEY_4, appState.key4Latch))
        {
            appState.lightingModel = scene_layout::LightingModel::Toon;
            printLightingSelection(appState);
        }
        if (pressedOnce(window, GLFW_KEY_5, appState.key5Latch))
        {
            appState.shadingMode = scene_layout::ShadingMode::Gouraud;
            printLightingSelection(appState);
        }
        if (pressedOnce(window, GLFW_KEY_6, appState.key6Latch))
        {
            appState.shadingMode = scene_layout::ShadingMode::Phong;
            printLightingSelection(appState);
        }

        appState.ambientIntensity = std::clamp(appState.ambientIntensity, MIN_AMBIENT_INTENSITY, MAX_AMBIENT_INTENSITY);
        appState.linearAttenuation = std::clamp(appState.linearAttenuation, MIN_LINEAR_ATTENUATION, MAX_LINEAR_ATTENUATION);
        appState.quadraticAttenuation = std::clamp(appState.quadraticAttenuation, MIN_QUADRATIC_ATTENUATION, MAX_QUADRATIC_ATTENUATION);
    }
}

#endif
