#!/bin/bash
# After the build: dist/ with the rpm, and the same files for ~/.local, for systems where nothing is installed in /usr.
set -e
cd "$(dirname "$0")/.."
version=$(sed -n 's/^project(tuxfiles VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
rm -rf dist build/home; mkdir -p dist
(cd build && cpack -G RPM -D CPACK_PACKAGE_FILE_NAME="tuxfiles-$version-fedora45.x86_64")
cp build/*.rpm dist/
cmake --install build --prefix "$PWD/build/home" --strip >/dev/null
rm -rf build/home/share/polkit-1  # only root can put a rule there
tar -C build/home --owner=0 --group=0 --numeric-owner -czf "dist/tuxfiles-$version-fedora45.x86_64.tar.gz" .
(cd dist && sha256sum * > SHA256SUMS && cat SHA256SUMS)
