/*
    This header is for defining utilities to save data into the User Disk
    the format to save the data IS JSON, not .bin, not .txt(except the logs ofc), JSON.
    that is the easiest way and most portable one for data...

    ALL variables here like OS_PATH, FullPath, Player &p, are meant to be given in the BACKEND.CPP file
    NOT IN another file except is NECESSARY
*/

#pragma once
#ifndef DISK
#define DISK
#include "RiotClient.hpp"
#include<filesystem>
#include<expected>
#include "Config.hpp"
enum class Disk_Success{
    WRITE_INIT_CONFIG,
    WRITE_CONFIG_DIR,
    ALREADY_CONFIG_DIR,
    WRITE_INIT_SAVE,
    WRITE_STRUCT,   
};
enum class Disk_Errors{
    CONFIG_NO_VALUE,
    WRITE_ERROR,
    WRITE_JSON_ERROR,
    OF_STREAM_ERROR,
    CONFIG_PATH_ERROR,
    INIT_SAVE_FILE_ERROR,
    IFS_ERROR,
    JSON_ERROR
};

//this is for reading and writing file operations in the User_Data.json file
//DO NOT mix this with the DISK operations such as InitSaveFile!
enum class Save_File_Errors{
    READ_ERROR,
    USER_DOES_NOT_EXIST,
    IN_ERROR,
    MATCH_CANNOT_BE_SAVED,
    OF_STREAM_ERROR,
    JSON_READ_ERROR,
    STRUCT_ERROR
};
enum class Save_File_Success{
    PUUID_PLAYER_SAVED,
    USER_EXISTS,
};
//first we need to start a save file, so we init one
std::expected<Disk_Success, Disk_Errors> InitSaveFile(APPDATA& config);

//we take reference to write from the RAM memory so we do not own the data
std::expected<Save_File_Success, Save_File_Errors> SavePuuidPlayer(const PLAYER& Player, const APPDATA& Config);

//validation if user does not exists 
//we validate if user does not exists to write first (execute AFTER InitSaveFile)
//this function is to READ the file NOT TO modify it!
std::expected<Save_File_Success, Save_File_Errors> ValidateIfUserExist(const std::filesystem::path &FullPath);


/*
-----CONFIG FUNCTIONS-----
*/
std::expected<Disk_Success, Disk_Errors> WriteConfigDirectory(const APPDATA& config);
std::expected<Disk_Success, Disk_Errors> WriteConfigFile(APPDATA& config);


/*
    MATCHES FUNCTIONS
*/
std::expected<Disk_Success, Disk_Errors> WriteMatchIntoFile(const APPDATA& Config, MATCH_STATS& Match);
std::expected<Disk_Success, Disk_Errors> WriteInitMatchFile(APPDATA& Config);
    /*
        TODO: create a functions that takes from a file and loads into memory
        the match's ids the user has seen. The flow goes like this
        The user asks for a match->is in HashMap? if is not, then save it the id in the HashMap and save the match
        The user ask for a match->is in HashMap? if it is, then goes to the file MatchStats and stream it from there.
        since is heap memory allocated, the stack never overflows.
    */
#endif