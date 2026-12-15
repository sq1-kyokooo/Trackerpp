/*
    This piece of code is what we will use to ask Riot's API 
    for data!

    We DO NOT want to use this piece of code unless is necessary!
    
*/
#include<httplib.h>
#include<iostream>
#include "RiotClient.hpp"
#include<format>
//we use defined APIs for unified next to the endpoint
//Httpclient to consult to Riot's API
httplib::Client RClient = [] {
    httplib::Client c(std::string(RIOT::REGION::API_AMERICAS));
    c.set_default_headers(httplib::Headers{{"X-Riot-Token", std::string(KEY::API_KEY)}});
    return c;
}();


//Use this method if not Puuid is provided by the user
//validate if Puuid exist on local first!
std::expected<PLAYER, int> CallRiotForPlayerPuuid(std::string GameName, std::string TagLine){
    std::string url = std::string(RIOT::API::ACCOUNT_V1);
    url += std::format("/{}/{}", GameName, TagLine);
    auto res = RClient.Get(url);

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
        return std::unexpected(httplib::StatusCode::NotFound_404);
    };
};