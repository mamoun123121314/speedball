#!/bin/sh
set -eu

cd "$(dirname "$0")"

if command -v cmake >/dev/null 2>&1; then
    cmake --build --preset dev
elif command -v uvx >/dev/null 2>&1; then
    uvx cmake --build --preset dev
else
    printf '%s\n' 'Install CMake or uvx to build Speedball.' >&2
    exit 1
fi

binary=./build/dev/speedball
if [ "$(uname -s)" = Darwin ]; then
    binary=./build/dev/Speedball.app/Contents/MacOS/Speedball
fi

if ! command -v python3 >/dev/null 2>&1; then
    exec "$binary" "$@"
fi

# A new session lets the game outlive the editor's terminal task.
exec python3 - "$binary" "$@" <<'PY'
from pathlib import Path
import subprocess
import sys
import tempfile

with tempfile.NamedTemporaryFile(prefix='run.', dir='build', delete=False) as output:
    log = Path(output.name)
    process = subprocess.Popen(
        [str(Path(sys.argv[1]).resolve()), *sys.argv[2:]],
        stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.STDOUT,
        start_new_session=True,
    )

try:
    status = process.wait(timeout=2)
except subprocess.TimeoutExpired:
    print(f'Speedball is running (PID {process.pid}). Log: {log}')
else:
    if status != 0:
        sys.stderr.write(log.read_text(errors='replace'))
        print(f'Speedball exited with status {status}. Log: {log}', file=sys.stderr)
        sys.exit(status if status > 0 else 128 - status)
    print(f'Speedball exited successfully. Log: {log}')
PY
