#!/usr/bin/env python3
"""Package only the explicit user-facing mod files from this checkout."""
import argparse
import hashlib
from pathlib import Path
import tomllib
import zipfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--toolchain", required=True, choices=("gnu", "msvc"))
args = parser.parse_args()
mod = ROOT / "mods" / "trackir"
version = tomllib.loads((mod / "mod.toml").read_text(encoding="utf-8"))["version"]
dll = mod / "dt_trackir.dll"
if not dll.is_file() or dll.stat().st_size == 0:
    parser.error("Build dt_trackir.dll from this checkout first.")
out = ROOT / "dist"
out.mkdir(exist_ok=True)
archive = out / f"DirtTown_TrackIR_v{version}_{args.toolchain}.zip"
files = [(dll, "mods/trackir/dt_trackir.dll"), (mod / "mod.toml", "mods/trackir/mod.toml"), (ROOT / "README.md", "README.md")]
files += [(f, "LICENSES/" + f.name) for f in sorted((ROOT / "licenses").glob("*.txt"))]
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for path, name in files:
        z.write(path, name)
checksum = hashlib.sha256(archive.read_bytes()).hexdigest()
archive.with_suffix(".zip.sha256").write_text(f"{checksum}  {archive.name}\n", encoding="ascii")
print(archive)
print(checksum)
