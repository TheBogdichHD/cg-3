#include <iostream>
#include <string>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <input_controller.h>
#include <mesh_utils.h>
#include <obj_loader.h>
#include <scene_layout.h>
#include <shader_utils.h>
#include <window_utils.h>

using namespace std;

constexpr int WINDOW_WIDTH = 1920;
constexpr int WINDOW_HEIGHT = 1080;
constexpr float FOV_DEGREES = 45.0f;
constexpr float NEAR_PLANE = 0.1f;
constexpr float FAR_PLANE = 100.0f;
constexpr float CLEAR_R = 0.08f;
constexpr float CLEAR_G = 0.08f;
constexpr float CLEAR_B = 0.1f;
constexpr float CLEAR_A = 1.0f;
constexpr float LIGHT_MARKER_SCALE = 0.4f;

struct SceneMesh
{
    mesh_utils::Mesh mesh;
    int vertexCount = 0;

    bool isValid() const
    {
        return mesh.vao != 0 && vertexCount > 0;
    }
};

struct RenderItem
{
    GLuint vao = 0;
    int vertexCount = 0;
    glm::mat4 model = glm::mat4(1.0f);
    scene_layout::Material material{};
};

struct UniformLocations
{
    GLint model = -1;
    GLint view = -1;
    GLint projection = -1;
    GLint normalMatrix = -1;
    GLint baseColor = -1;
    GLint lightPos = -1;
    GLint lightColor = -1;
    GLint viewPos = -1;
    GLint ambientIntensity = -1;
    GLint linearAttenuation = -1;
    GLint quadraticAttenuation = -1;
    GLint specularStrength = -1;
    GLint shininess = -1;
    GLint lightingModel = -1;
    GLint shadingMode = -1;
    GLint toonLevels = -1;
    GLint useUnlitColor = -1;
};

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    void* userPointer = glfwGetWindowUserPointer(window);
    if (userPointer == nullptr)
    {
        return;
    }

    input_controller::AppState* appState = static_cast<input_controller::AppState*>(userPointer);
    input_controller::processMouseLook(*appState, xpos, ypos);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    (void)window;
    glViewport(0, 0, width, height);
}

bool loadMeshFromPath(const std::string& meshPath, SceneMesh& sceneMesh, std::string& errorMessage)
{
    mesh_utils::MeshData meshData;
    if (!obj_loader::loadObj(meshPath, meshData, errorMessage))
    {
        return false;
    }

    sceneMesh.mesh = mesh_utils::createPositionNormalMesh(
        meshData.vertices.data(),
        meshData.vertices.size() * sizeof(float)
    );
    sceneMesh.vertexCount = meshData.vertexCount();
    return true;
}

bool loadSceneMesh(const scene_layout::SceneObjectConfig& config, SceneMesh& sceneMesh, std::string& errorMessage)
{
    return loadMeshFromPath(config.meshPath, sceneMesh, errorMessage);
}

UniformLocations getUniformLocations(GLuint shaderProgram)
{
    UniformLocations locations;
    locations.model = glGetUniformLocation(shaderProgram, "uModel");
    locations.view = glGetUniformLocation(shaderProgram, "uView");
    locations.projection = glGetUniformLocation(shaderProgram, "uProjection");
    locations.normalMatrix = glGetUniformLocation(shaderProgram, "uNormalMatrix");
    locations.baseColor = glGetUniformLocation(shaderProgram, "uBaseColor");
    locations.lightPos = glGetUniformLocation(shaderProgram, "uLightPos");
    locations.lightColor = glGetUniformLocation(shaderProgram, "uLightColor");
    locations.viewPos = glGetUniformLocation(shaderProgram, "uViewPos");
    locations.ambientIntensity = glGetUniformLocation(shaderProgram, "uAmbientIntensity");
    locations.linearAttenuation = glGetUniformLocation(shaderProgram, "uLinearAttenuation");
    locations.quadraticAttenuation = glGetUniformLocation(shaderProgram, "uQuadraticAttenuation");
    locations.specularStrength = glGetUniformLocation(shaderProgram, "uSpecularStrength");
    locations.shininess = glGetUniformLocation(shaderProgram, "uShininess");
    locations.lightingModel = glGetUniformLocation(shaderProgram, "uLightingModel");
    locations.shadingMode = glGetUniformLocation(shaderProgram, "uShadingMode");
    locations.toonLevels = glGetUniformLocation(shaderProgram, "uToonLevels");
    locations.useUnlitColor = glGetUniformLocation(shaderProgram, "uUseUnlitColor");
    return locations;
}

void printControls()
{
    std::cout << "Controls:" << std::endl;
    std::cout << "  1-4: Lambert / Phong / Blinn-Phong / Toon" << std::endl;
    std::cout << "  5-6: Gouraud / Phong shading" << std::endl;
    std::cout << "  R/F: ambient up/down" << std::endl;
    std::cout << "  T/G: linear attenuation up/down" << std::endl;
    std::cout << "  Y/H: quadratic attenuation up/down" << std::endl;
    std::cout << "  WASD: move, Q/E: down/up, mouse: look around" << std::endl;
    std::cout << "  I/K: light z, J/L: light x, U/O: light y" << std::endl;
    std::cout << "  Left Shift: faster movement, Tab: release/capture mouse, Esc: exit" << std::endl;
}

void runRenderLoop(
    GLFWwindow* window,
    GLuint shaderProgram,
    const vector<RenderItem>& sceneItems,
    const SceneMesh& lightMarkerMesh,
    const UniformLocations& uniformLocations,
    input_controller::AppState& appState
)
{
    float lastFrame = static_cast<float>(glfwGetTime());

    while (!glfwWindowShouldClose(window))
    {
        const float currentFrame = static_cast<float>(glfwGetTime());
        const float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        input_controller::processInput(window, deltaTime, appState);

        int fbWidth = 1;
        int fbHeight = 1;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        const float aspect = static_cast<float>(fbWidth) / static_cast<float>(fbHeight > 0 ? fbHeight : 1);

        glClearColor(CLEAR_R, CLEAR_G, CLEAR_B, CLEAR_A);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 projection = glm::perspective(glm::radians(FOV_DEGREES), aspect, NEAR_PLANE, FAR_PLANE);
        const glm::mat4 view = glm::lookAt(appState.cameraPosition, appState.cameraPosition + appState.cameraFront, appState.cameraUp);

        glUseProgram(shaderProgram);
        glUniformMatrix4fv(uniformLocations.view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(uniformLocations.projection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(uniformLocations.lightPos, 1, glm::value_ptr(appState.lightPosition));
        glUniform3f(uniformLocations.lightColor, 1.0f, 0.96f, 0.9f);
        glUniform3fv(uniformLocations.viewPos, 1, glm::value_ptr(appState.cameraPosition));
        glUniform1f(uniformLocations.ambientIntensity, appState.ambientIntensity);
        glUniform1f(uniformLocations.linearAttenuation, appState.linearAttenuation);
        glUniform1f(uniformLocations.quadraticAttenuation, appState.quadraticAttenuation);
        glUniform1i(uniformLocations.lightingModel, static_cast<int>(appState.lightingModel));
        glUniform1i(uniformLocations.shadingMode, static_cast<int>(appState.shadingMode));
        glUniform1i(uniformLocations.toonLevels, 4);
        glUniform1i(uniformLocations.useUnlitColor, 0);

        for (const RenderItem& item : sceneItems)
        {
            const glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(item.model));
            glUniformMatrix4fv(uniformLocations.model, 1, GL_FALSE, glm::value_ptr(item.model));
            glUniformMatrix3fv(uniformLocations.normalMatrix, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform3fv(uniformLocations.baseColor, 1, glm::value_ptr(item.material.baseColor));
            glUniform1f(uniformLocations.specularStrength, item.material.specularStrength);
            glUniform1f(uniformLocations.shininess, item.material.shininess);

            glBindVertexArray(item.vao);
            glDrawArrays(GL_TRIANGLES, 0, item.vertexCount);
            glBindVertexArray(0);
        }

        if (lightMarkerMesh.isValid())
        {
            const glm::mat4 markerModel = glm::translate(glm::mat4(1.0f), appState.lightPosition) *
                glm::scale(glm::mat4(1.0f), glm::vec3(LIGHT_MARKER_SCALE));
            const glm::mat3 markerNormalMatrix = glm::inverseTranspose(glm::mat3(markerModel));

            glUniformMatrix4fv(uniformLocations.model, 1, GL_FALSE, glm::value_ptr(markerModel));
            glUniformMatrix3fv(uniformLocations.normalMatrix, 1, GL_FALSE, glm::value_ptr(markerNormalMatrix));
            glUniform3f(uniformLocations.baseColor, 1.0f, 0.95f, 0.35f);
            glUniform1f(uniformLocations.specularStrength, 0.0f);
            glUniform1f(uniformLocations.shininess, 1.0f);
            glUniform1i(uniformLocations.useUnlitColor, 1);

            glBindVertexArray(lightMarkerMesh.mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, lightMarkerMesh.vertexCount);
            glBindVertexArray(0);

            glUniform1i(uniformLocations.useUnlitColor, 0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

int main()
{
    GLFWwindow* window = window_utils::createWindowAndInitOpenGL(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        "OpenGL Tasks",
        framebuffer_size_callback
    );
    if (window == nullptr)
    {
        return -1;
    }

    string vertexShaderCode = shader_utils::readTextFile("shaders/basic.vert");
    string fragmentShaderCode = shader_utils::readTextFile("shaders/basic.frag");

    if (vertexShaderCode.empty())
    {
        std::cout << "Using bundled vertex shader..." << std::endl;
        vertexShaderCode = shader_utils::defaultVertexShader;
    }
    if (fragmentShaderCode.empty())
    {
        std::cout << "Using bundled fragment shader..." << std::endl;
        fragmentShaderCode = shader_utils::defaultFragmentShader;
    }

    const GLuint shaderProgram = shader_utils::createShaderProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());

    input_controller::AppState appState;
    glfwSetWindowUserPointer(window, &appState);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    printControls();

    const UniformLocations uniformLocations = getUniformLocations(shaderProgram);
    const vector<scene_layout::SceneObjectConfig> sceneConfigs = scene_layout::createSceneObjects();

    vector<SceneMesh> sceneMeshes;
    vector<RenderItem> sceneItems;
    sceneMeshes.reserve(sceneConfigs.size());
    sceneItems.reserve(sceneConfigs.size());

    for (const scene_layout::SceneObjectConfig& config : sceneConfigs)
    {
        SceneMesh sceneMesh;
        std::string errorMessage;
        if (!loadSceneMesh(config, sceneMesh, errorMessage))
        {
            std::cout << "Skipping model " << config.label << ": " << errorMessage << std::endl;
            continue;
        }

        sceneItems.push_back({ sceneMesh.mesh.vao, sceneMesh.vertexCount, config.model, config.material });
        sceneMeshes.push_back(sceneMesh);
    }

    if (sceneItems.empty())
    {
        std::cout << "No OBJ models were loaded. Add scene assets to the models directory." << std::endl;
        glDeleteProgram(shaderProgram);
        glfwTerminate();
        return -1;
    }

    SceneMesh lightMarkerMesh;
    std::string lightMarkerError;
    if (!loadMeshFromPath("models/light.obj", lightMarkerMesh, lightMarkerError))
    {
        std::cout << "Skipping light marker: " << lightMarkerError << std::endl;
    }

    runRenderLoop(
        window,
        shaderProgram,
        sceneItems,
        lightMarkerMesh,
        uniformLocations,
        appState
    );

    for (SceneMesh& sceneMesh : sceneMeshes)
    {
        mesh_utils::destroyMesh(sceneMesh.mesh);
    }
    if (lightMarkerMesh.isValid())
    {
        mesh_utils::destroyMesh(lightMarkerMesh.mesh);
    }

    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}