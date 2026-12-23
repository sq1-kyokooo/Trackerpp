#include "Config.hpp"
#include<filesystem>
#include<iostream>
#include<string_view>
#include<cstdlib>

/*
    So the flow is this:
    the users opens the program->backend.cpp (who has the main()) execute this function->returns a config structure
    ->backends owns the structure (nothing has been written yet)->Calls ValidateConfig->if does exists then
    the backend replace the Config Directory with its local one and nothing changes-> if does not exists
    then backend CREATES the directory and CREATES the UserDirectory as well with the register!
*/

bool ValidateConfigDirectory(const APPDATA& config){

    if(std::filesystem::exists(config.AppDir)){
        return true;
    }else{
        return false;
    };
};
//Returns an structure nothing has been written here yet
std::expected<APPDATA, APPDATA_ERRORS> SetupConfig(){
    std::filesystem::path path;
    switch (Current_OS()){
        case OS::Windows:{
            auto result = std::getenv("APPDATA");
            if( result == nullptr){
                return std::unexpected(APPDATA_ERRORS::DIRECTORY_NOT_FOUND);
            };
            path = result;
            break;
        };
        case OS::Linux:{
            auto result = std::getenv("HOME");
            if(result == nullptr){
                return std::unexpected(APPDATA_ERRORS::DIRECTORY_NOT_FOUND);
            };
            path = result;
            break;
        }
        case OS::FreeBSD:{
            auto result = std::getenv("HOME");
            if(result == nullptr){
                return std::unexpected(APPDATA_ERRORS::DIRECTORY_NOT_FOUND);
            };
            path = result;
            break;
            
        };
        case OS::macOS:{
            auto result = std::getenv("HOME");
            if(result == nullptr){
                return std::unexpected(APPDATA_ERRORS::DIRECTORY_NOT_FOUND);
            };
            path = result;
            break;
        };
        case OS::Unknown:{
            return std::unexpected(APPDATA_ERRORS::CANNOT_DETECT_OPERATIVE_SYSTEM);
        };
    default:
        return std::unexpected(APPDATA_ERRORS::CANNOT_DETECT_OPERATIVE_SYSTEM);
    };

    std::filesystem::path LolTrackerPath = path / "LolTracker";
    //here the UserDataDir is null btw!
    APPDATA config;
    config.AppDir = LolTrackerPath;
    config.UserData = std::nullopt;
    config.RegisterDataFile = std::nullopt;
    config.ConfigFile = std::nullopt;
    config.MatchesDir = LolTrackerPath;
    config.MatchesFile.clear();
    config.arr= nullptr;
    return config;
};