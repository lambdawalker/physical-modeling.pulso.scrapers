#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
[[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
deps=${DEPS:-/tmp/stand}
mkdir -p dist
for suffix in Windows-x64.zip Linux-x64.tar.gz macOS-universal.zip; do
  cp "Downloads/Surco-$suffix" "dist/Surco-$v-$suffix"
done
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Surco --platform linux
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Surco --platform windows
makensis -V2 "-DVERSION=$v" "-DSDL_DLL=$(realpath "$deps/win/SDL2.dll")" packaging/windows.nsi

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 755 "$root"
mkdir -p "$root"/{DEBIAN,usr/lib/surco-scrapers/vst3,usr/share/doc/surco}
install -m755 packaging/debian/config "$root/DEBIAN/"
sh Source/vendor/pulso/common/tools/build/debian/hooks.sh "$root" Surco surco-scrapers "$v"
install -m644 packaging/debian/templates "$root/DEBIAN/"
cat > "$root/DEBIAN/control" <<CONTROL
Package: surco-scrapers
Version: $v
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Surco contributors <100535891+lambdawalker@users.noreply.github.com>
Depends: debconf, libc6, libstdc++6, libgcc-s1, libasound2t64 | libasound2, libx11-6, libx11-xcb1, libxcb1, libxext6, libxrandr2, libcairo2
Description: Surco physical modeling scrapers instrument
 Standalone application and stereo and multi-output VST3 and CLAP plug-ins.
CONTROL
mkdir -p "$root/usr/bin"
install -Dm755 Source/standalone/out/Surco "$root/usr/lib/surco-scrapers/Surco"
install -Dm644 "$deps/linux/libSDL2-2.0.so" "$root/usr/lib/surco-scrapers/libSDL2-2.0.so.0"
ln -s ../lib/surco-scrapers/Surco "$root/usr/bin/surco"
install -Dm644 packaging/surco.desktop "$root/usr/share/applications/surco.desktop"
cp -r bin/{Surco,SurcoMulti}-"$v".vst3 "$root/usr/lib/surco-scrapers/vst3/"
cp Source/standalone/PLAY.txt "$root/usr/share/doc/surco/"
notices="$root/usr/share/doc/surco/copyright"
cat Source/standalone/out/Surco.app/Contents/Resources/Notices.txt > "$notices"
for license in Source/DPF/LICENSE Source/DPF/dgl/src/pugl-upstream/COPYING Source/vendor/{bx,bgfx,bimg}/LICENSE; do
  printf '\n%s\n' "$license" >> "$notices"
  cat "$license" >> "$notices"
done
mkdir -p "$root/usr/lib/clap"
cp bin/{Surco,SurcoMulti}-"$v".clap "$root/usr/lib/clap/"
dpkg-deb --root-owner-group --build "$root" "dist/Surco-${v}-Linux-amd64.deb"
uv run -m zipfile -c "dist/Surco-$v-Linux-VST3.zip" bin/{Surco,SurcoMulti}-"$v".vst3 "$notices" Source/standalone/PLAY.txt
