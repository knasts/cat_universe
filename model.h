#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include "mesh.h"
#include "texture.h"

struct Model
{
    Mesh mesh;
    GLuint texture;
};

inline glm::vec4 readMaterialColor(const aiMaterial* material)
{
    aiColor4D color(1.0f, 1.0f, 1.0f, 1.0f);
    if (material->Get(AI_MATKEY_BASE_COLOR, color) != aiReturn_SUCCESS)
    {
        material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
    }
    return glm::vec4(color.r, color.g, color.b, color.a);
}

inline GLuint loadMaterialTexture(const aiScene* scene, const aiMaterial* material, const std::string& modelDirectory)
{
    aiString path;
    bool found = material->GetTexture(aiTextureType_BASE_COLOR, 0, &path) == aiReturn_SUCCESS ||
                 material->GetTexture(aiTextureType_DIFFUSE, 0, &path) == aiReturn_SUCCESS;
    if (!found)
    {
        return 0;
    }
    const aiTexture* embedded = scene->GetEmbeddedTexture(path.C_Str());
    if (embedded && embedded->mHeight == 0)
    {
        return loadTextureFromMemory(reinterpret_cast<const unsigned char*>(embedded->pcData), static_cast<int>(embedded->mWidth));
    }
    if (embedded)
    {
        std::cerr << "Uncompressed embedded textures are not supported\n";
        return 0;
    }
    return loadTextureFromFile(modelDirectory + "/" + path.C_Str());
}

inline void appendMesh(const aiMesh* mesh, const glm::vec4& color, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices)
{
    unsigned int baseIndex = static_cast<unsigned int>(vertices.size());
    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;
        vertex.position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
        vertex.normal = mesh->HasNormals() ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z) : glm::vec3(0.0f, 1.0f, 0.0f);
        vertex.uv = mesh->HasTextureCoords(0) ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y) : glm::vec2(0.0f);
        vertex.color = glm::vec3(color);
        vertices.push_back(vertex);
    }
    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        const aiFace& face = mesh->mFaces[i];
        if (face.mNumIndices != 3)
        {
            continue;
        }
        indices.push_back(baseIndex + face.mIndices[0]);
        indices.push_back(baseIndex + face.mIndices[1]);
        indices.push_back(baseIndex + face.mIndices[2]);
    }
}

inline glm::mat4 computeNormalizationMatrix(const std::vector<Vertex>& vertices, float targetSize)
{
    glm::vec3 minCorner(std::numeric_limits<float>::max());
    glm::vec3 maxCorner(std::numeric_limits<float>::lowest());
    for (const Vertex& vertex : vertices)
    {
        minCorner = glm::min(minCorner, vertex.position);
        maxCorner = glm::max(maxCorner, vertex.position);
    }
    glm::vec3 size = maxCorner - minCorner;
    float largestSide = std::max(size.x, std::max(size.y, size.z));
    glm::vec3 center = (minCorner + maxCorner) * 0.5f;
    glm::mat4 matrix = glm::scale(glm::mat4(1.0f), glm::vec3(targetSize / largestSide));
    return glm::translate(matrix, -center);
}

inline void applyMatrix(std::vector<Vertex>& vertices, const glm::mat4& matrix)
{
    glm::mat3 normalMatrix = glm::mat3(matrix);
    for (Vertex& vertex : vertices)
    {
        vertex.position = glm::vec3(matrix * glm::vec4(vertex.position, 1.0f));
        vertex.normal = glm::normalize(normalMatrix * vertex.normal);
    }
}

inline Model createEmptyModel()
{
    return Model{Mesh(std::vector<Vertex>(), std::vector<unsigned int>()), 0};
}

inline Model loadModel(const std::string& path, float targetSize)
{
    Assimp::Importer importer;
    unsigned int flags = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices;
    const aiScene* scene = importer.ReadFile(path, flags);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
    {
        std::cerr << "Assimp failed to load " << path << ": " << importer.GetErrorString() << "\n";
        return createEmptyModel();
    }
    std::string modelDirectory = std::filesystem::path(path).parent_path().string();
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    GLuint texture = 0;
    for (unsigned int i = 0; i < scene->mNumMeshes; i++)
    {
        const aiMesh* mesh = scene->mMeshes[i];
        const aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        appendMesh(mesh, readMaterialColor(material), vertices, indices);
        if (texture == 0)
        {
            texture = loadMaterialTexture(scene, material, modelDirectory);
        }
    }
    applyMatrix(vertices, computeNormalizationMatrix(vertices, targetSize));
    std::cout << "Loaded " << path << ": " << vertices.size() << " vertices, " << indices.size() / 3 << " triangles\n";
    return Model{Mesh(vertices, indices), texture};
}
