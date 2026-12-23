/*
    std::string is needed to store in constexpr
    pragma once is needed to avoid duplicate code in headers
*/
#pragma once
#include<string_view>
#include<string>
#include<cstdint>
#include<stdfloat>
#include<expected>
#include<optional>
#include<nlohmann/json.hpp>
#include<httplib.h>
#include<array>
#include "ApiKey.hpp" //real key lives here, NOT in git (see ApiKey.example.hpp)
#ifndef RIOT_CONFIG_CPP
#define RIOT_CONFIG_CPP
#define RIOT_MAX_IDS 50
#define RIOT_RANKED_SOLOQ 420

//we use defined APIs for unified next to the endpoint
namespace RIOT::REGION{
    inline constexpr std::string_view API_AMERICAS = "https://americas.api.riotgames.com";
    inline constexpr std::string_view API_ASIA     = "https://asia.api.riotgames.com";
    inline constexpr std::string_view API_EUROPE   = "https://europe.api.riotgames.com";

};
namespace RIOT::API{
    //uses the GameName/TagLine
    inline constexpr std::string_view ACCOUNT_V1 =  "/riot/account/v1/accounts/by-riot-id";
    namespace MATCHV5{
        inline constexpr std::string_view MATCHES_BY_PUUID = "/lol/match/v5/matches/by-puuid"; //add {}/ids at the end of the url
    }; //end of ns MATCHV5
}; //end of ns RIOT::API

/*
    Data Definition
*/
typedef struct{
    std::string Name;
    std::string Puuid;
    std::string TagLine; //With TagLine means #Tag in the GameName
}PLAYER;

//User response
typedef struct{
    bool Win; //win =true, lost=false;
    short Kills, Death, Assists, ItemsBuyed, VisionPoints, WardsPlaced, WardsKilled;
    int TotalDamage;
    int QueueId;
    int CS, TotalGold, SecondsTimeMatch; //time match is in SECONDS
    float DamagePerMinute; //Per minute statistics NO approximation until second decimal
    std::int64_t GameEndTimeStamp;
    std::int64_t GameStartTimestamp;
    std::string TeamPosition;
    std::string MatchId;

}MATCH_STATS;

namespace matches{
    enum class structs{
        RESET_STRUCT
    };
};




namespace api_calls{
    std::expected<PLAYER, int> CallRiotForPlayerPuuid(std::string GameName, std::string TagLine);

/*
    Backends recieves the MATCH_STATS endpoint call, so firts it calls the SearchMatchData
    thats defined here, then it calls the ExtractDataFromMatch that's defined here as well.
    if SearchMatchData fails, it will return directly the error to the backend who called this function
    if it failed lower, applies the same
*/

    std::expected<nlohmann::json, httplib::StatusCode> SearchMatchData(std::string MatchId);
    std::optional<MATCH_STATS> ExtractDataFromMatch(nlohmann::json &json, std::string PlayerPuuid);

    //this functions returns the array of ids, should look like this: [LA2_3231232, LA2_XXXXX], based on region btw
    std::array<std::string, RIOT_MAX_IDS> GetMatchesIds(const PLAYER& p);
}; //end of namespace api_calls

#endif