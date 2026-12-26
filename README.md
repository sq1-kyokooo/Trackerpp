# LoL Performance Tracker (backend)

A local C++23 backend that reads a player's League of Legends matches from the Riot API
(Account-V1 / Match-V5) and turns them into **trends**: how your per-minute stats in your
last few games compare with your own baseline (e.g. "CS/min −14% in the last 5 games"),
instead of static averages.

> Work in progress. See [TODOS.md](TODOS.md) for what is done and what comes next.

## Status

Working, from the Riot API to the browser:

- Everything is stored locally in the app folder (`~/LolTracker` on Linux/macOS, `%APPDATA%\LolTracker`
  on Windows): `ConfigInit.json` (paths and API key), `UserData.json` (accounts) and `Matches.json`.
- Several accounts, ranked Solo/Duo matches only. Only the matches that are not saved yet are downloaded.
- Next: Windows release and installer.

## API

The server only listens on `127.0.0.1:8080`. Every route also works with `/api` in front.

| Route | What it does | Asks Riot |
| --- | --- | --- |
| `GET /getPuuid?gameName=<name>&tagLine=<tag>` | Finds an account and saves it | Yes |
| `GET /getMatch?puuid=<puuid>` | Downloads the new matches (last 50) and returns the saved ones | Yes |
| `GET /localPuuid` | Saved accounts and the last one searched | No |
| `GET /localMatches` | Saved matches of every account | No |
| `POST /updateKey` (`api_key` in the body) | Changes the Riot API key and saves it | No |

## Requirements

- GCC with C++23 support (developed with GCC 16)
- OpenSSL (dev headers)
- [nlohmann/json](https://github.com/nlohmann/json) installed system-wide
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) — already included as `httplib.h` (MIT)
- Optional: `ccache`, `mold`, `libasan`/`libubsan` (sanitizers in debug builds)

Fedora:

```bash
sudo dnf install gcc-c++ openssl-devel json-devel ccache mold libasan libubsan
```

## Setup

No API key is needed to build. Each user gets their own from https://developer.riotgames.com and
sends it to the running backend, in the `api_key` parameter:

```bash
curl --data-urlencode "api_key=RGAPI-..." http://127.0.0.1:8080/updateKey
```

The key is saved in `ConfigInit.json`, so it is only sent once. Development keys expire every
24 hours: send the new one the same way, without rebuilding.

## Build and run

```bash
./Build.sh           # debug: -g, strict warnings, sanitizers   -> backend.out
./Build.sh release   # -O2                                      -> backend-release.out
./Build.sh run       # debug build, then start the server on http://127.0.0.1:8080
./Build.sh -w32      # standalone Windows 10/11 .exe (MinGW cross-compile) -> backend.exe
```

The backend also serves the frontend (a separate project) if its build is in a folder called `web`,
in the directory you run it from. Then the app is at http://127.0.0.1:8080. Without that folder only the
API works.

The Windows build needs:

```bash
sudo dnf install mingw64-gcc-c++ mingw64-openssl-static mingw64-zlib-static mingw64-winpthreads-static
```

VS Code: `Ctrl+Shift+B` builds, and the "Debug backend" launch config runs it under gdb.

## Project layout

| File | Role |
| --- | --- |
| `Backend.cpp/.hpp` | `main()`, HTTP server and routes |
| `RiotClient.cpp/.hpp` | Calls to the Riot API; data structs (`PLAYER`, `MATCH_STATS`) |
| `Config.cpp/.hpp` | OS detection and app folder paths |
| `Disk.cpp/.hpp` | Reading and writing the local JSON files |
| `MatchesJson.hpp` | Extracts the player's stats from a Riot match |
| `Utils.hpp` | Helpers |
| `tests/` | `./tests/run_tests.sh`, runs in a temporary folder and never touches your data |

## License

[MIT](LICENSE). `httplib.h` is cpp-httplib by Yuji Hirose, also MIT (notice kept in the file).
