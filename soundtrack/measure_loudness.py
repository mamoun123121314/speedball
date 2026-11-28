#!/usr/bin/env python3
"""Measure the gameplay MP3s without modifying them (requires FFmpeg)."""

from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess


def measure(track):
    result = subprocess.run(
        ["ffmpeg", "-hide_banner", "-nostdin", "-nostats", "-i", str(track),
         "-map", "0:a:0", "-af", "ebur128=peak=true:framelog=verbose", "-f", "null", "-"],
        capture_output=True, text=True, check=True,
    )
    summary = result.stderr.rsplit("Summary:", 1)[-1]
    integrated = re.search(r"\bI:\s*(-?[0-9.]+) LUFS", summary)
    peak = re.search(r"\bPeak:\s*(-?[0-9.]+) dBFS", summary)
    if integrated is None or peak is None:
        raise ValueError(f"No usable loudness measurements for {track}")
    return {"lufs": float(integrated[1]), "true_peak_db": float(peak[1])}


def main():
    root = Path(__file__).resolve().parent
    music = root / "music"
    tracks = sorted(p for p in music.rglob("*") if p.is_file() and p.suffix.lower() == ".mp3")
    if not tracks:
        raise SystemExit(f"No MP3s in {music}")
    with ThreadPoolExecutor(max_workers=4) as pool:
        measurements = {p.relative_to(music).as_posix(): measured for p, measured in zip(tracks, pool.map(measure, tracks))}
    output = root / "loudness.json"
    output.write_text(json.dumps(measurements, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Measured {len(measurements)} tracks: {output}")


if __name__ == "__main__":
    main()
