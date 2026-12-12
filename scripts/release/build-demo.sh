#!/usr/bin/env bash
# Run on Windows in the MSYS2 MINGW64 shell (with GCC/freeglut/libcjson/pkg-config installed).
set -euo pipefail
cd "$(dirname "$0")/../.."
root="$PWD"
package="$root/packages/6901acb9-2343-4ad2-9e9a-732c868cd414/1.0.0"
if [[ -f "$package/manifest.json" ]]; then echo "Demo package already exists; do not overwrite a published version." >&2; exit 1; fi
mkdir -p "$package/client/assets" "$package/server"
make -C src/sdk/c -f Makefile.view demo
cp src/sdk/c/build/game_client.exe "$package/client/game_client.exe"
# Copy MinGW runtime dependencies recursively, including transitive DLL imports.
copy_deps() {
    local binary="$1" dll source
    while IFS= read -r dll; do
        source="${MINGW_PREFIX:-/mingw64}/bin/$dll"
        if [[ -f "$source" && ! -f "$package/client/$dll" ]]; then
            cp "$source" "$package/client/$dll"
            copy_deps "$package/client/$dll"
        fi
    done < <(objdump -p "$binary" | awk '/DLL Name:/{print $3}' | tr -d '\r')
}
copy_deps "$package/client/game_client.exe"
printf 'YAH demo assets directory\n' > "$package/client/assets/README.txt"
# Build Linux authoritative executable in the same Ubuntu generation as the runtime image.
# MSYS path conversion must be disabled for paths inside the container.
MSYS_NO_PATHCONV=1 docker compose --env-file config/local-db/compose.env --env-file config/local-db/tls.env -f compose.db.yaml -f compose.release.yaml run --rm --build native sh -c 'make && make check && make check-async PYTHON=python3 && make check-game PYTHON=python3 && cp build/yah-sdk /packages/6901acb9-2343-4ad2-9e9a-732c868cd414/1.0.0/server/game_server && chmod +x /packages/6901acb9-2343-4ad2-9e9a-732c868cd414/1.0.0/server/game_server'
python scripts/release/demo_manifest.py
