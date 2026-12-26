## Before sharing it (NEXT STEP)
[#]TODO: Build backend.exe again (./Build.sh -w32) and test it on a real Windows, it has never been done. Do not share any .exe/.out older than 2026-12-25: the API key is inside
[#]TODO: Release on GitHub: backend.exe + web.zip (the built frontend)
[#]TODO: Installer (Windows only): download the release, unzip it, create the shortcut and run it. Install in %LOCALAPPDATA%\Programs\LolTracker, NOT in %APPDATA%\LolTracker (the user's matches are there)
[#]TODO: Region: americas is hardcoded, players from Europe/Asia would get no matches
[#]TODO: WriteMatchIntoFile: write to a temporary file and rename it. Closing the app in the middle of a write can leave Matches.json cut, and /localMatches can read it half written
[#]TODO: Check the Host header (only localhost / 127.0.0.1), so a web page open in the browser cannot use the backend

## Errors
[#]TODO: AskForMatch: return std::expected with the Riot error, now the rate limit (429) in the middle of a download is a 500
[#]TODO: IdsThatAreNotInMatchSaved and /getMatch: catch the exception of ifs >> j when Matches.json is corrupt
[#]TODO: GetMatchesIds: check the limit before ids[i++] (out of bounds if more than 50 ids arrive)
[#]TODO: /getPuuid: handle SavePuuidPlayer error (the if is empty: a failed save still answers 200)
[#]TODO: InitSaveFile / WriteInitMatchFile: catch the exception of create_directories (permissions), like WriteConfigDirectory does
[#]TODO: ReturnLocalUsers: check has_value() before *app.UserData
[#]TODO: /getPuuid uses RClient without the mutex, /updateKey could change the headers at the same time
[#]TODO: Two instances can share port 8080 (httplib sets SO_REUSEPORT by default): use svr.set_socket_options before listen

## Optimization (at the end)
[#]TODO: /getMatch: save all the new matches with one write instead of reading and writing Matches.json for each one
[#]TODO: Download several matches at the same time (one httplib::Client per thread, limits: 20 requests/s and 100 every 2 min)
[#]TODO: Build.sh: precompiled header with httplib.h and json.hpp

## Tests
[#]TODO: run_tests.sh --api: send the key with POST /updateKey, now it starts without one and fails

## Config
[#]TODO: Logs
[#]TODO: Linux: XDG_CONFIG_HOME, else HOME/.config  |  macOS: HOME/Library/Application Support
[#]TODO: MOVE ~/LolTracker to the new path once the path above is fixed (do not delete it: it has real matches)

## Cleanup
[#]TODO: MATCH_STATS: add {} default values to every field (forgotten field = 0, not garbage), written as `struct MATCH_STATS{...};` because g++ warns with typedef
[#]TODO: Delete what is not used: MatchPuuids in AskForMatch, LoadPlayers and MOVE_TO_STACK in Utils.hpp
[#]TODO: /getPuuid: inner `auto response` shadows the outer one (-Wshadow) -> rename it (e.g. saved)
[#]TODO: ToString(Disk_Errors) with a switch, so error messages show the name instead of a number
[#]TODO: Utils.hpp: CAST_TO_CONFIG, ValidateResultConfigDir and ValidateResultInitSaveFile miss a return on some path -> crash if another value arrives
[#]TODO: Utils.hpp: merge the two validators into one void function (_r and _l are never used)
[#]TODO: Utils.hpp: print a message before every exit(1)
[#]TODO: InitConfigBackend: return expected only, drop the optional around it
