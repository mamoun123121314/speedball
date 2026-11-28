#!/usr/bin/env bash
# Run only in a disposable clean container. Install the exact artifact, then remove it.
set -euo pipefail
[[ $# == 3 && -s $1 ]] || { echo 'Expected an installer, an architecture and a package version.' >&2; exit 2; }
file=$1
arch=$2
version=$3
case $file in
    *.deb)
        [[ $(dpkg-deb -f "$file" Package) == speedball ]]
        [[ $(dpkg-deb -f "$file" Architecture) == "$arch" && $(dpkg --print-architecture) == "$arch" ]]
        [[ $(dpkg-deb -f "$file" Version) == "$version" ]]
        apt-get update -qq
        DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends "$file"
        remove=(apt-get remove -y speedball)
        ;;
    *.rpm)
        [[ $(rpm -qp --queryformat '%{NAME}\n' "$file") == speedball ]]
        [[ $(rpm -qp --queryformat '%{ARCH}\n' "$file") == "$arch" && $(uname -m) == "$arch" ]]
        [[ $(rpm -qp --queryformat '%{VERSION}-%{RELEASE}\n' "$file") == "$version" ]]
        dnf -y --setopt=install_weak_deps=False install "$file"
        remove=(dnf -y remove speedball)
        ;;
    *) echo 'Unknown package type' >&2; exit 2 ;;
esac
cd /tmp
imports=$(ldd /usr/lib/speedball/speedball)
printf '%s\n' "$imports"
if grep -Eq 'not found|/src/|/tmp/|\.conan|lib(SDL|png|spdlog|fmt)' <<< "$imports"; then
    echo 'Unexpected dependency outside the packaged game' >&2
    exit 1
fi
/usr/bin/speedball --check-assets
test -f /usr/share/applications/speedball.desktop
"${remove[@]}"
test ! -e /usr/bin/speedball
test ! -e /usr/share/applications/speedball.desktop
