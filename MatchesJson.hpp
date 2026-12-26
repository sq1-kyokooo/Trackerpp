#pragma once
#ifndef MATCHES_JSN
#define MATCHES_JSN
#include<nlohmann/json.hpp>
#include<optional>
#include<string>
#include<cstdint>
#include<iostream>
#include"RiotClient.hpp"

/*
    Backends recieves the MATCH_STATS endpoint call, so firts it calls the SearchMatchData
    thats defined here, then it calls the ExtractDataFromMatch that's defined here as well.
    if SearchMatchData fails, it will return directly the error to the backend who called this function
    if it failed lower, applies the same
*/

    //finds the player (by puuid) inside the match and copies its stats into MATCH_STATS
    //returns nullopt if the player is not in the match or if a field is missing
    inline std::optional<MATCH_STATS> SearchPlayerData(const nlohmann::json& MatchDTO, const std::string& puuid){
        try{
            const auto& info = MatchDTO.at("info");
            for(const auto& p : info.at("participants")){
                if(p.at("puuid") != puuid) continue;

                MATCH_STATS m{};
                //match data
                m.MatchId = MatchDTO.at("metadata").at("matchId").get<std::string>();
                m.QueueId = info.at("queueId").get<int>();
                m.GameStartTimestamp = info.at("gameStartTimestamp").get<std::int64_t>();
                //old matches do not have gameEndTimestamp, and their gameDuration comes in milliseconds
                m.GameEndTimeStamp = info.value("gameEndTimestamp", std::int64_t{0});
                const auto duration = info.at("gameDuration").get<std::int64_t>();
                m.SecondsTimeMatch = static_cast<int>(info.contains("gameEndTimestamp") ? duration : duration / 1000);

                //player data
                m.Win = p.at("win").get<bool>();
                m.Kills = p.at("kills").get<short>();
                m.Death = p.at("deaths").get<short>();
                m.Assists = p.at("assists").get<short>();
                m.ItemsBuyed = p.at("itemsPurchased").get<short>();
                m.VisionPoints = p.at("visionScore").get<short>();
                m.WardsPlaced = p.at("wardsPlaced").get<short>();
                m.WardsKilled = p.at("wardsKilled").get<short>();
                m.TotalDamage = p.at("totalDamageDealtToChampions").get<int>();
                m.TotalGold = p.at("goldEarned").get<int>();
                //CS = minions + jungle monsters
                m.CS = p.at("totalMinionsKilled").get<int>() + p.at("neutralMinionsKilled").get<int>();
                m.TeamPosition = p.at("teamPosition").get<std::string>();
                m.ChampionName = p.at("championName").get<std::string>();
                if(m.SecondsTimeMatch > 0){
                    m.DamagePerMinute = static_cast<float>(m.TotalDamage) * 60.0f / static_cast<float>(m.SecondsTimeMatch);
                };
                return m;
            };
            return std::nullopt;
        }catch(const nlohmann::json::exception& e){
            std::cerr << "ERROR: SearchPlayerData: " << e.what() << std::endl;
            return std::nullopt;
        };
    };

#endif