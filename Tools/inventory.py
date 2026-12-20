"""Inspect local asset headers and map dependencies without executing game scripts."""
import argparse
import hashlib
import json
import math
import os
import re
import struct
from collections import Counter
from pathlib import Path

if __package__:
    from . import terrain
else:
    import terrain

FOLDERS = ("Data", "Scripts", "Audio", "Online Maps")
PACKS = {".g3d", ".anm", ".cbn", ".hbn", ".dat", ".sad", ".exc"}
TOOLS = {
    "terrain.py": "Known Data/Landscape/Land1.lnd only",
    "props.py": "Selected Land1 placements, info.dat tables and static G3D/L3D meshes",
}


def directory(stream, size):
    """Scan container boundaries without reading audio, images or animation payloads."""
    stream.seek(8)
    while stream.tell() < size:
        if size - stream.tell() < 36:
            raise ValueError("Incomplete pack header")
        key, length = struct.unpack("<32sI", stream.read(36))
        end = stream.tell() + length
        if end > size:
            raise ValueError("Pack section exceeds file size")
        yield key.partition(b"\0")[0].decode("ascii"), length
        stream.seek(end)


def inspect(root, path):
    rel = path.relative_to(root).as_posix()
    suffix = path.suffix.lower()
    size = path.stat().st_size
    item = dict(path=rel, bytes=size, support="unsupported")
    if rel.lower() == "data/allmeshes.h":
        item["support"] = "mesh labels: props.py"
    elif suffix == ".raw":
        shapes = []
        for channels in (1, 3):
            edge = math.isqrt(size // channels)
            if edge and edge * edge * channels == size:
                shapes.append([edge, edge, channels])
        item.update(square_candidates=shapes)
    elif suffix in PACKS:
        with path.open("rb") as stream:
            header = stream.read(84)
            if header.startswith(b"LiOnHeAd"):
                sections = dict()
                count = 0
                for name, length in directory(stream, size):
                    count += 1
                    if name in ("Creature", "Info", "Body", "MESHES", "Hand", "cameraexc") or name.startswith("LH"):
                        sections[name] = length
                item.update(container="LiOnHeAd", sections=count, selected_sizes=sections)
                if "Creature" in sections and header[8:17] == b"Creature\0":
                    if sections["Creature"] < 236:
                        raise ValueError("Truncated creature header")
                    spec, version = struct.unpack_from("<II", header, 48)
                    stream.seek(56)
                    mesh = stream.read(32).partition(b"\0")[0].decode("ascii")
                    if not re.fullmatch(r"[a-zA-Z0-9_ -]+", mesh):
                        raise ValueError("Invalid base mesh name")
                    item.update(spec=spec, binary=version, mesh=mesh,
                                mesh_found=(root / "Data/CreatureMesh" / (mesh + ".l3d")).is_file(),
                                spec_found=(root / "Data" / f"ctrspec{spec}.txt").is_file())
                if rel.lower() in ("data/allmeshes.g3d", "scripts/info.dat"):
                    item["support"] = "partial: props.py"
            elif suffix == ".anm" and len(header) >= 84:
                item.update(frame_count=struct.unpack_from("<I", header, 56)[0],
                            frame_table=struct.unpack_from("<I", header, 76)[0])
    elif suffix == ".l3d":
        with path.open("rb") as stream:
            item["l3d0"] = stream.read(4) == b"L3D0"
    elif suffix == ".lnd":
        item["sha256"] = hashlib.sha256(path.read_bytes()).hexdigest()
        if rel.lower() == terrain.LAND.as_posix().lower() and item["sha256"] == terrain.LAND_SHA256:
            item["support"] = "geometry and surface weights: terrain.py"
    elif suffix == ".map":
        with path.open("rb") as stream:
            script, land = struct.unpack("<II", stream.read(8))
            if 8 + script + land != size:
                raise ValueError("Unknown MAP layout")
            stream.seek(8 + script)
            item.update(script_bytes=script, terrain_bytes=land,
                        terrain_sha256=hashlib.file_digest(stream, "sha256").hexdigest())
    elif suffix == ".chl":
        with path.open("rb") as stream:
            magic, version = struct.unpack("<4sI", stream.read(8))
            if magic == b"LHVM":
                item["lhvm_version"] = version
    elif re.fullmatch(r"Scripts/(Land[1-5T]|Playgrounds/\w+)\.txt", rel, re.I):
        source = path.read_text("latin1")
        item["commands"] = Counter(re.findall(r"^\s*([A-Z_0-9]+)\s*\(", source, re.M))
        item["landscape_refs"] = re.findall(r'LOAD_LANDSCAPE\("([^"]+)"\)', source)
        if rel.lower() == "scripts/land1.txt":
            item["support"] = "partial: props.py"
    return item


def inventory(root):
    root = root.resolve(strict=True)
    files, errors = [], []

    def failed(error):
        raise error

    for folder in FOLDERS:
        base = root / folder
        if not base.is_dir() or base.is_symlink() or base.is_junction():
            errors.append(dict(path=folder, error="Missing or redirected directory"))
            continue
        for directory_path, dirs, names in os.walk(base, onerror=failed):
            current = Path(directory_path)
            dirs[:] = [d for d in dirs if d.lower() not in ("profiles", "creaturemind", "saves")
                       and not (current / d).is_symlink() and not (current / d).is_junction()]
            for name in names:
                path = current / name
                if path.is_symlink() or (folder == "Online Maps" and path.suffix.lower() not in (".map", ".thm")):
                    continue
                try:
                    files.append(inspect(root, path))
                except (OSError, ValueError, struct.error) as error:
                    errors.append(dict(path=path.relative_to(root).as_posix(), error=str(error)))
    files.sort(key=lambda f: f["path"].casefold())
    counts = Counter(Path(f["path"]).suffix.lower() or "(none)" for f in files)
    return dict(converters=TOOLS, counts=dict(sorted(counts.items())), errors=errors, files=files)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", "--root", type=Path, default=terrain.GAME)
    result = inventory(parser.parse_args().game)
    report = terrain.ROOT / "Saved/Inventory.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"{len(result['files'])} files, {len(result['errors'])} errors. See {report}")
    if result["errors"]:
        raise SystemExit(1)
