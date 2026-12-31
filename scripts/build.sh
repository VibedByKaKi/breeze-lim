#!/usr/bin/env bash
# Fetches Breeze, KDE's menu importer and Global Menu widget, patches them and packages a .deb.
set -euo pipefail

version=${BREEZE_VERSION:-6.8.4}
revision=${PACKAGE_REVISION:-0}
root=$(cd "$(dirname "$0")/.." && pwd)
work=$root/build

rm -rf "$work"
mkdir -p "$work"
git clone --quiet --depth 1 --branch "v$version" https://github.com/KDE/breeze.git "$work/breeze"
git clone --quiet --depth 1 --branch "v$version" --filter=blob:none --sparse \
    https://github.com/KDE/plasma-workspace.git "$work/plasma-workspace"
git -C "$work/plasma-workspace" sparse-checkout set libdbusmenuqt applets/appmenu

git -C "$work/breeze" apply --verbose "$root/patches/breeze.patch"
cp "$root/src/breeze.json" "$work/breeze/kdecoration/breeze.json"
git -C "$work/plasma-workspace" apply --verbose "$root/patches/appmenu.patch"
cp "$root"/src/appmenu/{CMakeLists.txt,metadata.json} "$work/plasma-workspace/applets/appmenu/"

cmake -S "$root" -B "$work/cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DBREEZE_VERSION="$version" \
    -DPACKAGE_REVISION="$revision" \
    -DBREEZE_SOURCE_DIR="$work/breeze" \
    -DDBUSMENU_SOURCE_DIR="$work/plasma-workspace/libdbusmenuqt" \
    -DAPPMENU_SOURCE_DIR="$work/plasma-workspace/applets/appmenu"
cmake --build "$work/cmake" --parallel "$(nproc)"
(cd "$work/cmake" && cpack)
cp "$work"/cmake/*.deb "$root/"
