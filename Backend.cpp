/*
    This piece of code is what the frontend WILL CALL each time it needs data from Riot
    the flow is like this
    Front->backend->RiotClient
    if something else is needed, then it will be executed directly from the backend
    for example: writing into a file to store user data, cache, user options
    RiotClient will only be executed when league data is queried, not otherwise
*/
#include<string>
#include <httplib.h>
#include "Backend.hpp"
#include "RiotClient.hpp"
#include<iostream>
#include<expected>
#include"Disk.hpp"
#include "Utils.hpp"
#include<memory>
#include<format>
#include <utility>
httplib::Server svr;

int main(){
    std::optional<std::expected<CONFIG, CONFIG_ERRORS>> Config = InitConfigBackend();
    CONFIG sConfig = config::utils::CAST_TO_CONFIG(Config);
    std::expected<Disk_Success, Disk_Errors> _Disk = WriteConfigDirectory(sConfig);
    {int _r = config::utils::ValidateResultConfigDir(_Disk);};
    
    std::expected<Disk_Success, Disk_Errors> _rS = InitSaveFile(sConfig);
    {int _l = save::utils::ValidateResultInitSaveFile(_rS);};
    svr.set_logger([](const auto &req, auto &res) {
        std::cout << req.method << " " << req.path << " -> " << res.status << std::endl;
    });

    {
        auto _r = WriteConfigFile(sConfig);
        if(!_r.has_value()){
            std::string _e = "Error";
            Disk_Errors d = _r.error();
            std::string error = std::format("{}:{}",_e,std::to_string(std::to_underlying(d)));
            std::cout<<error<<std::endl;
        }
    }
    svr.Get(std::string(API_PATH::V1::GetPuuid), [sConfig](const auto &req, auto &res){
        //we need to extract 2 things in the req: tag and game name
        //(api key is in the source code anyways)
        //the params comes in the query tho
        if(req.has_param("gameName") && req.has_param("tagLine")){
            PLAYER player;
            auto response = CallRiotForPlayerPuuid(req.get_param_value("gameName"), req.get_param_value("tagLine"));
            if(response.has_value()){
                nlohmann::json Body ={
                    {"Name", response->Name},
                    {"TagLine", response->TagLine},
                    {"Puuid", response->Puuid}
                };
                player = response.value();

                auto response = SavePuuidPlayer(player, sConfig);
                if(response.has_value()){
                    
                };
                res.set_content(Body.dump(), "application/json");

            };
            
        };
        
    });
    //puerto 8080: los puertos < 1024 requieren root en Linux
    //127.0.0.1 = solo accesible desde esta PC
    std::cout << "Escuchando en http://127.0.0.1:8080" << std::endl;
    if(!svr.listen("127.0.0.1", 8080)){
        std::cerr << "Error: no se pudo abrir el puerto 8080 (¿ya está en uso?)" << std::endl;
        return 1;
    }
};