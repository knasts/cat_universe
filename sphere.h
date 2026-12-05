#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <vector>
#include "mesh.h"

inline std::vector<Vertex> generateSphereVertices(float radius, int stacks, int sectors)
{
    std::vector<Vertex> vertices;
    vertices.reserve((stacks + 1) * (sectors + 1));
    for (int i = 0; i <= stacks; i++)
    {
        float v = static_cast<float>(i) / stacks;
        float phi = glm::pi<float>() * v;
        for (int j = 0; j <= sectors; j++)
        {
            float u = static_cast<float>(j) / sectors;
            float theta = glm::two_pi<float>() * u;
            glm::vec3 normal(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            vertices.push_back({normal * radius, normal, glm::vec2(u, 1.0f - v)});
        }
    }
    return vertices;
}

inline std::vector<unsigned int> generateSphereIndices(int stacks, int sectors)
{
    std::vector<unsigned int> indices;
    indices.reserve(stacks * sectors * 6);
    for (int i = 0; i < stacks; i++)
    {
        for (int j = 0; j < sectors; j++)
        {
            unsigned int a = i * (sectors + 1) + j;
            unsigned int b = a + sectors + 1;
            indices.insert(indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
    return indices;
}

inline Mesh createSphereMesh(float radius, int stacks, int sectors)
{
    return Mesh(generateSphereVertices(radius, stacks, sectors), generateSphereIndices(stacks, sectors));
}
