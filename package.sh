#!/usr/bin/env bash
# Builds the archive of a release in dist/: gdrive-<version>-linux-<architecture>.tar.gz, for this computer's
# architecture. Arguments go to CMake, such as -DCPM_mpvx_SOURCE=../mpvx to use the mpvx beside this folder.
set -euo pipefail
cd "$(dirname "$0")"

version=$(sed -nE 's/^ *"version": "([^"]+)".*/\1/p' mpvx-plugin.json)
arch=$(uname -m)
cmake --preset release "$@"
cmake --build --preset release --target mpvx-gdrive -j"${JOBS:-2}"

rm -rf dist
folder=dist/$arch
mkdir -p "$folder/bin"
strip -o "$folder/bin/mpvx-gdrive" build/release/package/bin/mpvx-gdrive
cp mpvx-plugin.json README.md LICENSE "$folder/"
chmod -R u=rwX,go=rX "$folder"
tar -C "$folder" --sort=name --owner=0 --group=0 --numeric-owner --mtime=@0 --format=ustar -cf - LICENSE README.md bin mpvx-plugin.json |
    gzip -n9 > "dist/gdrive-$version-linux-$arch.tar.gz"
(cd dist && sha256sum ./*.tar.gz)
