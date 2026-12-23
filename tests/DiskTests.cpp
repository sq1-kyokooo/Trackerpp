/*
    Tests de Config / Disk. No lo ejecutes directo: usa ./tests/run_tests.sh

    Cada test corre en su propio proceso y con su propio HOME temporal, así:
      - un test que se cae no detiene a los demás
      - NUNCA se toca el ~/LolTracker real

    Para agregar un test: escribe una función, y ponla en la tabla TESTS del final.
*/
#include "../Config.hpp"
#include "../Disk.hpp"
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

static MATCH_STATS PartidaDePrueba(const std::string& id, short kills){
    MATCH_STATS m{};
    m.Win = true;
    m.Kills = kills;
    m.CS = 200;
    m.GameStartTimestamp = 1734298200000; // milisegundos: no cabe en 32 bits
    m.GameEndTimeStamp   = 1734300000000;
    m.TeamPosition = "MIDDLE";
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
static void PuuidSeGuarda(){
    APPDATA app = Arrancar();
    auto r = SavePuuidPlayer({"Nombre", "puuid-1", "TAG"}, app);
    CHECK(r.has_value() && *r == Save_File_Success::PUUID_PLAYER_SAVED);
    json j = LeerJson(*app.UserData);
    CHECK(j.value("Puuid", "") == "puuid-1");
    CHECK(j.value("gameName", "") == "Nombre");
    CHECK(j.value("tagLine", "") == "TAG");
}
static void PuuidNoSeSobrescribe(){
    APPDATA app = Arrancar();
    CHECK(SavePuuidPlayer({"Nombre", "puuid-1", "TAG"}, app).has_value());
    auto r = SavePuuidPlayer({"Otro", "puuid-2", "XXX"}, app);
    CHECK(r.has_value() && *r == Save_File_Success::USER_EXISTS);
    CHECK(LeerJson(*app.UserData).value("Puuid", "") == "puuid-1");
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
    CHECK(WriteMatchIntoFile(app, m).has_value());
    APPDATA otra = ArrancarConPartidas(); // como cerrar y volver a abrir la app
    CHECK(LeerJson(otra.MatchesFile).contains("LA2_1"));
}
static void PartidaSeGuarda(){
    APPDATA app = ArrancarConPartidas();
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(WriteMatchIntoFile(app, m).has_value());
    json p = LeerJson(app.MatchesFile).value("LA2_1", json::object());
    CHECK(p.value("kills", -1) == 7);
    CHECK(p.value("win", false) == true);
    CHECK(p.value("teamPosition", "") == "MIDDLE");
    CHECK(p.value("gameStartTimeStamp", std::int64_t{0}) == 1734298200000);
    CHECK(p.value("gameEndTimeStamp", std::int64_t{0}) == 1734300000000);
    CHECK(m.MatchId.empty() && m.Kills == 0); // la estructura queda limpia tras guardar
}
static void PartidaRepetidaNoDuplica(){
    APPDATA app = ArrancarConPartidas();
    for(const char* id : {"LA2_1", "LA2_2", "LA2_1"}){
        auto m = PartidaDePrueba(id, 3);
        CHECK(WriteMatchIntoFile(app, m).has_value());
    }
    CHECK(LeerJson(app.MatchesFile).size() == 2);
}
static void PartidaArchivoDanado(){
    APPDATA app = ArrancarConPartidas();
    Escribir(app.MatchesFile, "{roto");
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m).has_value());
    CHECK(LeerTexto(app.MatchesFile) == "{roto"); // no borra lo que había
    CHECK(m.MatchId == "LA2_1");                  // la partida no se pierde
}
static void PartidaSinCarpeta(){
    APPDATA app = ArrancarConPartidas();
    app.MatchesDir = app.AppDir / "no-existe";
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m).has_value());
}
static void PartidaArchivoSoloLectura(){
    APPDATA app = ArrancarConPartidas();
    fs::permissions(app.MatchesFile, fs::perms::owner_read);
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m).has_value()); // no se pudo escribir: debe ser error
    CHECK(m.MatchId == "LA2_1");
}
static void PartidaSinInicializar(){
    APPDATA app = Arrancar(); // sin WriteInitMatchFile: MatchesFile está vacío
    auto m = PartidaDePrueba("LA2_1", 7);
    CHECK(!WriteMatchIntoFile(app, m).has_value());
}

static const std::map<std::string, std::function<void()>> TESTS = {
    {"config_rutas", SetupConfigRutas},
    {"config_sin_home", SetupConfigSinHome},
    {"config_init_json", ConfigInitEscrito},
    {"puuid_se_guarda", PuuidSeGuarda},
    {"puuid_no_se_sobrescribe", PuuidNoSeSobrescribe},
    {"matches_primera_vez", MatchesPrimeraVez},
    {"matches_segunda_vez", MatchesSegundaVezConserva},
    {"partida_se_guarda", PartidaSeGuarda},
    {"partida_repetida", PartidaRepetidaNoDuplica},
    {"partida_archivo_danado", PartidaArchivoDanado},
    {"partida_sin_carpeta", PartidaSinCarpeta},
    {"partida_solo_lectura", PartidaArchivoSoloLectura},
    {"partida_sin_inicializar", PartidaSinInicializar},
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
