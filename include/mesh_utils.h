#ifndef MESH_UTILS_H
#define MESH_UTILS_H

#include <cstddef>
#include <vector>
#include <glad/glad.h>

namespace mesh_utils
{
    struct MeshData
    {
        std::vector<float> vertices;

        bool empty() const
        {
            return vertices.empty();
        }

        int vertexCount() const
        {
            return static_cast<int>(vertices.size() / 6);
        }
    };

    struct Mesh
    {
        GLuint vao = 0;
        GLuint vbo = 0;
    };

    struct IndexedMesh
    {
        GLuint vao = 0;
        GLuint vbo = 0;
        GLuint ebo = 0;
    };

    inline Mesh createPositionNormalMesh(const void* vertexData, std::size_t vertexDataSize)
    {
        Mesh mesh{};
        glGenVertexArrays(1, &mesh.vao);
        glGenBuffers(1, &mesh.vbo);

        glBindVertexArray(mesh.vao);
        glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertexDataSize), vertexData, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * static_cast<GLsizei>(sizeof(float)), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * static_cast<GLsizei>(sizeof(float)), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);

        return mesh;
    }

    inline void destroyMesh(Mesh& mesh)
    {
        if (mesh.vao != 0)
        {
            glDeleteVertexArrays(1, &mesh.vao);
            mesh.vao = 0;
        }
        if (mesh.vbo != 0)
        {
            glDeleteBuffers(1, &mesh.vbo);
            mesh.vbo = 0;
        }
    }
}

#endif
