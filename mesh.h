#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <cstddef>
#include <vector>

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec3 color = glm::vec3(1.0f);
};

struct InstanceData
{
    glm::mat4 model;
    glm::vec3 color;
    float textureLayer = -1.0f;
    float emission = 0.0f;
};

class Mesh
{
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    {
        indexCount = static_cast<GLsizei>(indices.size());
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);
        glBindVertexArray(vao);
        uploadVertices(vertices);
        uploadIndices(indices);
        setupAttributes();
        glBindVertexArray(0);
    }

    void setupInstancing(size_t capacity)
    {
        instanceCapacity = capacity;
        glBindVertexArray(vao);
        glGenBuffers(1, &instanceVbo);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
        glBufferData(GL_ARRAY_BUFFER, capacity * sizeof(InstanceData), nullptr, GL_DYNAMIC_DRAW);
        setupInstanceAttributes();
        glBindVertexArray(0);
    }

    void updateInstances(const std::vector<InstanceData>& instances) const
    {
        size_t count = instances.size() < instanceCapacity ? instances.size() : instanceCapacity;
        glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(InstanceData), instances.data());
    }

    void draw() const
    {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void drawInstanced(size_t instanceCount, GLenum mode = GL_TRIANGLES) const
    {
        size_t count = instanceCount < instanceCapacity ? instanceCount : instanceCapacity;
        glBindVertexArray(vao);
        glDrawElementsInstanced(mode, indexCount, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(count));
        glBindVertexArray(0);
    }

    void destroy()
    {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteBuffers(1, &instanceVbo);
        glDeleteVertexArrays(1, &vao);
    }

private:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint instanceVbo = 0;
    GLsizei indexCount = 0;
    size_t instanceCapacity = 0;

    void uploadVertices(const std::vector<Vertex>& vertices)
    {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    }

    void uploadIndices(const std::vector<unsigned int>& indices)
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }

    void setupAttributes()
    {
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
    }

    void setupInstanceAttributes()
    {
        for (int column = 0; column < 4; column++)
        {
            GLuint location = 4 + column;
            glEnableVertexAttribArray(location);
            glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                                  (void*)(offsetof(InstanceData, model) + column * sizeof(glm::vec4)));
            glVertexAttribDivisor(location, 1);
        }
        glEnableVertexAttribArray(8);
        glVertexAttribPointer(8, 3, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)offsetof(InstanceData, color));
        glVertexAttribDivisor(8, 1);
        glEnableVertexAttribArray(9);
        glVertexAttribPointer(9, 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)offsetof(InstanceData, textureLayer));
        glVertexAttribDivisor(9, 1);
    }
};
