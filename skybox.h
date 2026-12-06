#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>
#include "mesh.h"
#include "texture.h"

inline GLuint loadCubemap(const std::vector<std::string>& paths)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    stbi_set_flip_vertically_on_load(0);
    for (size_t face = 0; face < paths.size(); face++)
    {
        int width = 0;
        int height = 0;
        int channels = 0;
        unsigned char* pixels = stbi_load(paths[face].c_str(), &width, &height, &channels, 4);
        if (!pixels)
        {
            std::cerr << "Cannot load skybox face: " << paths[face] << "\n";
            continue;
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        stbi_image_free(pixels);
    }
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return texture;
}

inline Mesh createCubeMesh()
{
    std::vector<Vertex> vertices;
    for (int i = 0; i < 8; i++)
    {
        glm::vec3 position((i & 1) ? 1.0f : -1.0f, (i & 2) ? 1.0f : -1.0f, (i & 4) ? 1.0f : -1.0f);
        vertices.push_back({position, glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f)});
    }
    std::vector<unsigned int> indices = {
        0, 1, 3, 0, 3, 2,
        4, 6, 7, 4, 7, 5,
        0, 2, 6, 0, 6, 4,
        1, 5, 7, 1, 7, 3,
        0, 4, 5, 0, 5, 1,
        2, 3, 7, 2, 7, 6};
    return Mesh(vertices, indices);
}
