#pragma once
#ifndef CONFIG_HEADERS
#define CONFIG_HEADERS
#include <filesystem>
#include <string_view>
#include <expected>
#include <optional>
#include <unordered_map>
/*
    The setup config returns a NULL in UserData Directory, it has to be filled in Disk.CPP
    WE DO NOT SAVE USER DATA AS A STRUCTURE HERE!
    WE DO NOT WRITE INTO DIKS, LEAVE THAT FUNCTION TO DISK.HPP
*/
typedef struct{
    std::filesystem::path AppDir;//root app directory: Config file, UserDataFile, Registers
    std::optional<std::filesystem::path> ConfigFile;
    std::optional<std::filesystem::path> RegisterDataFile;
    //its a file not a directory
    std::optional<std::filesystem::path>UserData;
    std::optional<std::filesystem::path>Matches;
    std::unordered_map<int, long>* MatchHash;
}CONFIG;

enum class CONFIG_ERRORS{
    CANNOT_DETECT_OPERATIVE_SYSTEM,
    DIRECTORY_NOT_FOUND,
    WRITE_CONFIG_ERROR,
    READ_CONFIG_ERROR
};

//this value takes at compile time
//to detect which OS is, then wee need to excetute GetOsName()
//which is defined at compile time ofc
enum class OS{
    Windows,
    macOS,
    Linux,
    FreeBSD,
    Unknown
};

constexpr OS Current_OS() noexcept{
    #if defined(_WIN32)
        return OS::Windows;
    #elif defined(__APPLE__) && defined(__MACH__)
        return OS::macOS;
    #elif defined(__linux__)
        return OS::Linux;
    #elif defined(__FreeBSD__)
        return OS::FreeBSD;
    #else
        return OS::Unknown;
    #endif

};

//we run GetOSName here!
//it returns a CONFIG VALUE STRUCTURE which is owned by the BACKEND.cpp!
std::expected<CONFIG, CONFIG_ERRORS> SetupConfig();
bool ValidateConfigDirectory(const CONFIG& config);
#endif
