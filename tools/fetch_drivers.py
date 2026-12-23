#!/usr/bin/env python3
"""Download the GPU driver packages listed in os/android/drivers.lock.json.

Every download is checked against its pinned SHA-256; a mismatch stops the
build. Packages go to os/android/app/src/main/assets/drivers/ so the APK
packager picks them up like the committed ones.

  python3 tools/fetch_drivers.py                 # fetch the drivers the APK uses
  python3 tools/fetch_drivers.py --all --report report.md
                                                 # also the inspect-only ones,
                                                 # and list every member's hash
"""
import argparse
import hashlib
import io
import json
import sys
import time
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOCK = ROOT / "os/android/drivers.lock.json"
DEST = ROOT / "os/android/app/src/main/assets/drivers"


def download(url: str) -> bytes:
    last = None
    for attempt in range(4):
        try:
            request = urllib.request.Request(url, headers={"User-Agent": "Liberty4Ever-CI"})
            with urllib.request.urlopen(request, timeout=120) as response:
                return response.read()
        except Exception as error:  # network hiccups: retry with a pause
            last = error
            time.sleep(5 * (attempt + 1))
    raise SystemExit(f"download failed: {url}: {last}")


def report_zip(entry: dict, data: bytes) -> str:
    lines = [f"## {entry['id']}  ({entry['file']})", "", f"zip sha256: `{entry['sha256']}`  size: {len(data)}", ""]
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        lines.append("| member | size | sha256 |")
        lines.append("|---|---|---|")
        meta = None
        for info in archive.infolist():
            if info.is_dir():
                continue
            body = archive.read(info)
            lines.append(f"| {info.filename} | {len(body)} | `{hashlib.sha256(body).hexdigest()}` |")
            if info.filename.endswith("meta.json"):
                meta = body.decode("utf-8", "replace")
        if meta:
            lines += ["", "meta.json:", "```json", meta.strip(), "```"]
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--all", action="store_true", help="include inspect-only packages")
    parser.add_argument("--report", type=Path, help="write a Markdown list of every member hash")
    args = parser.parse_args()

    lock = json.loads(LOCK.read_text())
    DEST.mkdir(parents=True, exist_ok=True)
    report = ["# GPU driver packages", ""]
    for entry in lock["drivers"]:
        if entry.get("inspect_only") and not args.all:
            continue
        target = DEST / entry["file"]
        if target.exists() and hashlib.sha256(target.read_bytes()).hexdigest() == entry["sha256"]:
            data = target.read_bytes()
            print(f"cached   {entry['file']}")
        else:
            data = download(entry["url"])
            digest = hashlib.sha256(data).hexdigest()
            if digest != entry["sha256"]:
                print(f"SHA-256 mismatch for {entry['file']}: got {digest}, pinned {entry['sha256']}", file=sys.stderr)
                return 1
            if not entry.get("inspect_only"):
                target.write_bytes(data)
            print(f"fetched  {entry['file']}  {len(data)} bytes  sha256 ok")
        report.append(report_zip(entry, data))
    if args.report:
        args.report.write_text("\n".join(report))
        print(f"report written to {args.report}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
