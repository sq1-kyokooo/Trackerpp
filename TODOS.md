## Done
[x] Save into disk init file (InitSaveFile)
[x] Detect OS and compute AppDir from env vars (SetupConfig)
[x] Create app directory if missing (WriteConfigDirectory)
[x] Save player Puuid into UserData.json (SavePuuidPlayer) — tested: creates file, skips if exists, does not overwrite a corrupt file
[x] InitSaveFile: creates only the parent dir (not a folder named UserData.json), does NOT wipe an existing file, sets config.UserData — tested
[x] WriteConfigFile: writes ConfigInit.json (value_or for the path, real JSON null for empty fields) — tested
[x] Disk.hpp and Disk.cpp signatures match (InitSaveFile(CONFIG&), WriteConfigFile(CONFIG&)) — links OK
[x] Wire Config/Disk into main(): SetupConfig -> WriteConfigDirectory -> InitSaveFile at startup — tested: first run, second run keeps data, no HOME, no permissions
[x] WriteConfigFile called from main(): ConfigInit.json written to ~/LolTracker with real paths (2026-12-14)
[x] /getPuuid calls SavePuuidPlayer: real Puuid + gameName + tagLine saved in ~/LolTracker/UserData.json — end to end works (2026-12-14)
[x] Removed fake Puuid from UserData.json
[x] MATCH_STATS redesigned (2026-12-14): MatchId is std::string ("LA2_..."), timestamps std::int64_t (long is 32-bit on Windows), QueueId + TeamPosition added — checked on Linux and Windows
[x] Build.sh -w32: standalone Windows backend.exe (needs: sudo dnf install mingw64-gcc-c++ mingw64-openssl-static mingw64-zlib-static mingw64-winpthreads-static)
[x] API key moved to ApiKey.hpp (gitignored, template ApiKey.example.hpp); repo ready for GitHub: .gitignore, .gitattributes, README (2026-12-15)

## Next (do these first)
[#]TODO: WriteMatchIntoFile (Disk.cpp): save one MATCH_STATS, keyed by MatchId, without duplicates — START HERE (2026-12-15)
[#]TODO: MATCH_STATS: add {} default values to every field (forgotten field = 0, not garbage)
[#]TODO: Match pipeline step 1: with the saved Puuid, fetch the list of match IDs (Match-V5 by-puuid/ids)
[#]TODO: Match pipeline step 2: fetch ONE match by ID and extract the player's stats (watch gameDuration ms vs seconds)
[#]TODO: /getPuuid: handle SavePuuidPlayer error (the if is empty) and add error branches (missing params / Riot error -> 400/404/502, now 200 with empty body)
[#]TODO: /getPuuid: inner `auto response` shadows the outer one (-Wshadow) -> rename it (e.g. saved)
[#]TODO: ToString(Disk_Errors) with a switch, so error messages show the name instead of a number

## Config
[#]TODO: LoadConfig: read ConfigInit.json from AppDir and fill CONFIG (only if wiring main shows it's needed)
[#]TODO: WriteInitConfigFile: first run -> ask user for data dir -> write config file
[#]TODO: Linux: XDG_CONFIG_HOME, else HOME/.config  |  macOS: HOME/Library/Application Support
[#]TODO: Delete test folder ~/LolTracker once the path above is fixed

## Disk / User data
[#]TODO: Load from disk user data
[#]TODO: Load from disk Match data
[#]TODO: Define a way to save into disk the already seen matches
[#]TODO: Logs: implement InitRegisterFile / Register (Register.hpp)
[#]TODO: create_directories can throw (permissions): catch it in InitSaveFile like WriteConfigDirectory does

## Matches / Stats
[#]TODO: Declare and Define endpoint to get match stats from a given match id
[#]TODO: Prepare statistic for user from match data
[#]TODO: Define endpoints to connect to the frontend for user

## Fixes / cleanup
[#]TODO: RiotClient: check res is not null before res->status (crash on network failure)
[#]TODO: ValidateIfUserExist: "user does not exist" is an answer, not an error
[#]TODO: Update stale comments (Config.hpp:9, Disk.cpp:59)
[#]TODO: Utils.hpp: 3 functions miss a return on some path (lines 23, 38, 57) -> crash if another value arrives
[#]TODO: Utils.hpp: merge the two validators into one void function (_r and _l are never used)
[#]TODO: Utils.hpp: print a message before every exit(1)
[#]TODO: InitConfigBackend: return expected only, drop the optional around it
[#]TODO: Utils.hpp: delete MOVE_TO_STACK (does nothing)
[#]TODO: Two instances can share port 8080 (httplib sets SO_REUSEPORT by default): use svr.set_socket_options before listen

## Avoidable / Later
[#]TODO: tests.cpp + `./Build.sh test`: lock the tested behavior of Config/Disk (run after every change)
