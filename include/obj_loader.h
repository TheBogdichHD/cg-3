#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <mesh_utils.h>

namespace obj_loader
{
    struct FaceVertex
    {
        int positionIndex = -1;
        int normalIndex = -1;
    };

    inline std::string trim(const std::string& value)
    {
        std::size_t start = 0;
        while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start])) != 0)
        {
            ++start;
        }

        std::size_t end = value.size();
        while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0)
        {
            --end;
        }

        return value.substr(start, end - start);
    }

    inline int resolveIndex(int rawIndex, std::size_t count)
    {
        if (rawIndex > 0)
        {
            return rawIndex - 1;
        }

        if (rawIndex < 0)
        {
            return static_cast<int>(count) + rawIndex;
        }

        return -1;
    }

    inline FaceVertex parseFaceVertexToken(const std::string& token)
    {
        FaceVertex result;
        std::stringstream tokenStream(token);
        std::string part;
        int index = 0;

        while (std::getline(tokenStream, part, '/'))
        {
            if (!part.empty())
            {
                const int value = std::stoi(part);
                if (index == 0)
                {
                    result.positionIndex = value;
                }
                else if (index == 2)
                {
                    result.normalIndex = value;
                }
            }
            ++index;
        }

        return result;
    }

    inline void appendVertex(mesh_utils::MeshData& meshData, const glm::vec3& position, const glm::vec3& normal)
    {
        meshData.vertices.push_back(position.x);
        meshData.vertices.push_back(position.y);
        meshData.vertices.push_back(position.z);
        meshData.vertices.push_back(normal.x);
        meshData.vertices.push_back(normal.y);
        meshData.vertices.push_back(normal.z);
    }

    inline bool loadObj(const std::string& filePath, mesh_utils::MeshData& meshData, std::string& errorMessage)
    {
        if (!std::filesystem::exists(filePath))
        {
            errorMessage = "File does not exist: " + filePath;
            return false;
        }

        std::ifstream file(filePath);
        if (!file.is_open())
        {
            errorMessage = "Failed to open OBJ file: " + filePath;
            return false;
        }

        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::string line;

        while (std::getline(file, line))
        {
            const std::string content = trim(line);
            if (content.empty() || content[0] == '#')
            {
                continue;
            }

            std::stringstream lineStream(content);
            std::string prefix;
            lineStream >> prefix;

            if (prefix == "v")
            {
                glm::vec3 position{};
                lineStream >> position.x >> position.y >> position.z;
                positions.push_back(position);
            }
            else if (prefix == "vn")
            {
                glm::vec3 normal{};
                lineStream >> normal.x >> normal.y >> normal.z;
                normals.push_back(glm::normalize(normal));
            }
            else if (prefix == "f")
            {
                std::vector<FaceVertex> faceVertices;
                std::string token;
                while (lineStream >> token)
                {
                    faceVertices.push_back(parseFaceVertexToken(token));
                }

                if (faceVertices.size() < 3)
                {
                    continue;
                }

                for (std::size_t index = 1; index + 1 < faceVertices.size(); ++index)
                {
                    const FaceVertex triangle[3] = {
                        faceVertices[0],
                        faceVertices[index],
                        faceVertices[index + 1]
                    };

                    glm::vec3 trianglePositions[3]{};
                    bool validTriangle = true;
                    for (int vertex = 0; vertex < 3; ++vertex)
                    {
                        const int positionIndex = resolveIndex(triangle[vertex].positionIndex, positions.size());
                        if (positionIndex < 0 || static_cast<std::size_t>(positionIndex) >= positions.size())
                        {
                            validTriangle = false;
                            break;
                        }
                        trianglePositions[vertex] = positions[static_cast<std::size_t>(positionIndex)];
                    }

                    if (!validTriangle)
                    {
                        continue;
                    }

                    const glm::vec3 fallbackNormal = glm::normalize(glm::cross(
                        trianglePositions[1] - trianglePositions[0],
                        trianglePositions[2] - trianglePositions[0]
                    ));

                    for (int vertex = 0; vertex < 3; ++vertex)
                    {
                        const int normalIndex = resolveIndex(triangle[vertex].normalIndex, normals.size());
                        const glm::vec3 normal = (normalIndex >= 0 && static_cast<std::size_t>(normalIndex) < normals.size())
                            ? normals[static_cast<std::size_t>(normalIndex)]
                            : fallbackNormal;
                        appendVertex(meshData, trianglePositions[vertex], normal);
                    }
                }
            }
        }

        if (meshData.empty())
        {
            errorMessage = "OBJ file contains no supported triangles: " + filePath;
            return false;
        }

        return true;
    }
}

#endif