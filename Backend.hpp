/*
    THIS header is to define API paths in the backend

*/

#pragma once
#include"RiotClient.hpp"
#include<httplib.h>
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
    inline constexpr std::string_view GetMatchStats ="/getMatchStats";
};

std::expected<PLAYER, httplib::StatusCode> GetPlayerPuuid(std::string GameName, std::string TagLine);
std::expected<MATCH_STATS, httplib::StatusCode> MatchStats(std::string MatchId);




//to init stuff
inline std::optional<std::expected<APPDATA, APPDATA_ERRORS>> InitConfigBackend(){
    auto Result = SetupConfig();
    if(!Result){
        return std::unexpected(Result.error());
    }
    return Result.value();
};