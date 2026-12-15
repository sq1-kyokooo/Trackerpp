# LoL Performance Tracker (backend)

A local C++23 backend that reads a player's League of Legends matches from the Riot API
(Account-V1 / Match-V5) and turns them into **trends**: how your per-minute stats in your
last few games compare with your own baseline (e.g. "CS/min −14% in the last 5 games"),
instead of static averages.

> Work in progress. See [TODOS.md](TODOS.md) for what is done and what comes next.

## Status

- Startup creates the app folder (`~/LolTracker` on Linux/macOS, `%APPDATA%\LolTracker` on Windows)
  with `ConfigInit.json` and `UserData.json`.
- `GET /getPuuid?gameName=<name>&tagLine=<tag>` asks Riot for the player's PUUID and saves it.
- Next: match pipeline (list match IDs → fetch one match → extract the player's stats).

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

The Riot API key is **not** in the repository. Create it locally:

```bash
cp ApiKey.example.hpp ApiKey.hpp
# edit ApiKey.hpp and paste your key from https://developer.riotgames.com
```

`ApiKey.hpp` is in `.gitignore`. Development keys expire every 24 hours.

## Build and run

```bash
./Build.sh           # debug: -g, strict warnings, sanitizers   -> backend.out
./Build.sh release   # -O2                                      -> backend-release.out
./Build.sh run       # debug build, then start the server on http://127.0.0.1:8080
./Build.sh -w32      # standalone Windows 10/11 .exe (MinGW cross-compile) -> backend.exe
```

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
| `Utils.hpp`, `Register.hpp` | Helpers and (planned) logging |
| `ApiKey.example.hpp` | Template for the untracked `ApiKey.hpp` |

## License

[MIT](LICENSE). `httplib.h` is cpp-httplib by Yuji Hirose, also MIT (notice kept in the file).
