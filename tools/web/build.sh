#!/bin/bash
# Builds the web version of the game (WebAssembly) : <build>/game/bin/index.html (and index.js, .wasm, .data).
# Usage : tools/web/build.sh [build directory, default : build-web]
# SAD_PACKS=packs/kanto[:<folder>...] : the packs laid over the game in its package (src/src/Game/Packs ; a private build, never the
# public page) ; not given : none, whatever an earlier build had
# Needs the Emscripten SDK : "source <emsdk>/emsdk_env.sh" before, or EMSDK=<emsdk directory>. The first build also
# builds the SDL3 libraries for the web (external/ska/tools/web/build_deps.sh, in <build>/deps).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BUILD=$(realpath -m "${1:-$ROOT/build-web}")

if ! command -v emcmake > /dev/null; then
	if [ -n "${EMSDK:-}" ] && [ -f "$EMSDK/emsdk_env.sh" ]; then
		source "$EMSDK/emsdk_env.sh" > /dev/null 2>&1
	else
		echo "Emscripten is not found : source <emsdk>/emsdk_env.sh, or set EMSDK=<emsdk directory>" >&2
		exit 1
	fi
fi

DEPS="$BUILD/deps"
if [ ! -f "$DEPS/lib/libSDL3_mixer.a" ]; then
	"$ROOT/external/ska/tools/web/build_deps.sh" "$DEPS"
fi

# SAD_WEB_PROFILE=1 : the names of the functions kept in the modules, for a CPU profile (tools/web/perf)
LINK_FLAGS=""
if [ -n "${SAD_WEB_PROFILE:-}" ]; then
	LINK_FLAGS="--profiling-funcs"
fi

PACKS=$(printf '%s' "${SAD_PACKS:-}" | tr ':' ';')
emcmake cmake -S "$ROOT" -B "$BUILD/game" -DSAD_PACKS="$PACKS" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$DEPS" -DCMAKE_FIND_ROOT_PATH="$DEPS" -DCMAKE_EXE_LINKER_FLAGS="$LINK_FLAGS" > /dev/null
# The game files are packed when the page is linked : linked again at each build
rm -f "$BUILD/game/bin/index.html"
cmake --build "$BUILD/game" -j"$(nproc)" --target smash_and_dash_web
echo "The game : $BUILD/game/bin/index.html (tools/web/serve.sh to play it from the other devices of the network)"
