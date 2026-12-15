#pragma once
#include "Config.hpp"
#include "Backend.hpp"
#include "Disk.hpp"
#include <optional>
#include <expected>
#include <memory>
#include <vector>
#ifndef UTILS_H
#define UTILS_H
constexpr int EXIT_CODE = 67;

namespace config::utils{
    inline CONFIG CAST_TO_CONFIG(std::optional<std::expected<CONFIG, CONFIG_ERRORS>> BConfig){
        using enum CONFIG_ERRORS;
        if(BConfig.has_value()){
            auto BVal = BConfig.value();
            if(BVal.has_value()){
                CONFIG conf = BVal.value();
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
namespace matches::utils{
    /*
        TODO: create a functions that takes from a file and loads into memory
        the match's ids the user has seen. The flow goes like this
        The user asks for a match->is in HashMap? if is not, then save it the id in the HashMap and save the match
        The user ask for a match->is in HashMap? if it is, then goes to the file MatchStats and stream it from there.
        since is heap memory allocated, the stack never overflows.
    */
    inline std::expected<Disk_Success, Disk_Errors> WriteInitSeenMatchesFiles(); 
};
#endif