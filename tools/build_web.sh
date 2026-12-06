#!/usr/bin/env bash
# Builds the browser (WebAssembly + SDL2) version into web/.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EMSDK_WIN="${EMSDK:-C:/Users/Zeratul/Desktop/Work/toolchain/emsdk}"
EMSDK_UNIX="/c/Users/Zeratul/Desktop/Work/toolchain/emsdk"
export EMSDK="$EMSDK_WIN"
export EM_CONFIG="$EMSDK_WIN/.emscripten"
export PATH="$EMSDK_UNIX/python/3.13.3_64bit:$EMSDK_UNIX/upstream/bin:$EMSDK_UNIX/node/24.19.0_64bit:$PATH"
mkdir -p "$ROOT/docs"
: > "$ROOT/docs/.nojekyll"
"$EMSDK_UNIX/upstream/emscripten/emcc.exe" \
  -O2 -std=c++17 -fno-exceptions -fno-rtti \
  -sUSE_SDL=2 \
  -sSTACK_SIZE=1048576 \
  -sALLOW_MEMORY_GROWTH=0 \
  -sENVIRONMENT=web \
  -sEXIT_RUNTIME=0 \
  -sASSERTIONS=0 \
  -sEXPORTED_FUNCTIONS=["_main","_ag_state","_ag_shards","_ag_trial_id","_ag_trial_done","_ag_trial_win","_ag_key","_ag_tick","_ag_start","_ag_world","_ag_grant","_ag_trial_start","_ag_battle","_ag_hp","_ag_maxhp","_ag_lock","_ag_near","_ag_duel","_ag_enemy_hp","_ag_hurt","_ag_enemies","_ag_tp","_ag_journal","_ag_close","_ag_px","_ag_pz","_ag_pix"] \
  -sEXPORTED_RUNTIME_METHODS=["ccall","cwrap"] \
  --shell-file "$ROOT/tools/shell.html" \
  "$ROOT"/src/*.cpp \
  -o "$ROOT/docs/index.html"
echo "built $ROOT/docs/index.html"
