#!/usr/bin/env bash
# Compila y corre los tests.
#
#   ./tests/run_tests.sh          tests de Config/Disk y del backend sin internet
#   ./tests/run_tests.sh --api    además arranca el backend y consulta la API real de Riot
#                                 (necesita el puerto 8080 libre. TODO: enviar la key con POST /updateKey,
#                                 hasta entonces los tests que consultan a Riot fallan)
#
# El jugador del test de API se puede cambiar:  RIOT_ID="Nombre#TAG" ./tests/run_tests.sh --api
# Todo corre con un HOME temporal: tu ~/LolTracker no se toca.
set -uo pipefail
cd "$(dirname "$0")/.."

API=0
case "${1:-}" in
    "") ;;
    --api) API=1 ;;
    *) echo "uso: ./tests/run_tests.sh [--api]" >&2; exit 2 ;;
esac

DIR=build/tests
mkdir -p "$DIR"
TMP=$(mktemp -d)
SERVIDOR=""
limpiar(){
    [[ -n "$SERVIDOR" ]] && kill "$SERVIDOR" 2>/dev/null
    rm -rf "$TMP"
}
trap limpiar EXIT

# ---------- compilar ----------
CXX=(g++); command -v ccache >/dev/null && CXX=(ccache g++)
SAN=()
if echo 'int main(){}' | g++ -x c++ -fsanitize=address,undefined - -o /dev/null 2>/dev/null; then
    SAN=(-fsanitize=address,undefined -fno-omit-frame-pointer)
else
    echo "aviso: sin sanitizers, un return faltante puede pasar sin ser detectado" >&2
fi
# -w: aquí no interesan los avisos, para eso está ./Build.sh
FLAGS=(-std=c++23 -pthread -I. -DCPPHTTPLIB_OPENSSL_SUPPORT -g -O0 -w "${SAN[@]}")

pids=(); comunes=()
for src in *.cpp tests/DiskTests.cpp; do
    obj="$DIR/$(basename "${src%.cpp}").o"
    [[ "$src" != Backend.cpp && "$src" != tests/* ]] && comunes+=("$obj")
    "${CXX[@]}" "${FLAGS[@]}" -c "$src" -o "$obj" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p" || { echo "ERROR: no compila" >&2; exit 1; }; done
g++ -pthread "${SAN[@]}" "$DIR/DiskTests.o" "${comunes[@]}" -o "$DIR/disk_tests" -lssl -lcrypto || exit 1

BIEN=0; MAL=0
ok(){ echo "[ OK  ] $1"; BIEN=$((BIEN+1)); }
mal(){ echo "[FALLA] $1"; MAL=$((MAL+1)); }

# ---------- Config / Disk: cada test en su proceso y con su HOME ----------
EXE="$PWD/$DIR/disk_tests"
mapfile -t TESTS < <("$EXE")
for t in "${TESTS[@]}"; do
    (
        mkdir "$TMP/$t"
        LOLTRACKER_TEST_HOME="$TMP/$t" HOME="$TMP/$t" timeout 20 "$EXE" "$t" > "$TMP/$t.log" 2>&1
        echo $? > "$TMP/$t.exit"
    ) 2>/dev/null &
done
wait
for t in "${TESTS[@]}"; do
    if [[ "$(cat "$TMP/$t.exit")" == 0 ]]; then ok "$t"; else mal "$t"; head -8 "$TMP/$t.log" | cut -c1-220; fi
done

# ---------- backend sin internet ----------
# unshare crea una red aislada: el backend no puede llegar a Riot, y su puerto 8080 es otro
# distinto al de la PC. Riot no contesta -> debe responder 502 con un JSON de error, sin caerse.
echo "--- backend sin internet"
g++ -pthread "${SAN[@]}" "$DIR/Backend.o" "${comunes[@]}" -o "$DIR/backend_test" -lssl -lcrypto || exit 1
if unshare -rn ip link set lo up 2>/dev/null; then
    mkdir "$TMP/offline"
    OUT="$TMP/offline" EXE="$PWD/$DIR/backend_test" timeout 40 unshare -rn bash -c '
        ip link set lo up
        HOME="$OUT" "$EXE" > "$OUT/log" 2>&1 & p=$!
        for _ in {1..50}; do curl -s -o /dev/null http://127.0.0.1:8080/ && break; sleep 0.1; done
        curl -s -m 15 -o "$OUT/body400" -w "%{http_code}" "http://127.0.0.1:8080/getPuuid" > "$OUT/cod400"
        curl -s -m 15 -o "$OUT/body502" -w "%{http_code}" "http://127.0.0.1:8080/getPuuid?gameName=a&tagLine=b" > "$OUT/cod502"
        curl -s -m 15 -o "$OUT/bodyMatch" -w "%{http_code}" "http://127.0.0.1:8080/getMatch" > "$OUT/codMatch"
        for r in localPuuid localMatches; do
            curl -s -m 15 -o "$OUT/body$r" -w "%{http_code}" "http://127.0.0.1:8080/$r" > "$OUT/cod$r"
        done
        sleep 0.2
        kill -0 $p 2>/dev/null && touch "$OUT/vivo"
        kill $p 2>/dev/null; wait $p' 2>/dev/null
    for c in 400 502; do
        [[ $c == 400 ]] && n=offline_sin_parametros || n=offline_riot_no_responde
        llego=$(cat "$TMP/offline/cod$c" 2>/dev/null)
        if [[ "$llego" != "$c" ]]; then mal "$n: se esperaba HTTP $c y llegó ${llego:-nada}"
        elif ! grep -q '^{.*"error":' "$TMP/offline/body$c"; then mal "$n: el body no es un objeto JSON con \"error\""
        else ok "$n"; fi
    done
    llego=$(cat "$TMP/offline/codMatch" 2>/dev/null)
    if [[ "$llego" == 400 ]] && grep -q '^{.*"error":' "$TMP/offline/bodyMatch"; then ok "offline_getMatch_sin_puuid"
    else mal "offline_getMatch_sin_puuid: se esperaba HTTP 400 con \"error\" y llegó ${llego:-nada}"; fi
    for r in localPuuid localMatches; do # usuario nuevo: 200 y {}, sin necesitar a Riot
        llego=$(cat "$TMP/offline/cod$r" 2>/dev/null)
        if [[ "$llego" == 200 && "$(cat "$TMP/offline/body$r")" == "{}" ]]; then ok "offline_$r"
        else mal "offline_$r: se esperaba HTTP 200 con {} y llegó ${llego:-nada}"; fi
    done
    if [[ -e "$TMP/offline/vivo" ]]; then ok "offline_servidor_sigue_vivo"
    else mal "offline_servidor_sigue_vivo"; grep -m2 -E "runtime error|terminate|what" "$TMP/offline/log" | cut -c1-220; fi
else
    echo "aviso: no se puede crear una red aislada (unshare), se omiten estos tests" >&2
fi

# ---------- API real ----------
if (( API )); then
    echo "--- API de Riot"
    URL=http://127.0.0.1:8080
    RIOT_ID="${RIOT_ID:-Hide on bush#KR1}"
    if (exec 3<>/dev/tcp/127.0.0.1/8080) 2>/dev/null; then
        echo "ERROR: el puerto 8080 está en uso, cierra el otro backend" >&2; exit 1
    fi
    mkdir "$TMP/api"
    HOME="$TMP/api" "$DIR/backend_test" > "$TMP/api.log" 2>&1 & SERVIDOR=$!
    for _ in {1..50}; do curl -s -o /dev/null "$URL/" && break; sleep 0.1; done

    pedir(){ # nombre tag -> deja el body en $TMP/body e imprime el código HTTP
        curl -s -m 20 -G -o "$TMP/body" -w '%{http_code}' \
            --data-urlencode "gameName=$1" --data-urlencode "tagLine=$2" "$URL/getPuuid"
    }
    USUARIO="$TMP/api/LolTracker/UserData.json"
    codigo=$(pedir "${RIOT_ID%#*}" "${RIOT_ID##*#}")
    puuid=$(grep -oP '"Puuid":"\K[^"]+' "$TMP/body")
    if [[ "$codigo" == 200 && -n "$puuid" ]]; then ok "api_devuelve_puuid ($RIOT_ID)"
    else mal "api_devuelve_puuid ($RIOT_ID): HTTP $codigo, sin Puuid (¿key vencida?)"; fi
    if [[ -n "$puuid" ]] && grep -qF "$puuid" "$USUARIO"; then ok "api_guarda_puuid"
    else mal "api_guarda_puuid"; fi

    codigo=$(pedir "zzNoExiste9187" "ZZ9Q8")
    if [[ "$codigo" == 404 ]] && ! grep -q '^{.*"error":' "$TMP/body"; then
        mal "api_jugador_inexistente: el body no es un objeto JSON con \"error\""
    elif [[ "$codigo" == 404 ]]; then ok "api_jugador_inexistente"
    else mal "api_jugador_inexistente: se esperaba HTTP 404 y llegó $codigo"; fi
    codigo=$(curl -s -m 20 -o /dev/null -w '%{http_code}' "$URL/getPuuid")
    if [[ "$codigo" == 400 ]]; then ok "api_sin_parametros"
    else mal "api_sin_parametros: se esperaba HTTP 400 y llegó $codigo"; fi
    if kill -0 "$SERVIDOR" 2>/dev/null; then ok "api_servidor_sigue_vivo"
    else mal "api_servidor_sigue_vivo"; tail -5 "$TMP/api.log" | cut -c1-220; fi
fi

echo
echo "$BIEN bien, $MAL mal"
(( MAL == 0 ))
