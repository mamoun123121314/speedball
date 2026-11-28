#!/usr/bin/env bash
set -euo pipefail
inside=false
if [[ ${1:-} == --inside ]]; then inside=true; shift; fi
[[ $# == 3 ]] || { echo 'Usage: build-and-test.sh STAGE VERSION OUTPUT_DIRECTORY' >&2; exit 2; }
repo=$(cd "$(dirname "$0")/../.." && pwd)
cd "$repo"
case $1 in
    ubuntu-amd64) stage=ubuntu; target=ubuntu:24.04; arch=amd64; machine=x86_64; docker_arch=amd64; suffix=ubuntu24.04-amd64.deb ;;
    debian-arm64) stage=debian; target=debian:12-slim; arch=arm64; machine=aarch64; docker_arch=arm64; suffix=debian12-arm64.deb ;;
    el9-x86_64) stage=el9; target=rockylinux/rockylinux:9; arch=x86_64; machine=x86_64; docker_arch=amd64; suffix=el9-x86_64.rpm ;;
    *) echo "Unknown Linux stage: $1" >&2; exit 2 ;;
esac
version=$(python3 packaging/release_assets.py version --version "$2")
if [[ $stage == el9 ]]; then
    rpm_version=$(python3 packaging/release_assets.py version --version "$version" --field rpm_version)
    rpm_release=$(python3 packaging/release_assets.py version --version "$version" --field rpm_release)
    package_version="$rpm_version-$rpm_release.el9"
else
    package_version=$(python3 packaging/release_assets.py version --version "$version" --field debian)
fi
name="Speedball-$version-$suffix"
mkdir -p "$3"
output=$(cd "$3" && pwd)

if [[ $inside == false ]]; then
    image="speedball-build-$1"
    docker build --platform "linux/$docker_arch" --target "$stage" -t "$image" packaging/linux
    docker run --rm --platform "linux/$docker_arch" -v "$repo:/src:ro" -v "$output:/out" \
        "$image" bash /src/packaging/linux/build-and-test.sh --inside "$1" "$version" /out
    docker run --rm --platform "linux/$docker_arch" -v "$repo/packaging/linux:/tools:ro" -v "$output:/out:ro" \
        "$target" bash /tools/smoke-install.sh "/out/$name" "$arch" "$package_version"
    exit
fi

[[ $(uname -m) == "$machine" ]]
if [[ $stage == el9 ]]; then
    # shellcheck disable=SC1091
    source /opt/rh/gcc-toolset-13/enable
fi
git config --global --add safe.directory "$repo/extern/Hazel"
work=$(mktemp -d /tmp/speedball.XXXXXXXX)
conan profile detect --exist-ok
# Use X11 (also available via XWayland) and ALSA. Avoid depending on builder-only audio or window stacks.
conan install . -of "$work/deps" -s compiler.cppstd=23 -s build_type=Release \
    -o '*:shared=False' -o 'sdl/*:pulse=False' -o 'sdl/*:wayland=False' -o 'sdl/*:libunwind=False' \
    -c 'tools.cmake.cmaketoolchain:user_presets=' --build=missing --format=json --out-file "$work/conan-graph.json"
cmake -S . -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$work/deps/conan_toolchain.cmake" \
    '-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc'
cmake --build "$work/build" --parallel 3
SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT=0x0000/0x0000 ctest --test-dir "$work/build" --output-on-failure --no-tests=error
stage_root="$work/stage"
cmake --install "$work/build" --prefix "$stage_root/usr"
cd "$stage_root/usr"
mkdir -p lib/speedball share/speedball
mv bin/speedball lib/speedball/
for item in sprites title-screen audio icon.png; do
    mv "bin/$item" share/speedball/
    ln -s "../../share/speedball/$item" "lib/speedball/$item"
done
printf '#!/bin/sh\nexec /usr/lib/speedball/speedball "$@"\n' > bin/speedball
chmod 755 bin/speedball
python3 "$repo/packaging/dependency_notices.py" "$work/conan-graph.json" share/speedball/licenses
readelf -d lib/speedball/speedball > "$work/imports.txt"
if grep -Eq 'RUNPATH|RPATH|\[(libSDL|libpng|libspdlog|libfmt)' "$work/imports.txt"; then
    echo 'Unexpected developer path or game-library import:' >&2
    cat "$work/imports.txt" >&2
    exit 1
fi
cd "$work"
if [[ $stage == el9 ]]; then
    cat > speedball.spec <<SPEC
Name: speedball
Version: $rpm_version
Release: $rpm_release.el9
Summary: Speedball local multiplayer arcade game
License: LicenseRef-Speedball
%global debug_package %{nil}
%global _build_id_links none
%global _binary_payload w3.gzdio

%description
Local shared-screen arcade soccer for two or four players.

%install
rmdir %{buildroot}
mv "$stage_root" %{buildroot}

%files
%{_bindir}/speedball
%{_prefix}/lib/speedball
%{_datadir}/speedball
%{_datadir}/applications/speedball.desktop
%{_datadir}/icons/hicolor/*/apps/speedball.png
SPEC
    rpmbuild -bb --define "_topdir $work/rpm" speedball.spec
    cp "$work/rpm/RPMS/$arch/speedball-$package_version.$arch.rpm" "$output/$name"
else
    mkdir -p debian "$stage_root/DEBIAN"
    printf 'Source: speedball\nPackage: speedball\nArchitecture: any\n' > debian/control
    dependencies=$(dpkg-shlibdeps -O -e"$stage_root/usr/lib/speedball/speedball" | sed 's/^shlibs:Depends=//')
    cat > "$stage_root/DEBIAN/control" <<CONTROL
Package: speedball
Version: $package_version
Section: games
Priority: optional
Architecture: $arch
Depends: $dependencies
Maintainer: Speedball contributors
Description: Speedball local multiplayer arcade game
 Local shared-screen arcade soccer for two or four players.
CONTROL
    dpkg-deb --root-owner-group -Zgzip -z3 --build "$stage_root" "$output/$name"
fi
