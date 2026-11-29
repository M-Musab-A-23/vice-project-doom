#!/usr/bin/env bash
# Cross-compiles a portable Windows x64 executable from Linux or macOS using zig.
#   pip install ziglang==0.13.0
#   ./tools/build_windows_cross.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$ROOT/build-win"
ZIG="python3 -m ziglang"
mkdir -p "$WORK/obj" "$ROOT/release"
if [ ! -d "$WORK/raylib" ]; then
  git clone --depth 1 -b 5.5 https://github.com/raysan5/raylib "$WORK/raylib"
fi
if [ ! -f "$WORK/libraylib.a" ]; then
  pushd "$WORK/raylib/src" >/dev/null
  for f in rcore rshapes rtextures rtext rmodels raudio utils rglfw; do
    $ZIG cc -target x86_64-windows-gnu -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 \
      -I. -Iexternal/glfw/include -c "$f.c" -o "$WORK/obj/$f.o"
  done
  popd >/dev/null
  $ZIG ar rcs "$WORK/libraylib.a" "$WORK"/obj/*.o
fi
cd "$ROOT/src"
$ZIG c++ -target x86_64-windows-gnu -std=c++17 -O2 -I"$WORK/raylib/src" -I"$WORK/raylib/src/external/glfw/include" \
  main.cpp game.cpp renderer.cpp scene.cpp audio.cpp resource.rc "$WORK/libraylib.a" \
  -lopengl32 -lgdi32 -lwinmm -lshell32 -luser32 -Wl,--subsystem,windows \
  -o "$ROOT/release/ViceProjectDoom.exe"
echo "Built $ROOT/release/ViceProjectDoom.exe"
