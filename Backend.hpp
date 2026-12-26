/*
    THIS header is to define API paths in the backend

*/

#pragma once
#include<nlohmann/json.hpp>
#include<filesystem>
#include<fstream>
#include<iostream>
#include<string>
#include<string_view>
#include<expected>
#include "Config.hpp"
#include<optional>
namespace API_PATH::V1{
    inline constexpr std::string_view GetPuuid ="/getPuuid";
    //example of an ID: LA2_2312321321 as an string btw
    inline constexpr std::string_view GetMatchesById = "/getMatch";
    //requires ID, this endpoint is called AFTER GetMatchId otherwise 
    //there's no way to get the stats without the ID of the match
    //the response is locally, first loads the matches into disk then respons from disk
    inline constexpr std::string_view  GetLocalMatches = "/localMatches";
    
    //endpoint to return the local users
    inline constexpr std::string_view GetLocalUsers = "/localPuuid";

    //endpoint to update the local API key
    inline constexpr std::string_view UpdateKey = "/updateKey";
};
//the front asks for /api/getMatch and the backend knows it as /getMatch: this accepts both
//it is a regular expression, "(?:/api)?" means "maybe it starts with /api"
inline std::string Route(std::string_view path){
    return "(?:/api)?" + std::string(path);
};
inline std::optional<nlohmann::json> ReturnLocalMatches(const APPDATA& app){
    if(!std::filesystem::exists(app.MatchesFile)){
        return std::nullopt;
    };
    //we load it from memory to return it 
    nlohmann::json j;
    std::ifstream ifs(app.MatchesFile);
    if(!ifs.is_open()){
        //is not possible to work with an unnopen file!
        return std::nullopt;
    };

    try{
        ifs >> j;
        ifs.close();
        return j;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return std::nullopt;
    };
};
inline std::optional<nlohmann::json> ReturnLocalUsers(const APPDATA& app){
    if(!std::filesystem::exists(*app.UserData)){
        return std::nullopt;
    };
    //same logic for Return local matches;
    nlohmann::json j;
    std::ifstream ifs(*app.UserData);
    if(!ifs.is_open()){
        return std::nullopt;
    };
    try{
        ifs >> j;
        ifs.close();
        return j;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return std::nullopt;
    }
};

//to init stuff
inline std::optional<std::expected<APPDATA, APPDATA_ERRORS>> InitConfigBackend(){
    auto Result = SetupConfig();
    if(!Result){
        return std::unexpected(Result.error());
    }
    return Result.value();
};