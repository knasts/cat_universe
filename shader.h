#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

inline std::string readTextFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "Cannot open file: " << path << "\n";
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

inline void checkShaderCompile(GLuint shader, const std::string& path)
{
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success)
    {
        return;
    }
    char log[1024];
    glGetShaderInfoLog(shader, 1024, nullptr, log);
    std::cerr << "Shader compile error in " << path << ":\n" << log << "\n";
}

inline void checkProgramLink(GLuint program)
{
    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success)
    {
        return;
    }
    char log[1024];
    glGetProgramInfoLog(program, 1024, nullptr, log);
    std::cerr << "Shader link error:\n" << log << "\n";
}

inline GLuint compileShader(GLenum type, const std::string& path)
{
    std::string source = readTextFile(path);
    const char* code = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    checkShaderCompile(shader, path);
    return shader;
}

class Shader
{
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath = "")
    {
        GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexPath);
        GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentPath);
        GLuint geometry = 0;
        if (!geometryPath.empty())
        {
            geometry = compileShader(GL_GEOMETRY_SHADER, geometryPath);
        }
        id = glCreateProgram();
        glAttachShader(id, vertex);
        glAttachShader(id, fragment);
        if (geometry != 0)
        {
            glAttachShader(id, geometry);
        }
        glLinkProgram(id);
        checkProgramLink(id);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        if (geometry != 0)
        {
            glDeleteShader(geometry);
        }
    }

    void use() const
    {
        glUseProgram(id);
    }

    void destroy()
    {
        glDeleteProgram(id);
        id = 0;
    }

    void setInt(const std::string& name, int value) const
    {
        glUniform1i(getLocation(name), value);
    }

    void setFloat(const std::string& name, float value) const
    {
        glUniform1f(getLocation(name), value);
    }

    void setVec4(const std::string& name, const glm::vec4& value) const
    {
        glUniform4fv(getLocation(name), 1, glm::value_ptr(value));
    }

    void setVec3(const std::string& name, const glm::vec3& value) const
    {
        glUniform3fv(getLocation(name), 1, glm::value_ptr(value));
    }

    void setMat3(const std::string& name, const glm::mat3& value) const
    {
        glUniformMatrix3fv(getLocation(name), 1, GL_FALSE, glm::value_ptr(value));
    }

    void setMat4(const std::string& name, const glm::mat4& value) const
    {
        glUniformMatrix4fv(getLocation(name), 1, GL_FALSE, glm::value_ptr(value));
    }

private:
    GLuint id = 0;
    mutable std::unordered_map<std::string, GLint> uniformLocations;

    GLint getLocation(const std::string& name) const
    {
        auto found = uniformLocations.find(name);
        if (found != uniformLocations.end())
        {
            return found->second;
        }
        GLint location = glGetUniformLocation(id, name.c_str());
        uniformLocations[name] = location;
        return location;
    }
};