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
#include<format>
#include <utility>
#include<array>
#include "MatchesJson.hpp"
#include<fstream>
#include<cctype>
#include<mutex>
httplib::Server svr;

int main(){
    //we use defined APIs for unified next to the endpoint
    //Httpclient to consult to Riot's API
    std::optional<std::expected<APPDATA, APPDATA_ERRORS>> Config = InitConfigBackend();

    std::mutex matchMutex;
    APPDATA sConfig = config::utils::CAST_TO_CONFIG(Config);
    sConfig.ApiKey = LoadApi(sConfig).value_or("");

    httplib::Client RClient = [&sConfig]{
        httplib::Client c(std::string(RIOT::REGION::API_AMERICAS));
        c.set_default_headers(httplib::Headers{{"X-Riot-Token", sConfig.ApiKey}});
        c.set_keep_alive(true);
        return c;
    }();
    std::expected<Disk_Success, Disk_Errors> _Disk = WriteConfigDirectory(sConfig);
    {int _r = config::utils::ValidateResultConfigDir(_Disk);};
    
    std::expected<Disk_Success, Disk_Errors> _rS = InitSaveFile(sConfig);
    {int _l = save::utils::ValidateResultInitSaveFile(_rS);};
    svr.set_logger([](const auto &req, auto &res) {
        std::cout << req.method << " " << req.path << " -> " << res.status << std::endl;
    });

    {
        auto _r = WriteInitMatchFile(sConfig);
        if(!_r){
            std::string _e = "Error";
            Disk_Errors d = _r.error();
            std::string error = std::format("{}:{}",_e,std::to_string(std::to_underlying(d)));
            std::cout<<error<<std::endl;
        }
    };

    {
        auto _r = WriteConfigFile(sConfig);
        if(!_r.has_value()){
            std::string _e = "Error";
            Disk_Errors d = _r.error();
            std::string error = std::format("{}:{}",_e,std::to_string(std::to_underlying(d)));
            std::cout<<error<<std::endl;
        };
    };
    //the built frontend (dist/.../browser) lives in ./web, next to the executable
    //without that folder the backend still works, the front can be used with npm start
    if(!svr.set_mount_point("/", "./web")){
        std::cerr<<"No existe la carpeta web"<<std::endl;
    };

    //---POST----
    svr.Post(Route(API_PATH::V1::UpdateKey),[&sConfig, &RClient, &matchMutex](const auto& req, auto& res){
        if(!req.has_param("api_key")){
            nlohmann::json j = {{"error", "NO api key is setted in the url"}};
            res.status = httplib::StatusCode::BadRequest_400;
            res.set_content(j.dump(), "application/json");
            return;
        };
        std::lock_guard<std::mutex>lock(matchMutex);
        sConfig.ApiKey = std::string(req.get_param_value("api_key"));
        std::erase_if(sConfig.ApiKey, [](unsigned char c){ return std::isspace(c); });
        RClient.set_default_headers(httplib::Headers{{"X-Riot-Token", sConfig.ApiKey}});
        auto result = WriteApi(sConfig);
        if(!result.has_value()){
            nlohmann::json err = {{"error", "Cannot write api"}};
            res.status = httplib::StatusCode::InternalServerError_500;
            res.set_content(err.dump(), "application/json");
            return;
        }
        nlohmann::json j = {{"success", 200}};
        res.status = httplib::StatusCode::OK_200;
        res.set_content(j.dump(), "application/json");

    });
    svr.Get(Route(API_PATH::V1::GetPuuid), [&RClient,sConfig](const auto &req, auto &res){
        PLAYER player;
        //we need to extract 2 things in the req: tag and game name
        //(api key is in the source code anyways)
        //the params comes in the query tho
        if(req.has_param("gameName") && req.has_param("tagLine")){
            auto response = api_calls::CallRiotForPlayerPuuid(req.get_param_value("gameName"), req.get_param_value("tagLine"), RClient);
            if(response.has_value()){
                nlohmann::json Body ={
                    {"Name", response->Name},
                    {"TagLine", response->TagLine},
                    {"Puuid", response->Puuid}
                };
                player = response.value();

                auto response = SavePuuidPlayer(player, sConfig);
                if(response.has_value()){
                    //do nothing
                    {};
                };
                res.set_content(Body.dump(), "application/json");
                return;
            }else{
                res.status = response.error();
                
                nlohmann::json err = {
                    {"error", res.status == 404 ? "Player not found" : "API unavailable"},
                    {"playerRequested", {
                        {"name", req.get_param_value("gameName")},
                        {"tagLine", req.get_param_value("tagLine")}
                    }}
                };

                res.set_content(err.dump(), "application/json");
                return;
            };
            
        }else{
                res.status = httplib::StatusCode::BadRequest_400;
                nlohmann::json err = {{"error", "Missing gameName or tagLine"}};
                res.set_content(err.dump(), "application/json");
            };
        
    });


    svr.Get(Route(API_PATH::V1::GetMatchesById),[&matchMutex,sConfig, &RClient](const auto &req, auto &res){
        std::lock_guard<std::mutex> lock(matchMutex);
        nlohmann::json err ={{"error","NO matches find for player requested"}};
        if(!req.has_param("puuid")){
            nlohmann::json j = {{"error","NO puuid provided in the url"}};
            res.status = httplib::StatusCode::BadRequest_400;
            res.set_content(j.dump(), "application/json");
            return;
        };
        const std::string puuid = req.get_param_value("puuid");
        auto response = api_calls::GetMatchesIds(puuid, RClient);
        if(!response.has_value()){
            res.status = response.error();
            nlohmann::json inner_err = {{"error", "Uknown error"}};
            res.set_content(inner_err.dump(), "application/json");
            return;
        };
        if((*response)[0].empty()){
            res.status = httplib::StatusCode::OK_200;
            res.set_content(err.dump(), "application/json");
            return;
        }else{
            auto newIds = algorithms::json::IdsThatAreNotInMatchSaved(*response, sConfig, puuid);
            for(const auto& id : newIds){
                const auto innerRes = api_calls::AskForMatch(id, RClient);
                if(!innerRes){
                    res.status = httplib::StatusCode::InternalServerError_500;
                    res.set_content(err.dump(), "application/json");
                    return;
                };
                auto match = SearchPlayerData(innerRes, puuid);
                if(!match){
                    res.status = httplib::StatusCode::InternalServerError_500;
                    res.set_content(err.dump(), "application/json");
                    return;
                };
                auto _r = WriteMatchIntoFile(sConfig, match.value(), puuid);
                if(!_r.has_value()){
                    res.status = httplib::StatusCode::InternalServerError_500;
                    nlohmann::json inner_err = {{"error" , "failed while saving the match"}};
                    res.set_content(inner_err.dump(), "application/json");
                    return;
                };
            };
            std::ifstream ifs(sConfig.MatchesFile);
            if(!ifs.is_open()){
                res.status = httplib::StatusCode::InternalServerError_500;
                res.set_content(err.dump(), "application/json");
                return;
            };
            nlohmann::json j;
            ifs >> j;
            ifs.close();
            res.status = httplib::StatusCode::OK_200;
            res.set_content(j.dump(), "application/json");
        };
    });
    svr.Get(Route(API_PATH::V1::GetLocalMatches),[sConfig](const auto& req, auto& res){
        auto file = ReturnLocalMatches(sConfig);
        if(!file.has_value()){
            nlohmann::json j = {{"error", "No file operable"}};
            res.status = httplib::StatusCode::InternalServerError_500;
            res.set_content(j.dump(4), "application/json");
            return;
        };  
        res.status = httplib::StatusCode::OK_200;
        res.set_content(file->dump(), "application/json");
    });

    svr.Get(Route(API_PATH::V1::GetLocalUsers),[sConfig](const auto& req, auto& res){
        auto file = ReturnLocalUsers(sConfig);
        if(!file.has_value()){
            nlohmann::json j  = {{"error", "No file operable"}};
            res.status = httplib::StatusCode::InternalServerError_500;
            res.set_content(j.dump(), "application/json");
            return;
        };
        res.status = httplib::StatusCode::OK_200;
        res.set_content(file->dump(), "application/json");
    });
    //the pages of the front (/trends, /matches...) are not files: index.html opens them
    //THIS ROUTE GOES LAST: ".*" accepts any path, so it would hide the ones below it
    svr.Get(".*", [](const auto& req, auto& res){
        if(req.path.starts_with("/api")){
            res.status = httplib::StatusCode::NotFound_404;
            return;
        };
        res.set_file_content("./web/index.html", "text/html");
    });
    //puerto 8080: los puertos < 1024 requieren root en Linux
    //127.0.0.1 = solo accesible desde esta PC
    std::cout << "Escuchando en http://127.0.0.1:8080" << std::endl;
    if(!svr.listen("127.0.0.1", 8080)){
        std::cerr << "Error: no se pudo abrir el puerto 8080 (¿ya está en uso?)" << std::endl;
        return 1;
    }
};