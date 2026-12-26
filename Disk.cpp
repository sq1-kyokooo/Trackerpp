/*
All of the definitions written here are meant to be used in the Backend.cpp file. Not by their own.
*/
#include<fstream>
#include<iostream>
#include<string>
#include<filesystem>
#include "Disk.hpp"
#include<expected>
#include<nlohmann/json.hpp>
#include "Config.hpp"
#include "Utils.hpp"
#include<cstdio>

//this executes after validations!
//this is validating USER DATA not CONFIG directory
//do not confuse for futher actions!
std::expected<Disk_Success, Disk_Errors> InitSaveFile(APPDATA& config){
    std::filesystem::path FullPath = config.AppDir / "UserData.json";
    if(std::filesystem::exists(FullPath)){
        config.UserData = FullPath;
        return Disk_Success::WRITE_STRUCT;
    };
    std::filesystem::create_directories(config.AppDir);
    std::ofstream File(FullPath);
    if(File.is_open()){
        File<<"{}";
        File.close();
        config.UserData = FullPath;
        return Disk_Success::WRITE_STRUCT;
    }else{
        return std::unexpected(Disk_Errors::INIT_SAVE_FILE_ERROR);
    };
};

std::optional<Disk_Success> SavePuuidPlayer(const PLAYER& Player, const APPDATA& app){
    //here is supposed to load the full path
    //UserDataPath->Config->UserDataDir-> C:\AppData\LolTracker in windows ~/home/user/LolTracker unix systems
    if(!app.UserData.has_value()){
        return std::nullopt;
    };
    if(!std::filesystem::exists(*app.UserData)){
        return std::nullopt;
    };

    try{
        nlohmann::json j;
        std::ifstream ifs(*app.UserData);
        if(!ifs.is_open()){
            return std::nullopt;
        };
        ifs >> j;
        ifs.close();
        j["players"][Player.Puuid]["gameName"] = Player.Name;
        j["players"][Player.Puuid]["tagLine"] = Player.TagLine;
        j["lastPuuid"] = Player.Puuid;
        std::ofstream ofs(*app.UserData);
        
        if(!ofs.is_open()){
            return std::nullopt;
        };

        ofs<<j.dump(4);
        return Disk_Success::WRITE_STRUCT;

    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return std::nullopt;
    }

};


std::expected<Disk_Success, Disk_Errors> WriteConfigDirectory(const APPDATA& config){
    if(ValidateConfigDirectory(config)){
        return Disk_Success::ALREADY_CONFIG_DIR;
    }else{
        try
        {
            std::filesystem::create_directories(config.AppDir);
            return Disk_Success::WRITE_CONFIG_DIR;
        }
        catch(const std::exception& e)
        {
            return std::unexpected(Disk_Errors::WRITE_ERROR);
        }
        
    };
};

//the init config file, this ofc is just the init
//it means it does not expect to have any value besides UserData
/*
    config struct:{
        ConfigFile : it doesn't ?,
        UserData : have value,
        RegisterData : might ?,
        Matches: might ?
    }
*/
std::expected<Disk_Success, Disk_Errors> WriteConfigFile(APPDATA& config){
    if(!ValidateConfigDirectory(config)){
        return std::unexpected(Disk_Errors::CONFIG_PATH_ERROR);
    };
    //it means the dir is existing
    nlohmann::json json;
    std::filesystem::path ConfigFile = config.ConfigFile.value_or(config.AppDir / "ConfigInit.json");
    std::ofstream of(ConfigFile);
    if(!of.is_open()){
        return std::unexpected(Disk_Errors::OF_STREAM_ERROR);
    }else{

        json["appRootConfig"] = ConfigFile;
        json["userDataFile"] = (config.UserData.has_value()) ? nlohmann::json(config.UserData->string()) : nlohmann::json(nullptr);
        json["appLogRegister"] = (config.RegisterDataFile.has_value()) ? nlohmann::json(config.RegisterDataFile->string()) : nlohmann::json(nullptr);
        json["appMatchesRegister"] = (std::filesystem::exists(config.MatchesFile)) ? nlohmann::json(config.MatchesFile) : nlohmann::json(nullptr);
        json["apiKey"] = config.ApiKey;
        of << json.dump(4);
        of.close();
        config.ConfigFile = ConfigFile;
        return Disk_Success::WRITE_INIT_CONFIG;
    };

};



    //this function expects to have this structure:
    /*
        config ={
            appDir = have value,
            configDir = Have Value,
            UserDataDir = Have Value,
            MatchStats = null, <---this one will be updated
        }
    */
std::expected<Disk_Success, Disk_Errors> WriteInitMatchFile(APPDATA& config){
        std::filesystem::path MatchPathFile = config.MatchesDir / "Matches.json";
        if(std::filesystem::exists(MatchPathFile)){
            config.MatchesFile = MatchPathFile;
            return Disk_Success::WRITE_STRUCT;
        };
        std::filesystem::create_directories(config.MatchesDir);
        std::ofstream File(MatchPathFile);
        if(File.is_open()){
            File<<"{}";
            File.close();
            config.MatchesFile = MatchPathFile;
            return Disk_Success::WRITE_STRUCT;
        }else{
            return std::unexpected(Disk_Errors::INIT_SAVE_FILE_ERROR);
        };

};

//per file? or in bulk way?
std::expected<Disk_Success, Disk_Errors> WriteMatchIntoFile(const APPDATA& Config, MATCH_STATS& Match, const std::string& puuid){
    if(std::filesystem::exists(Config.MatchesDir)){
        //json here btw
        nlohmann::json MatchJson;
        std::ifstream ifs;
        try{
            ifs.open(Config.MatchesFile);
            if(ifs.is_open()){
                ifs >> MatchJson;
                ifs.close();
            }else{
                std::perror("std::ifstream failed to open MatchesPath");
                return std::unexpected(Disk_Errors::IFS_ERROR);
            };
        }catch(const std::exception& exp){
            return std::unexpected(Disk_Errors::IFS_ERROR);
        };

        //here we are adding to the buffer

        auto result = matches::utils::ParseMatchToJson(Match);
        if(!result.has_value()){
            //TODO: Make a function that let the user knows that some matches arent addable to the data
            std::perror("matches::utils::ParseMatchToJson failed for some weird reason");
            return std::unexpected(Disk_Errors::JSON_ERROR);
        }else{
            std::ofstream ofs;
            ofs.open(Config.MatchesFile);
            if(!ofs.is_open()){
                //TODO: Handle error!
                std::perror("Not able to open std::ofstream for MatchesPath");
                return std::unexpected(Disk_Errors::OF_STREAM_ERROR);
            }else{
                MatchJson[puuid][Match.MatchId] = *result;
                ofs << MatchJson;
                ofs.close();
                matches::utils::ResetStructMatch(Match);
                return Disk_Success::WRITE_STRUCT;
            };
        
        };

    }else{
        return std::unexpected(Disk_Errors::CONFIG_PATH_ERROR);
    };
};

std::optional<Disk_Success>WriteApi(const APPDATA& app){
    nlohmann::json j;
    if(!app.ConfigFile.has_value()){
        return std::nullopt;
    };
    std::ifstream ifs(*app.ConfigFile);
    if(!ifs.is_open()){
        return std::nullopt;
    };
    try{
        ifs >> j;
        ifs.close();
        j["apiKey"] = app.ApiKey;
        std::ofstream ofs(*app.ConfigFile);
        if(!ofs.is_open()){
            return std::nullopt;
        };
        ofs <<j;
        ofs.close();
        return Disk_Success::WRITE_API;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return std::nullopt;
    };
};

std::optional<std::string>LoadApi(APPDATA& app){
    std::ifstream ifs(app.AppDir / "ConfigInit.json");
    if(!ifs.is_open()){
        return std::nullopt;
    };
    try{
        nlohmann::json j;
        ifs >> j;
        ifs.close();
        return j.at("apiKey").get<std::string>();

    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return std::nullopt;
    }
}