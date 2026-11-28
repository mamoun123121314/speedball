#!/usr/bin/env bash
# Prototype: boot a fresh Windows VM and test a trusted Speedball installer.
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 || ! -f $1 ]]; then
    printf 'Usage: bash %s PATH_TO_SPEEDBALL_INSTALLER.exe [10|11]\n' "$0" >&2
    exit 2
fi
installer=$1
export SPEEDBALL_WINDOWS_VERSION=${2:-11}
case $SPEEDBALL_WINDOWS_VERSION in
    10|11) ;;
    *) printf 'Windows version must be 10 or 11.\n' >&2; exit 2 ;;
esac

if [[ $(uname -s) != Linux || $(uname -m) != x86_64 || ! -c /dev/kvm || ! -c /dev/net/tun ]]; then
    printf 'Requires an x86_64 Linux Docker host with /dev/kvm and /dev/net/tun.\n' >&2
    exit 2
fi
case $(docker info --format '{{.OSType}}/{{.Architecture}}') in
    linux/x86_64|linux/amd64) ;;
    *) printf 'Requires an x86_64 Linux Docker engine on this host.\n' >&2; exit 2 ;;
esac

timeout_seconds=${SPEEDBALL_SMOKE_TIMEOUT:-2700}
if [[ ! $timeout_seconds =~ ^[1-9][0-9]{0,4}$ ]]; then
    printf 'SPEEDBALL_SMOKE_TIMEOUT must be a positive integer in seconds (at most five digits).\n' >&2
    exit 2
fi

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
mkdir -p "$here/../../build"
run=$(mktemp -d "$here/../../build/windows-smoke.XXXXXXXX")
export SPEEDBALL_SMOKE_OEM="$run/oem"
export SPEEDBALL_SMOKE_RESULTS="$run/results"
mkdir "$SPEEDBALL_SMOKE_OEM" "$SPEEDBALL_SMOKE_RESULTS"
cp "$here/oem/"* "$SPEEDBALL_SMOKE_OEM/"
cp -- "$installer" "$SPEEDBALL_SMOKE_OEM/Speedball-setup.exe"
project="speedball-smoke-$(basename "$run" | tr '[:upper:].' '[:lower:]-')"
compose=(docker compose -p "$project" -f "$here/compose.yaml")

cleanup() {
    "${compose[@]}" logs --no-color > "$run/docker.log" 2>&1 || true
    "${compose[@]}" down --volumes
    rm -f -- "$SPEEDBALL_SMOKE_OEM/Speedball-setup.exe"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

printf 'Windows %s smoke logs: %s\n' "$SPEEDBALL_WINDOWS_VERSION" "$run"
"${compose[@]}" up -d

deadline=$((SECONDS + timeout_seconds))
while [[ ! -f $SPEEDBALL_SMOKE_RESULTS/result.txt ]]; do
    if [[ -z $("${compose[@]}" ps --status running --quiet windows) ]]; then
        printf 'The Windows container stopped before reporting a result. Check docker.log.\n' >&2
        exit 1
    fi
    if (( SECONDS >= deadline )); then
        printf 'Timed out waiting for the Windows guest. Check docker.log.\n' >&2
        exit 1
    fi
    sleep 5
done

cat "$SPEEDBALL_SMOKE_RESULTS/speedball-smoke.log"
[[ $(tr -d '\r\n' < "$SPEEDBALL_SMOKE_RESULTS/result.txt") == PASS ]]
