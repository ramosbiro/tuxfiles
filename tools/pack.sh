#!/bin/bash
# After the build: dist/ with the package of this system (rpm or deb). On Fedora, also the same files for ~/.local, for systems where nothing is installed in /usr.
# The build has to know where it is made: cmake -DTUXFILES_BUILD=fedora45
set -e
cd "$(dirname "$0")/.."
version=$(sed -n 's/^project(tuxfiles VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
made=$(sed -n 's/^TUXFILES_BUILD:[A-Z]*=//p' build/CMakeCache.txt)
[ -n "$made" ] || { echo "cmake -DTUXFILES_BUILD=... is missing"; exit 1; }
rm -rf dist build/home; mkdir -p dist
case $made in debian*) kind=deb;; *) kind=rpm;; esac
(cd build && rm -f ./*."$kind" && cpack -G ${kind^^} -D CPACK_PACKAGE_FILE_NAME="tuxfiles-$version-$made.x86_64")
cp build/*."$kind" dist/
if [ $kind = rpm ]; then
    cmake --install build --prefix "$PWD/build/home" --strip >/dev/null
    rm -rf build/home/share/polkit-1  # only root can put a rule there
    tar -C build/home --owner=0 --group=0 --numeric-owner -czf "dist/tuxfiles-$version-$made.x86_64.tar.gz" .
fi
(cd dist && sha256sum * > SHA256SUMS && cat SHA256SUMS)
