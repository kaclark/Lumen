#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
command -v emcc >/dev/null || { echo 'Install Emscripten or use docker compose up -d --build --wait'; exit 1; }
mkdir -p dist
if [ ! -f dist/speech/worker.js ]; then
 npm ci --prefix speech --ignore-scripts
 npm run --prefix speech build -- "$PWD/dist/speech"
fi
python3 scripts/bake-occlusion.py
python3 scripts/embed-shaders.py
cp -R web/. dist/
lua_sources=()
for s in vendor/lua/*.c; do
 case "$s" in */lua.c|*/luac.c) continue ;; esac
 lua_sources+=("$s")
done
emcc src/cathedral.c "${lua_sources[@]}" -Ivendor/lua -I.build -DLUA_USE_JUMPTABLE=0 -O3 -std=c11 -Wall -Wextra --embed-file gameplay@/gameplay --use-port=sdl2 -sWASM=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sEXPORTED_FUNCTIONS='["_main","_cathedral_environment","_cathedral_ceremony","_cathedral_start","_cathedral_pause","_cathedral_look","_cathedral_move","_cathedral_setting","_cathedral_resize","_cathedral_vest","_cathedral_next","_cathedral_view","_cathedral_stat"]' -sEXPORTED_RUNTIME_METHODS='["UTF8ToString"]' -o dist/engine.js
python3 - <<'PY'
from pathlib import Path
import hashlib,json
root=Path('dist'); h=hashlib.sha256()
paths=[]
for p in sorted(root.rglob('*')):
 if p.is_file() and p.name!='sw.js':
  relative=p.relative_to(root).as_posix()
  if not relative.startswith('speech/'):
   paths.append('./'+relative)
  h.update(p.read_bytes())
sw=root/'sw.js';sw.write_text(sw.read_text().replace('__VERSION__',h.hexdigest()[:16]).replace('__ASSETS__',json.dumps(['./']+paths)))
PY
