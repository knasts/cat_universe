#pragma once
#include <GL/glew.h>
#include <iostream>
#include <string>
#include <vector>
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

const bool FLIP_TEXTURES_VERTICALLY = true;

inline GLuint createTextureFromPixels(const unsigned char* pixels, int width, int height)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

inline GLuint loadTextureFromFile(const std::string& path)
{
    stbi_set_flip_vertically_on_load(FLIP_TEXTURES_VERTICALLY ? 1 : 0);
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!pixels)
    {
        std::cerr << "Cannot load texture: " << path << "\n";
        return 0;
    }
    GLuint texture = createTextureFromPixels(pixels, width, height);
    stbi_image_free(pixels);
    return texture;
}

inline GLuint loadTextureFromMemory(const unsigned char* data, int size)
{
    stbi_set_flip_vertically_on_load(FLIP_TEXTURES_VERTICALLY ? 1 : 0);
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
    if (!pixels)
    {
        std::cerr << "Cannot decode embedded texture\n";
        return 0;
    }
    GLuint texture = createTextureFromPixels(pixels, width, height);
    stbi_image_free(pixels);
    return texture;
}

inline GLuint createWhiteTexture()
{
    const unsigned char white[4] = {255, 255, 255, 255};
    return createTextureFromPixels(white, 1, 1);
}

inline GLuint createTextureArray(const std::vector<unsigned char*>& images, int width, int height)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, width, height, static_cast<GLsizei>(images.size()), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    for (size_t layer = 0; layer < images.size(); layer++)
    {
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, static_cast<GLint>(layer), width, height, 1, GL_RGBA, GL_UNSIGNED_BYTE, images[layer]);
    }
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    return texture;
}

inline GLuint createWhiteTextureArray()
{
    unsigned char white[4] = {255, 255, 255, 255};
    return createTextureArray(std::vector<unsigned char*>{white}, 1, 1);
}

inline bool loadImageLayers(const std::vector<std::string>& paths, std::vector<unsigned char*>& images, int& width, int& height)
{
    stbi_set_flip_vertically_on_load(FLIP_TEXTURES_VERTICALLY ? 1 : 0);
    for (const std::string& path : paths)
    {
        int imageWidth = 0;
        int imageHeight = 0;
        int channels = 0;
        unsigned char* pixels = stbi_load(path.c_str(), &imageWidth, &imageHeight, &channels, 4);
        if (!pixels)
        {
            std::cerr << "Cannot load texture: " << path << "\n";
            return false;
        }
        if (images.empty())
        {
            width = imageWidth;
            height = imageHeight;
        }
        else if (imageWidth != width || imageHeight != height)
        {
            std::cerr << "Texture size differs from the first layer: " << path << "\n";
            stbi_image_free(pixels);
            return false;
        }
        images.push_back(pixels);
    }
    return !images.empty();
}

inline GLuint loadTextureArray(const std::vector<std::string>& paths)
{
    std::vector<unsigned char*> images;
    int width = 0;
    int height = 0;
    GLuint texture = 0;
    if (loadImageLayers(paths, images, width, height))
    {
        texture = createTextureArray(images, width, height);
    }
    else
    {
        texture = createWhiteTextureArray();
    }
    for (unsigned char* image : images)
    {
        stbi_image_free(image);
    }
    return texture;
}
