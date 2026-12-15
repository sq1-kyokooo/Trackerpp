#!/usr/bin/env bash
# backend compiler
#
#   ./Build.sh            modo debug: -g -> backend.out
#   ./Build.sh release    modo release: -O2         -> backend-release.out
#   ./Build.sh run        compiles in debug mode and runs backend.out, doenst work on windows tho
#   ./Build.sh -w32       Windows 10/11 64 bits             -> backend.exe
#                         (cross compiling with MinGW-w64, all static linked dlls)
#

set -euo pipefail


cd "$(dirname "$0")"


if [[ ! -f ApiKey.hpp ]]; then
    echo "ERROR: falta ApiKey.hpp (la API key de Riot no se sube a git). Créala con:" >&2
    echo "  cp ApiKey.example.hpp ApiKey.hpp   # y pega tu key de https://developer.riotgames.com" >&2
    exit 1
fi

MODO="${1:-debug}"
EJECUTAR=0
if [[ "$MODO" == "run" ]]; then
    MODO=debug
    EJECUTAR=1
fi


AVISOS=(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wnull-dereference -Wformat=2 -Wmissing-declarations)
CXXFLAGS=(-std=c++23 -pthread -I. -DCPPHTTPLIB_OPENSSL_SUPPORT "${AVISOS[@]}")
LIBS=(-lssl -lcrypto)
CXXBIN=g++   
OBJS_EXTRA=()

case "$MODO" in
    debug)
        CXXFLAGS+=(-g -O0)
        SALIDA=backend.out
        if echo 'int main(){}' | g++ -x c++ -fsanitize=address,undefined - -o /dev/null 2>/dev/null; then
            SAN=(-fsanitize=address,undefined -fno-omit-frame-pointer)
            CXXFLAGS+=("${SAN[@]}")
            LIBS+=("${SAN[@]}")
        else
            echo "aviso: sanitizers no disponibles (sudo dnf install libasan libubsan), compilando sin ellos" >&2
        fi
        ;;
    release)
        CXXFLAGS+=(-O2 -DNDEBUG)
        SALIDA=backend-release.out
        ;;
    -w32)

        CXXBIN=x86_64-w64-mingw32-g++
        if ! command -v "$CXXBIN" >/dev/null; then
            echo "ERROR: falta el compilador cruzado para Windows. Instálalo con:" >&2
            echo "  sudo dnf install mingw64-gcc-c++ mingw64-openssl-static mingw64-zlib-static mingw64-winpthreads-static" >&2
            exit 1
        fi
        mkdir -p build/w32-include
        ln -sfn /usr/include/nlohmann build/w32-include/nlohmann
        # _WIN32_WINNT=0x0A00
        CXXFLAGS+=(-O2 -DNDEBUG -D_WIN32_WINNT=0x0A00 -isystem build/w32-include)

        LIBS+=(-lz -lws2_32 -lcrypt32 -lgdi32 -ladvapi32 -luser32 -lpathcch -static -s)
        SALIDA=backend.exe

        mkdir -p build/w32
        cat > build/w32/backend.manifest <<'MANIFEST'
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <assemblyIdentity type="win32" name="LolTracker.Backend" version="1.0.0.0"/>
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
    <security>
      <requestedPrivileges>
        <requestedExecutionLevel level="asInvoker" uiAccess="false"/>
      </requestedPrivileges>
    </security>
  </trustInfo>
  <compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1">
    <application>
      <!-- Windows 10 y 11 -->
      <supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
    </application>
  </compatibility>
  <application xmlns="urn:schemas-microsoft-com:asm.v3">
    <windowsSettings>
      <activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/WindowsSettings">UTF-8</activeCodePage>
      <longPathAware xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">true</longPathAware>
    </windowsSettings>
  </application>
</assembly>
MANIFEST
        
        echo "1 24 \"$PWD/build/w32/backend.manifest\"" > build/w32/backend.rc
        x86_64-w64-mingw32-windres build/w32/backend.rc -O coff -o build/w32/backend-res.o
        OBJS_EXTRA=(build/w32/backend-res.o)
        ;;
    *)
        echo "uso: ./Build.sh [debug|release|run|-w32]" >&2
        exit 2
        ;;
esac

CXX=("$CXXBIN")
if command -v ccache >/dev/null; then
    CXX=(ccache "$CXXBIN")
else
    echo "aviso: ccache no está instalado, compilando sin caché" >&2
fi

LDFLAGS=()

if [[ "$MODO" == "-w32" ]]; then
    :
elif command -v mold >/dev/null; then
    LDFLAGS=(-fuse-ld=mold)
else
    echo "aviso: mold no está instalado, usando el linker por defecto" >&2
fi

DIR="build/${MODO#-}"   # -w32 -> build/w32
mkdir -p "$DIR"

if [[ "$MODO" == "debug" ]]; then
    {
        echo "["
        primero=1
        for src in *.cpp; do
            (( primero )) || echo ","
            primero=0
            printf '  {"directory": "%s", "file": "%s", "arguments": ["g++"' "$PWD" "$src"
            for f in "${CXXFLAGS[@]}" -c "$src"; do printf ', "%s"' "$f"; done
            printf ']}'
        done
        echo
        echo "]"
    } > compile_commands.json
fi


pids=()
objs=()
for src in *.cpp; do
    obj="$DIR/${src%.cpp}.o"
    objs+=("$obj")
    "${CXX[@]}" "${CXXFLAGS[@]}" -c "$src" -o "$obj" &
    pids+=("$!")
done

fallo=0
for pid in "${pids[@]}"; do
    wait "$pid" || fallo=1
done
if (( fallo )); then
    echo "ERROR: falló la compilación" >&2
    exit 1
fi

"$CXXBIN" "${LDFLAGS[@]}" -pthread "${objs[@]}" "${OBJS_EXTRA[@]}" -o "$SALIDA" "${LIBS[@]}"

if [[ "$MODO" == "-w32" ]]; then
    ajenas=$(x86_64-w64-mingw32-objdump -p "$SALIDA" | sed -n 's/^\s*DLL Name: //p' \
        | grep -viE '^(kernel32|user32|advapi32|gdi32|ws2_32|crypt32|bcrypt|msvcrt|ucrtbase|shell32|ole32|api-ms-win-.*)\.dll$' || true)
    if [[ -n "$ajenas" ]]; then
        echo "ERROR: $SALIDA no es standalone, depende de DLLs que no trae Windows:" >&2
        echo "$ajenas" >&2
        rm -f "$SALIDA"
        exit 1
    fi
fi

echo "OK: $SALIDA ($MODO)"

if (( EJECUTAR )); then
    exec "./$SALIDA"
fi
