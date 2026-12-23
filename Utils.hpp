#pragma once
#include "Config.hpp"
#include "Backend.hpp"
#include "Disk.hpp"
#include "RiotClient.hpp"
#include <optional>
#include <expected>
#include <memory>
#include<utility>
#include<array>
#include<nlohmann/json.hpp>
#include<fstream>
#include<iostream>
#include<vector>
#include<algorithm>
#ifndef UTILS_H
#define UTILS_H
constexpr int EXIT_CODE = 67;

namespace config::utils{
    inline APPDATA CAST_TO_CONFIG(std::optional<std::expected<APPDATA, APPDATA_ERRORS>> BConfig){
        using enum APPDATA_ERRORS;
        if(BConfig.has_value()){
            auto BVal = BConfig.value();
            if(BVal.has_value()){
                APPDATA conf = BVal.value();
                return conf;
            }else{
                std::exit(1);
            }
        };
    };
    inline int ValidateResultConfigDir(std::expected<Disk_Success, Disk_Errors> SVal){
        using enum Disk_Success;
        using enum Disk_Errors;
        if(SVal.has_value()){
            switch (SVal.value()){
                case WRITE_CONFIG_DIR:
                case ALREADY_CONFIG_DIR:
                    return EXIT_CODE; 
            };
        }else{
            //TODO: send a message to the user in their terminal or console
            //TODO: HANDLE THE ERROR HERE
            std::exit(1);
        };
    }; 
};

namespace utils::ptrs{
    inline void MOVE_TO_STACK(auto* ptr_from, auto stack_to){};
};

namespace save::utils{ 
    inline int ValidateResultInitSaveFile(std::expected<Disk_Success, Disk_Errors> SVal){
        using enum Disk_Success;
        using enum Disk_Errors;
        if(SVal.has_value()){
            switch (SVal.value()){
                case WRITE_STRUCT:
                    return EXIT_CODE; 
            };
        }else{
            //TODO: send a message to the user in their terminal or console
            //TODO: HANDLE THE ERROR HERE
            exit(1);
        };
    };
};

namespace algorithms::json{
    //what if the ids are mixed up?
    inline std::vector<std::string> IdsThatAreNotInMatchSaved(std::vector<std::string>& upComingArr, const APPDATA& app){
        nlohmann::json j;
        std::ifstream ifs(app.MatchesFile);
        if(!ifs.is_open()){
            std::perror("ERROR: IFS failed to read file(line 83 Utils.hpp)");
            return{};
        };
        ifs >> j;
        ifs.close();
        std::vector<std::string> savedValues = j.value("matchesId", std::vector<std::string>{});
        std::vector<std::string> newIds;
        for(const auto& id : upComingArr){
            if(id.empty()) break;
            if(std::find(savedValues.begin(), savedValues.end(), id) == savedValues.end()){
                newIds.push_back(id);
            };
        };
        //this returns the IDS that DO NOT match from the upcoming array and the current json stored
        //this should be used in case that we have an amount of ids that we do not know how many are uknown
        return newIds;
    };
}; //end of ns algorithms::json
namespace matches::utils{
    /*
        TODO: create a function that takes from a file and loads into memory
        the match's ids the user has seen. The flow goes like this
        The user asks for a match->is in HashMap? if is not, then save it the id in the HashMap and save the match
        The user ask for a match->is in HashMap? if it is, then goes to the file MatchStats and stream it from there.
        since is heap memory allocated, the stack never overflows.
    */

    /*
        This functions ADDS to the CURRENT json file the NON-EXIST ids
    */
    inline void WriteNonExistMatches(std::array<std::string, RIOT_MAX_IDS>* arr, const APPDATA& appData){
        nlohmann::json j;
        std::ifstream ifs(appData.MatchesFile);
        if(!ifs.is_open()){
            std::perror("ERROR: IFS failed at reading the json file at MatchesFile(line 82, Utils.hpp)");
            exit(1);
        };
        ifs >> j;
        ifs.close();
        //here "j" has all the data in memory!
        //we look up if "j" contains the array
        if(arr == nullptr){
            std::perror("ERROR: nullptr in the array(line 118)");
            exit(1);
        }else{
                //we copy the upcoming ids from the internet to an inner Vector
            std::vector<std::string>upComingIds(arr->begin(), std::find(arr->begin(),arr->end(), ""));
                //compares between the upcoming ids and the file in the users computer
            std::vector<std::string>newIds = algorithms::json::IdsThatAreNotInMatchSaved(upComingIds, appData);
            if(newIds.empty()){
                return;
            };
            //we over-write the current json saved
            std::vector<std::string>savedIds = j.value("matchesId", std::vector<std::string>{});
            savedIds.insert(savedIds.begin(), newIds.begin(), newIds.end());
            j["matchesId"] = savedIds;

            std::ofstream ofs(appData.MatchesFile);
            if(!ofs.is_open()){
                std::perror("ERROR: OFS failed(line 134 Utils.hpp)");
                exit(1);
            };
            ofs << j.dump(4);
            ofs.close();
        };


    
    };
    inline std::optional<nlohmann::json> ParseMatchToJson(const MATCH_STATS& Match){
        try
        {
            auto j =nlohmann::json{
            {"win", Match.Win}, 
            {"kills", Match.Kills},
            {"deaths", Match.Death},
            {"assists", Match.Assists},
            {"itemsBuyed", Match.ItemsBuyed},
            {"visionPoints", Match.VisionPoints},
            {"wardsKilled", Match.WardsKilled},
            {"wardsPlaced", Match.WardsPlaced},
            {"totalDamage", Match.TotalDamage},
            {"queueId", Match.QueueId},
            {"cs", Match.CS},
            {"totalGold", Match.TotalGold},
            {"secondsTimeMatch", Match.SecondsTimeMatch},
            {"damagePerMinute", Match.DamagePerMinute},
            {"gameEndTimeStamp", Match.GameEndTimeStamp},
            {"gameStartTimeStamp", Match.GameStartTimestamp},
            {"teamPosition", Match.TeamPosition},
            {"matchId", Match.MatchId}
            };
            return j;
        }
        catch(const std::exception& e)
        {   
            //TODO: manage the json exception here!
            return std::nullopt;
        }
        
    };

    inline std::optional<matches::structs> ResetStructMatch(MATCH_STATS& MatchToReset){
        try
        {
            MatchToReset = {0};
            return matches::structs::RESET_STRUCT;
        }
        catch(const std::exception& e)
        {
            return std::nullopt;
        }
        
    };
};
#endif