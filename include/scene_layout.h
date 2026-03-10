#ifndef SCENE_LAYOUT_H
#define SCENE_LAYOUT_H

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace scene_layout
{
    enum class LightingModel : int
    {
        Lambert = 0,
        Phong = 1,
        BlinnPhong = 2,
        Toon = 3
    };

    enum class ShadingMode : int
    {
        Gouraud = 0,
        Phong = 1
    };

    struct Material
    {
        glm::vec3 baseColor;
        float specularStrength;
        float shininess;
    };

    struct SceneObjectConfig
    {
        std::string label;
        std::string meshPath;
        glm::mat4 model;
        Material material;
    };

    inline std::vector<SceneObjectConfig> createSceneObjects()
    {
        return {
            {
                "snowman",
                "models/snowman.obj",
                glm::translate(glm::mat4(1.0f), glm::vec3(-3.2f, -1.9f, 0.0f)) *
                    glm::scale(glm::mat4(1.0f), glm::vec3(1.35f)),
                { glm::vec3(0.92f, 0.95f, 1.0f), 0.15f, 20.0f }
            },
            {
                "tux",
                "models/tux.obj",
                glm::translate(glm::mat4(1.0f), glm::vec3(0.8f, -1.55f, -0.8f)) *
                    glm::rotate(glm::mat4(1.0f), 0.45f, glm::vec3(0.0f, 1.0f, 0.0f)) *
                    glm::scale(glm::mat4(1.0f), glm::vec3(1.5f)),
                { glm::vec3(0.82f, 0.56f, 0.33f), 0.4f, 48.0f }
            },
            {
                "firefox",
                "models/firefox.obj",
                glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, -1.85f, -3.0f)) *
                    glm::rotate(glm::mat4(1.0f), -0.6f, glm::vec3(0.0f, 1.0f, 0.0f)) *
                    glm::scale(glm::mat4(1.0f), glm::vec3(1.4f)),
                { glm::vec3(0.3f, 0.68f, 0.88f), 0.65f, 72.0f }
            }
        };
    }
}

#endif
