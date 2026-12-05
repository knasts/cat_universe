#pragma once
#include <filesystem>
#include <string>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

inline std::filesystem::path getExecutableDirectory()
{
    char buffer[MAX_PATH];
    DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(std::string(buffer, length)).parent_path();
}

inline std::string resolveProjectPath(const std::string& relativePath)
{
    return (getExecutableDirectory() / relativePath).string();
}
