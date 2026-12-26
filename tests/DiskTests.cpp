/*
    Tests de Config / Disk. No lo ejecutes directo: usa ./tests/run_tests.sh

    Cada test corre en su propio proceso y con su propio HOME temporal, así:
      - un test que se cae no detiene a los demás
      - NUNCA se toca el ~/LolTracker real

    Para agregar un test: escribe una función, y ponla en la tabla TESTS del final.
*/
#include "../Backend.hpp"
#include "../Config.hpp"
#include "../Disk.hpp"
#include "../MatchesJson.hpp"
#include "../Utils.hpp"
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <string>

namespace fs = std::filesystem;
using nlohmann::json;

static int Fallos = 0;
// Si la condición es falsa, muestra cuál fue y en qué línea, y sigue con el resto del test
#define CHECK(cond) \
    do{ if(!(cond)){ std::cout << "    linea " << __LINE__ << ": se esperaba " #cond << "\n"; ++Fallos; } }while(0)

static json LeerJson(const fs::path& ruta){
    std::ifstream in(ruta);
    return json::parse(in, nullptr, false); // archivo inválido = json "discarded", sin excepción
}
static std::string LeerTexto(const fs::path& ruta){
    std::ifstream in(ruta);
    return {std::istreambuf_iterator<char>(in), {}};
}
static void Escribir(const fs::path& ruta, const std::string& texto){ std::ofstream(ruta) << texto; }

static const PLAYER YO   = {"Nombre", "puuid-1", "TAG"};
static const PLAYER OTRO = {"Otro", "puuid-2", "XXX"};

static MATCH_STATS PartidaDePrueba(const std::string& id, short kills){
    MATCH_STATS m{};
    m.Win = true;
    m.Kills = kills;
    m.CS = 200;
    m.GameStartTimestamp = 1734298200000; // milisegundos: no cabe en 32 bits
    m.GameEndTimeStamp   = 1734300000000;
    m.TeamPosition = "MIDDLE";
    m.ChampionName = "Ahri";
    m.MatchId = id;
    return m;
}
// Mismo orden que el arranque real de main()
static APPDATA Arrancar(){
    APPDATA app = SetupConfig().value();
    CHECK(WriteConfigDirectory(app).has_value());
    CHECK(InitSaveFile(app).has_value());
    return app;
}
static APPDATA ArrancarConPartidas(){
    APPDATA app = Arrancar();
    CHECK(WriteInitMatchFile(app).has_value());
    return app;
}

// ---------- Config ----------
static void SetupConfigRutas(){
    auto r = SetupConfig();
    CHECK(r.has_value());
    CHECK(r->AppDir == fs::path(std::getenv("HOME")) / "LolTracker");
    CHECK(!r->MatchesDir.empty());
    CHECK(r->MatchesFile.empty());
    CHECK(!fs::exists(r->AppDir)); // SetupConfig solo calcula rutas, no escribe
}
static void SetupConfigSinHome(){
    unsetenv("HOME");
    auto r = SetupConfig();
    CHECK(!r.has_value());
    CHECK(!r.has_value() && r.error() == APPDATA_ERRORS::DIRECTORY_NOT_FOUND);
}
static void ConfigInitEscrito(){
    APPDATA app = ArrancarConPartidas();
    CHECK(WriteConfigFile(app).has_value());
    json j = LeerJson(app.AppDir / "ConfigInit.json");
    CHECK(j.is_object());
    CHECK(j.value("userDataFile", "") == app.UserData->string());
    CHECK(j.value("appMatchesRegister", "") == app.MatchesFile.string());
}

// ---------- UserData.json ----------
static void CuentaSeGuarda(){
    APPDATA app = Arrancar();
    CHECK(SavePuuidPlayer(YO, app).has_value());
    json j = LeerJson(*app.UserData); // formato: players -> puuid -> gameName, tagLine
    CHECK(j["players"][YO.Puuid].value("gameName", "") == "Nombre");
    CHECK(j["players"][YO.Puuid].value("tagLine", "") == "TAG");
    CHECK(j.value("lastPuuid", "") == YO.Puuid);
}
static void CuentasVarias(){
    APPDATA app = Arrancar();
    CHECK(SavePuuidPlayer(YO, app).has_value());
    CHECK(SavePuuidPlayer(OTRO, app).has_value());
    APPDATA otra = Arrancar(); // como cerrar y volver a abrir la app
    auto j = ReturnLocalUsers(otra);
    CHECK(j.has_value());
    if(!j) return;
    CHECK((*j)["players"].size() == 2);
    CHECK((*j)["players"][YO.Puuid].value("gameName", "") == "Nombre");
    CHECK((*j)["players"][OTRO.Puuid].value("gameName", "") == "Otro");
    CHECK(j->value("lastPuuid", "") == OTRO.Puuid); // la última buscada
}
static void CuentaRepetidaSeActualiza(){
    APPDATA app = Arrancar();
    CHECK(SavePuuidPlayer(YO, app).has_value());
    CHECK(SavePuuidPlayer(OTRO, app).has_value());
    CHECK(SavePuuidPlayer({"NombreNuevo", YO.Puuid, "TAG"}, app).has_value()); // se cambió el nombre en Riot
    json j = LeerJson(*app.UserData);
    CHECK(j["players"].size() == 2);
    CHECK(j["players"][YO.Puuid].value("gameName", "") == "NombreNuevo");
    CHECK(j.value("lastPuuid", "") == YO.Puuid);
}
static void CuentasArchivoDanado(){
    APPDATA app = Arrancar();
    Escribir(*app.UserData, "{roto");
    CHECK(!SavePuuidPlayer(YO, app).has_value());
    CHECK(LeerTexto(*app.UserData) == "{roto"); // no borra lo que había
    CHECK(!ReturnLocalUsers(app).has_value());
    fs::remove(*app.UserData);
    CHECK(!SavePuuidPlayer(YO, app).has_value());
    CHECK(!ReturnLocalUsers(app).has_value());
}

// ---------- Matches.json ----------
static void MatchesPrimeraVez(){
    APPDATA app = Arrancar();
    fs::path user = *app.UserData;
    auto r = WriteInitMatchFile(app);
    CHECK(r.has_value());
    CHECK(app.MatchesFile.filename() == "Matches.json");
    CHECK(fs::is_regular_file(app.MatchesFile)); // archivo, no carpeta
    CHECK(app.UserData == user);                 // no pisa la ruta de UserData
}
static void MatchesSegundaVezConserva(){
    APPDATA app = ArrancarConPartidas();
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    APPDATA otra = ArrancarConPartidas(); // como cerrar y volver a abrir la app
    CHECK(LeerJson(otra.MatchesFile)[YO.Puuid].contains("LA2_1"));
}
static void PartidaSeGuarda(){
    APPDATA app = ArrancarConPartidas();
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    json p = LeerJson(app.MatchesFile)[YO.Puuid]["LA2_1"]; // formato: puuid -> MatchId -> datos
    CHECK(p.value("kills", -1) == 7);
    CHECK(p.value("win", false) == true);
    CHECK(p.value("teamPosition", "") == "MIDDLE");
    CHECK(p.value("championName", "") == "Ahri");
    CHECK(p.value("gameStartTimeStamp", std::int64_t{0}) == 1734298200000);
    CHECK(p.value("gameEndTimeStamp", std::int64_t{0}) == 1734300000000);
    CHECK(m.MatchId.empty() && m.Kills == 0); // la estructura queda limpia tras guardar
}
static void PartidaRepetidaNoDuplica(){
    APPDATA app = ArrancarConPartidas();
    for(const char* id : {"LA2_1", "LA2_2", "LA2_1"}){
        auto m = PartidaDePrueba(id, 3);
        CHECK(WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    }
    CHECK(LeerJson(app.MatchesFile)[YO.Puuid].size() == 2);
}
static void PartidaDosCuentas(){
    APPDATA app = ArrancarConPartidas(); // dos cuentas jugaron la MISMA partida
    auto a = PartidaDePrueba("LA2_1", 7);
    auto b = PartidaDePrueba("LA2_1", 2);
    CHECK(WriteMatchIntoFile(app, a, YO.Puuid).has_value());
    CHECK(WriteMatchIntoFile(app, b, OTRO.Puuid).has_value());
    json j = LeerJson(app.MatchesFile);
    CHECK(j.size() == 2);
    CHECK(j[YO.Puuid]["LA2_1"].value("kills", -1) == 7);
    CHECK(j[OTRO.Puuid]["LA2_1"].value("kills", -1) == 2);
}
static void IdsNuevos(){
    APPDATA app = ArrancarConPartidas();
    using Ids = std::vector<std::string>;
    std::array<std::string, RIOT_MAX_IDS> llegan{};
    llegan[0] = "LA2_3"; llegan[1] = "LA2_2"; llegan[2] = "LA2_1";
    auto nuevos = [&](const PLAYER& p){ return algorithms::json::IdsThatAreNotInMatchSaved(llegan, app, p.Puuid); };
    CHECK((nuevos(YO) == Ids{"LA2_3", "LA2_2", "LA2_1"})); // archivo vacío: todas son nuevas
    auto m = PartidaDePrueba("LA2_2", 7);
    CHECK(WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    CHECK((nuevos(YO) == Ids{"LA2_3", "LA2_1"}));
    CHECK(nuevos(OTRO).size() == 3);                       // lo guardado por una cuenta no afecta a la otra
    llegan = {};
    CHECK(nuevos(YO).empty());
}

// ---------- SearchPlayerData ----------
static json PartidaDeRiot(){
    auto jugador = [](const char* puuid, int kills){
        return json{{"puuid", puuid}, {"win", true}, {"kills", kills}, {"deaths", 3}, {"assists", 8},
            {"itemsPurchased", 20}, {"visionScore", 32}, {"wardsPlaced", 14}, {"wardsKilled", 5},
            {"totalDamageDealtToChampions", 30000}, {"goldEarned", 14250}, {"totalMinionsKilled", 200},
            {"neutralMinionsKilled", 15}, {"teamPosition", "MIDDLE"}, {"championName", "Ahri"}};
    };
    return {{"metadata", {{"matchId", "LA2_1"}}},
            {"info", {{"queueId", 420}, {"gameStartTimestamp", 1766507365000}, {"gameEndTimestamp", 1766509165000},
                      {"gameDuration", 1800}, {"participants", json::array({jugador("puuid-2", 1), jugador("puuid-1", 12)})}}}};
}
static void ExtraerPartida(){
    auto m = SearchPlayerData(PartidaDeRiot(), YO.Puuid);
    CHECK(m.has_value());
    if(!m) return;
    CHECK(m->MatchId == "LA2_1" && m->QueueId == 420);
    CHECK(m->Kills == 12);  // los datos son del jugador pedido, no del primero de la lista
    CHECK(m->CS == 215);    // minions + jungla
    CHECK(m->SecondsTimeMatch == 1800);
    CHECK(m->DamagePerMinute == 1000.0f);
    CHECK(m->ChampionName == "Ahri");
}
static void ExtraerPartidaAntigua(){
    json j = PartidaDeRiot(); // sin gameEndTimestamp, la duración viene en milisegundos
    j["info"].erase("gameEndTimestamp");
    j["info"]["gameDuration"] = 1800000;
    auto m = SearchPlayerData(j, YO.Puuid);
    CHECK(m.has_value() && m->SecondsTimeMatch == 1800);
}
static void ExtraerPartidaInvalida(){
    CHECK(!SearchPlayerData(PartidaDeRiot(), "no-jugo").has_value());
    CHECK(!SearchPlayerData(json::object(), YO.Puuid).has_value());
    json j = PartidaDeRiot();
    j["info"]["participants"][1].erase("kills");
    CHECK(!SearchPlayerData(j, YO.Puuid).has_value());
}
static void PartidaArchivoDanado(){
    APPDATA app = ArrancarConPartidas();
    Escribir(app.MatchesFile, "{roto");
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    CHECK(LeerTexto(app.MatchesFile) == "{roto"); // no borra lo que había
    CHECK(m.MatchId == "LA2_1");                  // la partida no se pierde
}
static void PartidasLocales(){
    APPDATA app = ArrancarConPartidas();
    auto j = ReturnLocalMatches(app);
    CHECK(j.has_value() && j->empty()); // usuario nuevo: {} y no un error
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(WriteMatchIntoFile(app, m, YO.Puuid).has_value());
    j = ReturnLocalMatches(app);
    CHECK(j.has_value() && *j == LeerJson(app.MatchesFile));
    for(const char* roto : {"{\"puuid-1\": {\"LA2_1\": {\"win\": tr", ""}){ // cortado a la mitad, y vacío
        Escribir(app.MatchesFile, roto);
        CHECK(!ReturnLocalMatches(app).has_value());
    }
    fs::remove(app.MatchesFile);
    CHECK(!ReturnLocalMatches(app).has_value());
}
static void PartidaSinCarpeta(){
    APPDATA app = ArrancarConPartidas();
    app.MatchesDir = app.AppDir / "no-existe";
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m, YO.Puuid).has_value());
}
static void PartidaArchivoSoloLectura(){
    APPDATA app = ArrancarConPartidas();
    fs::permissions(app.MatchesFile, fs::perms::owner_read);
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m, YO.Puuid).has_value()); // no se pudo escribir: debe ser error
    CHECK(m.MatchId == "LA2_1");
}
static void PartidaSinInicializar(){
    APPDATA app = Arrancar(); // sin WriteInitMatchFile: MatchesFile está vacío
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m, YO.Puuid).has_value());
}

static const std::map<std::string, std::function<void()>> TESTS = {
    {"config_rutas", SetupConfigRutas},
    {"config_sin_home", SetupConfigSinHome},
    {"config_init_json", ConfigInitEscrito},
    {"cuenta_se_guarda", CuentaSeGuarda},
    {"cuentas_varias", CuentasVarias},
    {"cuenta_repetida", CuentaRepetidaSeActualiza},
    {"cuentas_archivo_danado", CuentasArchivoDanado},
    {"partidas_locales", PartidasLocales},
    {"matches_primera_vez", MatchesPrimeraVez},
    {"matches_segunda_vez", MatchesSegundaVezConserva},
    {"partida_se_guarda", PartidaSeGuarda},
    {"partida_repetida", PartidaRepetidaNoDuplica},
    {"partida_archivo_danado", PartidaArchivoDanado},
    {"partida_sin_carpeta", PartidaSinCarpeta},
    {"partida_solo_lectura", PartidaArchivoSoloLectura},
    {"partida_sin_inicializar", PartidaSinInicializar},
    {"partida_dos_cuentas", PartidaDosCuentas},
    {"ids_nuevos", IdsNuevos},
    {"extraer_partida", ExtraerPartida},
    {"extraer_partida_antigua", ExtraerPartidaAntigua},
    {"extraer_partida_invalida", ExtraerPartidaInvalida},
};

int main(int argc, char** argv){
    if(argc < 2){ // sin argumentos: lista los tests (la usa run_tests.sh)
        for(const auto& [nombre, _] : TESTS) std::cout << nombre << "\n";
        return 0;
    }
    // Seguro: solo corre si run_tests.sh preparó un HOME temporal
    const char* home = std::getenv("HOME");
    const char* prueba = std::getenv("LOLTRACKER_TEST_HOME");
    if(!home || !prueba || std::string(home) != prueba){
        std::cerr << "Usa ./tests/run_tests.sh (este programa no debe correr con tu HOME real)\n";
        return 2;
    }
    auto it = TESTS.find(argv[1]);
    if(it == TESTS.end()){ std::cerr << "no existe el test " << argv[1] << "\n"; return 2; }
    it->second();
    return Fallos == 0 ? 0 : 1;
}
