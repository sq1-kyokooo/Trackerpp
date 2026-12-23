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

//To validate if user does not exists!
//this is a json file read
std::expected<Save_File_Success, Save_File_Errors>ValidateIfUserExist(const std::filesystem::path &FullPath){
    std::ifstream in(FullPath);
    nlohmann::json json;
    try{
        in >> json;
        if(json.contains("Puuid")){
            //it means exists
            in.close();
            return Save_File_Success::USER_EXISTS;
        }else{
            return std::unexpected(Save_File_Errors::USER_DOES_NOT_EXIST);
        };
    }catch(const std::exception& ex){
        return std::unexpected(Save_File_Errors::IN_ERROR);
    };


};

//Execute once we get user Puuid not twice
std::expected<Save_File_Success, Save_File_Errors>SavePuuidPlayer(const PLAYER& Player, const APPDATA& Config){
    //here is supposed to load the full path
    //UserDataPath->Config->UserDataDir-> C:\AppData\LolTracker in windows ~/home/user/LolTracker unix systems
    if(Config.UserData.has_value()){
            std::filesystem::path UserDataPath = *Config.UserData;
            if(ValidateIfUserExist(UserDataPath).has_value()){
                //there's nothing to write so we return true!
                return Save_File_Success::USER_EXISTS;
            }else{
                try{
                    std::ifstream in(UserDataPath);
                    nlohmann::json json;
                    if(in.is_open()){
                        in >> json;
                        in.close();
                    };
                    std::ofstream of(UserDataPath);
                    if(of.is_open()){
                        json["gameName"] = Player.Name;
                        json["tagLine"] = Player.TagLine;
                        json["Puuid"] = Player.Puuid;
                        of << json.dump(4);
                        of.close();
                    }else{
                        return std::unexpected(Save_File_Errors::OF_STREAM_ERROR);
                    };
                    return Save_File_Success::PUUID_PLAYER_SAVED;
                }catch(const nlohmann::json::exception& ex){
                    return std::unexpected(Save_File_Errors::JSON_READ_ERROR);
                };
            };
    }else{
        return std::unexpected(Save_File_Errors::STRUCT_ERROR);
    };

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
std::expected<Disk_Success, Disk_Errors> WriteMatchIntoFile(const APPDATA& Config, MATCH_STATS& Match){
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
                MatchJson[Match.MatchId] = result;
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
