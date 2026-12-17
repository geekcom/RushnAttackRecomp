#!/bin/bash
# Build the release profile and package a player tarball for Linux x64 (no ROM inside).
# Needs Docker. Usage: tools/package-linux.sh "Rush'n Attack (USA).nes" X.Y.Z [output directory]
set -euo pipefail
TARGET=RushnAttackRecomp

if [ "${1:-}" != --inside ]; then
  ROM=$(realpath "${1:?ROM path}"); VERSION=${2:?version}
  ROOT=$(cd "$(dirname "$0")/.." && pwd)
  OUT=${3:-$ROOT/release}; mkdir -p "$OUT/build-linux"; OUT=$(realpath "$OUT")
  docker build -t rna-linux -f "$ROOT/tools/linux.Dockerfile" "$ROOT/tools"
  exec docker run --rm --network none --user "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$ROOT:/src:ro" -v "$ROM:/rom/game.nes:ro" -v "$OUT:/out" \
    rna-linux bash /src/tools/package-linux.sh --inside "$VERSION"
fi

VERSION=$2
BUILD=/out/build-linux
NAME=$TARGET-v$VERSION-Linux-x64
STAGE=$(mktemp -d)/$NAME
git config --global --add safe.directory '*'

cmake -S /src -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNESRECOMP_ROM=/rom/game.nes \
  -DNESRECOMP_BUILD_PROFILE=release -DNESRECOMP_BUILD_INPUT_PATHS=OFF -DNESRECOMP_NET_ICE=OFF -DNESRECOMP_GAME_VERSION="$VERSION" \
  -DSDL2_DIR=/opt/sdl2/lib/cmake/SDL2 -DPython3_EXECUTABLE=/usr/bin/python3.11 \
  -DCMAKE_DISABLE_FIND_PACKAGE_Freetype=ON -DOpenGL_GL_PREFERENCE=LEGACY \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
cmake --build "$BUILD" --parallel "$(nproc)" --target "$TARGET"

mkdir -p "$STAGE/lib" "$STAGE/mods"
cp "$BUILD/$TARGET" "$STAGE/"
cp -r "$BUILD/assets" "$STAGE/"
cp -r "$BUILD/mods/packages" "$STAGE/mods/"
cp -L /opt/sdl2/lib/libSDL2-2.0.so.0 "$STAGE/lib/"
strip --strip-unneeded "$STAGE/lib/libSDL2-2.0.so.0"
patchelf --set-rpath '$ORIGIN/lib' "$STAGE/$TARGET"
cp /src/recomplauncher.json /src/README.md "$STAGE/"
TOOL=/src/nesrecomp/tools/release_support.py
export PYTHONDONTWRITEBYTECODE=1
python3.11 "$TOOL" --stage "$STAGE" --build "$BUILD" --project /src --licenses
cp /src/rl-achievements/LICENSE "$STAGE/licenses/RecompAchievements-LICENSE.txt"
cp /src/rl-achievements/sdk/third_party/rcheevos/LICENSE "$STAGE/licenses/rcheevos-LICENSE.txt"
cp /src/rl-achievements/sdk/third_party/cjson/LICENSE "$STAGE/licenses/cJSON-LICENSE.txt"
python3.11 "$TOOL" --stage "$STAGE" --build "$BUILD" --project /src --build-record "$TARGET"
find "$STAGE" -type f -exec chmod 644 {} +
chmod 755 "$STAGE/$TARGET"

tar -C "$(dirname "$STAGE")" --owner=0 --group=0 -czf "/out/$NAME.tar.gz" "$NAME"
echo "Created $NAME.tar.gz"