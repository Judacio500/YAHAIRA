#!/usr/bin/env bash
# MSYS2 MINGW64, from repo or script directory; Docker Desktop running.
set -euo pipefail
cd "$(dirname "$0")/../.."
[[ "${MSYSTEM:-}" == MINGW64 ]] || { echo 'Use the MSYS2 MINGW64 shell (not Git Bash).'; exit 1; }
for cmd in gcc objdump pkg-config python docker; do command -v "$cmd" >/dev/null || { echo "Missing $cmd"; exit 1; }; done
pkg-config --exists libcjson || { echo 'Missing MinGW libcjson'; exit 1; }
MAKE=make; if command -v mingw32-make >/dev/null; then MAKE=mingw32-make; fi
"$MAKE" -C src/games views PYTHON=python
mkdir -p packages/.native-build
MSYS_NO_PATHCONV=1 docker compose --env-file config/local-db/compose.env --env-file config/local-db/tls.env -f compose.db.yaml -f compose.release.yaml run --rm --build native sh -ec 'make -C /source/src/games servers && make -C /source/src/games check PYTHON=python3; for g in pong snake maze escape; do cp "/source/src/games/build/$g-server" "/packages/.native-build/$g-server"; chmod +x "/packages/.native-build/$g-server"; done'
# Use native Windows Python so file paths and PE executable names are correct.
python scripts/release/stage-mixed-games.py
