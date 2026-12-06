#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <vector>
#include "mesh.h"

inline Mesh createRingMesh(int segments)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(segments);
    indices.reserve(segments);
    for (int i = 0; i < segments; i++)
    {
        float angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
        vertices.push_back({glm::vec3(std::cos(angle), 0.0f, std::sin(angle)), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f)});
        indices.push_back(static_cast<unsigned int>(i));
    }
    return Mesh(vertices, indices);
}
