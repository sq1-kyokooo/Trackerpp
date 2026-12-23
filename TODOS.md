## Next (do these first)
[#]TODO: SearchMatchData: fetch ONE match by ID (/lol/match/v5/matches/{matchId}) and check info.queueId == 420 — START HERE
[#]TODO: MATCH_STATS: add ChampionName (also in ParseMatchToJson as "championName"), the frontend needs it
[#]TODO: MATCH_STATS: add {} default values to every field (forgotten field = 0, not garbage), written as `struct MATCH_STATS{...};` because g++ warns with typedef
[#]TODO: ExtractDataFromMatch: find the player by puuid in info.participants and fill MATCH_STATS (watch gameDuration ms vs seconds)
[#]TODO: /getMatchStats?matchId=..&puuid=..: define the endpoint, answer one match with the keys of ParseMatchToJson, save it with WriteMatchIntoFile
[#]TODO: /getMatch?puuid=..&count=..: answer the list of ids, newest first (["LA2_123", ...]), now it only answers {"status":"success"}

## Errors
[#]TODO: GetMatchesIds: return std::expected, now a Riot error (expired key, no network) answers 200 "No ranked matches"
[#]TODO: WriteNonExistMatches: replace the exit(1) calls, a file error shuts down the whole server from /getMatch
[#]TODO: IdsThatAreNotInMatchSaved / WriteNonExistMatches: catch the exception of ifs >> j when Matches.json is corrupt
[#]TODO: GetMatchesIds: check the limit before ids[i++] (out of bounds if more than 50 ids arrive)
[#]TODO: /getPuuid: handle SavePuuidPlayer error (the if is empty: a failed save still answers 200)
[#]TODO: InitSaveFile / WriteInitMatchFile: catch the exception of create_directories (permissions), like WriteConfigDirectory does
[#]TODO: player and arr are shared between httplib threads: protect them with a std::mutex
[#]TODO: Two instances can share port 8080 (httplib sets SO_REUSEPORT by default): use svr.set_socket_options before listen

## Disk / User data
[#]TODO: Load from disk user data: after a restart player is empty and /getMatch answers 404 until /getPuuid is called again
[#]TODO: Load from disk Match data: if the match is already saved, do not ask Riot again
[#]TODO: Logs: implement InitRegisterFile / Register (Register.hpp)

## Config
[#]TODO: LoadConfig: read ConfigInit.json from AppDir and fill APPDATA (only if wiring main shows it's needed)
[#]TODO: WriteInitConfigFile: first run -> ask user for data dir -> write config file
[#]TODO: Linux: XDG_CONFIG_HOME, else HOME/.config  |  macOS: HOME/Library/Application Support
[#]TODO: Delete test folder ~/LolTracker once the path above is fixed

## Cleanup
[#]TODO: /getPuuid: inner `auto response` shadows the outer one (-Wshadow) -> rename it (e.g. saved)
[#]TODO: ToString(Disk_Errors) with a switch, so error messages show the name instead of a number
[#]TODO: ValidateIfUserExist: "user does not exist" is an answer, not an error
[#]TODO: Utils.hpp: CAST_TO_CONFIG, ValidateResultConfigDir and ValidateResultInitSaveFile miss a return on some path -> crash if another value arrives
[#]TODO: Utils.hpp: merge the two validators into one void function (_r and _l are never used)
[#]TODO: Utils.hpp: print a message before every exit(1)
[#]TODO: Utils.hpp: delete MOVE_TO_STACK (does nothing)
[#]TODO: InitConfigBackend: return expected only, drop the optional around it
[#]TODO: Update stale comments (Config.hpp:12, Disk.cpp:60, Backend.cpp:31)
