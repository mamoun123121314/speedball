#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 || $(uname -s) != Darwin || $(uname -m) != arm64 ]]; then
    echo 'Usage on Apple Silicon: build-and-test.sh VERSION OUTPUT_DIR' >&2
    exit 2
fi
repo=$(cd "$(dirname "$0")/../.." && pwd)
cd "$repo"
version=$(python3 packaging/release_assets.py version --version "$1")
numeric=$(python3 packaging/release_assets.py version --version "$version" --field numeric)
mkdir -p "$2" build/ci
output=$(cd "$2" && pwd)
work=$(mktemp -d "$repo/build/ci/macos.XXXXXXXX")
mount="$work/mount"
mkdir "$mount"
mounted=false
cleanup() {
    if [[ $mounted == true ]]; then hdiutil detach "$mount"; fi
}
trap cleanup EXIT

export MACOSX_DEPLOYMENT_TARGET=15.0
conan profile detect --exist-ok
conan install . -of "$work/deps" -s build_type=Release -s compiler.cppstd=23 \
    -s os.version=15.0 -o '*:shared=False' --build=missing --format=json --out-file "$work/conan-graph.json"
cmake -S . -B "$work/build" -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_TOOLCHAIN_FILE="$work/deps/conan_toolchain.cmake"
cmake --build "$work/build" --parallel 3
SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT=0x0000/0x0000 ctest --test-dir "$work/build" --output-on-failure --no-tests=error
cmake --install "$work/build" --prefix "$work/image"
app="$work/image/Speedball.app"
program="$app/Contents/MacOS/Speedball"
python3 packaging/dependency_notices.py "$work/conan-graph.json" "$app/Contents/Resources/licenses"
/usr/libexec/PlistBuddy -c "Set :CFBundleShortVersionString $numeric" "$app/Contents/Info.plist" ||
    /usr/libexec/PlistBuddy -c "Add :CFBundleShortVersionString string $numeric" "$app/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :CFBundleVersion $numeric" "$app/Contents/Info.plist" ||
    /usr/libexec/PlistBuddy -c "Add :CFBundleVersion string $numeric" "$app/Contents/Info.plist"
[[ $(lipo -archs "$program") == arm64 ]]
vtool -show-build "$program" | grep -E 'minos +15\.0$'
otool -L "$program" | awk 'NR > 1 && $1 !~ /^\/System\/Library\// && $1 !~ /^\/usr\/lib\// { print; bad=1 } END { exit bad }'
xattr -cr "$app"
codesign --force --sign - "$app"

pkg="$output/Speedball-$version-macos-arm64.pkg"
dmg="$output/Speedball-$version-macos-arm64.dmg"
pkgbuild --component "$app" --install-location /Applications --identifier org.speedball.game --version "$numeric" "$pkg"
ln -s /Applications "$work/image/Applications"
hdiutil create -volname "Speedball $version" -srcfolder "$work/image" -format UDZO -imagekey zlib-level=3 "$dmg"
hdiutil verify "$dmg"
hdiutil attach -readonly -nobrowse -mountpoint "$mount" "$dmg"
mounted=true
[[ $(readlink "$mount/Applications") == /Applications ]]
pkgutil --expand-full "$pkg" "$work/expanded"
# Verify each format's actual payload, not just the staging tree.
for installed in "$mount/Speedball.app" "$work/expanded/Payload/Speedball.app"; do
    [[ $(/usr/libexec/PlistBuddy -c 'Print :CFBundleVersion' "$installed/Contents/Info.plist") == "$numeric" ]]
    codesign --verify --strict "$installed"
    (cd "$work" && "$installed/Contents/MacOS/Speedball" --check-assets)
done
