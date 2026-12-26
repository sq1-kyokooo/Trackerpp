/*
    This piece of code is what we will use to ask Riot's API 
    for data!

    We DO NOT want to use this piece of code unless is necessary!
    
*/
#include<httplib.h>
#include<nlohmann/json.hpp>
#include<string>
#include<vector>
#include<iostream>
#include "RiotClient.hpp"
#include<format>
#include<array>
#include<utility>
#include<exception>
#include<cstdio>

//Use this method if not Puuid is provided by the user
//validate if Puuid exist on local first!
std::expected<PLAYER, int> api_calls::CallRiotForPlayerPuuid(std::string GameName, std::string TagLine, httplib::Client& RClient){
    std::string url = std::string(RIOT::API::ACCOUNT_V1);
    url += std::format("/{}/{}", GameName, TagLine);
    auto res = RClient.Get(url);
    if(!res){
        return std::unexpected(httplib::StatusCode::BadGateway_502);        
    };
    if(res->status == 200){
        try{
            nlohmann::json DATA = nlohmann::json::parse(res->body);
            PLAYER Player={
                DATA["gameName"],
                DATA["puuid"],
                DATA["tagLine"]
            };
            return Player;
        }catch(const nlohmann::json::exception& e){
            return std::unexpected(httplib::StatusCode::InternalServerError_500);
        };

    }else{
        return std::unexpected(res->status);
    };
};

std::expected<std::array<std::string, RIOT_MAX_IDS>,int> api_calls::GetMatchesIds(const std::string& puuid, httplib::Client& RClient){
    std::string url = std::string(RIOT::API::MATCHV5::MATCHES_BY_PUUID);
    url += std::format("/{}/ids?queue={}&count={}", puuid, RIOT_RANKED_SOLOQ, RIOT_MAX_IDS);
    auto res = RClient.Get(url);
    if(!res){
        return std::unexpected(502);    
    };
    if(res->status == 200){
        try{
            //logic code
            //the format id expected is an array of strings
            nlohmann::json j = nlohmann::json::parse(res->body);
            //array
            std::array<std::string, RIOT_MAX_IDS> ids;
            std::size_t i = 0;
            for(std::string s : j){
                ids[i++] = std::move(s);
            };
            return ids;

        }catch(const nlohmann::json::exception& e){
            std::perror("ERROR: failed to read/assign the array");
            return std::unexpected(500);
        };

    }else{
        std::string error ="ERROR: status code not valid ";
        error += std::to_string(res->status);
        std::cout<<error<<std::endl;
        return std::unexpected(res->status);
    };
};

//returns an individual match
std::optional<nlohmann::json> api_calls::AskForMatch(const std::string& id, httplib::Client& RClient){
    std::string url = std::string(RIOT::API::MATCHV5::MATCH_BY_ID);
    url += std::format("/{}", id);
    std::vector<std::string> MatchPuuids;
    auto res = RClient.Get(url);
    if(!res){
        return std::nullopt;
    };
    if(res->status != 200){
            return std::nullopt;
    };
    try{
        return nlohmann::json::parse(res->body);
    }catch(const std::exception& e){
        std::perror("ERROR: to parse json line 97");
        return std::nullopt;
    };
    
};
