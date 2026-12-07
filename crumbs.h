#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <cstddef>
#include <vector>

struct CrumbPoint
{
    glm::vec3 position;
    glm::vec3 tail;
};

class CrumbTrails
{
public:
    explicit CrumbTrails(size_t maxPoints)
    {
        capacity = maxPoints;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, capacity * sizeof(CrumbPoint), nullptr, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CrumbPoint), (void*)offsetof(CrumbPoint, position));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CrumbPoint), (void*)offsetof(CrumbPoint, tail));
        glBindVertexArray(0);
    }

    void update(const std::vector<CrumbPoint>& points) const
    {
        size_t count = points.size() < capacity ? points.size() : capacity;
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(CrumbPoint), points.data());
    }

    void draw(size_t pointCount) const
    {
        size_t count = pointCount < capacity ? pointCount : capacity;
        glBindVertexArray(vao);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(count));
        glBindVertexArray(0);
    }

    void destroy()
    {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }

private:
    GLuint vao = 0;
    GLuint vbo = 0;
    size_t capacity = 0;
};
