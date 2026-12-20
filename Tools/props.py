"""Convert selected Land1 static meshes and vegetation anchors into local data."""
import argparse
import csv
import json
import math
import re
import struct
from collections import Counter
from functools import lru_cache
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
GAME = Path("C:/Games/Black and White Complete Collection")
ATLAS_SIZE = 2048
TILE = 256
GUTTER = 32
PITCH = TILE + GUTTER * 2
COLS = ATLAS_SIZE // PITCH


def require(condition, label):
    if not condition:
        raise ValueError(f"Unsupported or corrupt data: {label}")


def span(buf, offset, length):
    require(0 <= offset <= offset + length <= len(buf), "section bounds")
    return buf[offset:offset + length]


def u32(buf, offset):
    return int.from_bytes(span(buf, offset, 4), "little")


def sections(buf):
    require(bytes(buf[:8]) == b"LiOnHeAd", "pack signature")
    pos = 8
    while pos < len(buf):
        key = bytes(span(buf, pos, 32)).split(b"\0")[0].decode("ascii")
        length = u32(buf, pos + 32)
        yield key, span(buf, pos + 36, length)
        pos += 36 + length


def rgb565(code):
    r, g, b = code >> 11, (code >> 5) & 63, code & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)


def mix(first, second, n, d):
    return tuple((a * (d - n) + b * n) // d for a, b in zip(first, second))


def decode_block(data, dxt3):
    """Return sixteen RGBA texels of BC1 or BC2, raster order."""
    alpha = int.from_bytes(data[:8], "little") if dxt3 else None
    a, b, indices = struct.unpack("<HHI", data[-8:])
    first, second = rgb565(a), rgb565(b)
    if dxt3 or a > b:
        palette = (first, second, mix(first, second, 1, 3), mix(first, second, 2, 3))
    else:
        palette = (first, second, mix(first, second, 1, 2), None)
    pixels = []
    for i in range(16):
        color = palette[indices >> (2 * i) & 3]
        opacity = (alpha >> (4 * i) & 15) * 17 if dxt3 else 255
        pixels.append((*color, opacity) if color else (0, 0, 0, 0))
    return pixels


class Archive:
    def __init__(self, data):
        self.slots = {}
        self.pack = dict(sections(memoryview(data)))
        self.table = self.pack["MESHES"]
        require(bytes(self.table[:4]) == b"MKJC" and u32(self.table, 4) == 626,
                "mesh directory")

    def parts(self, index, flags):
        require(0 <= index < 626, "mesh index")
        start = u32(self.table, 8 + index * 4)
        mesh = span(self.table, start, u32(self.table, start + 8))
        require(bytes(mesh[:4]) == b"L3D0", "mesh signature")
        for offset, in struct.iter_unpack("<I", span(mesh, u32(mesh, 16), 4 * u32(mesh, 12))):
            if u32(mesh, offset) not in flags:
                continue
            require(u32(mesh, offset + 12) == 0, "skinned mesh")
            directory = span(mesh, u32(mesh, offset + 8), 4 * u32(mesh, offset + 4))
            for p, in struct.iter_unpack("<I", directory):
                nv, v, nf, f = struct.unpack("<4I", span(mesh, p + 16, 16))
                require(0 < nv <= 65536 and 0 < nf <= 65536, "primitive counts")
                vertices = list(struct.iter_unpack("<8f", span(mesh, v, nv * 32)))
                faces = list(struct.iter_unpack("<3H", span(mesh, f, nf * 6)))
                require(all(max(t) < nv for t in faces), "triangle indices")
                require(all(math.isfinite(x) for vertex in vertices for x in vertex), "NaN")
                yield u32(mesh, p + 8), vertices, faces

    @lru_cache(maxsize=16384)
    def block(self, texture, x, y):
        atlas = self.pack[f"{texture:x}"]
        require(u32(atlas, 4) == texture and u32(atlas, 24) == u32(atlas, 28) == 256,
                "high resolution atlas")
        fourcc = bytes(atlas[96:100])
        require(fourcc in (b"DXT1", b"DXT3"), "texture encoding")
        size = 8 if fourcc == b"DXT1" else 16
        return decode_block(span(atlas, 140 + (x + 64 * y) * size, size), size == 16)

    def sample(self, texture, u, v):
        x, y = math.floor(u * 256) % 256, math.floor(v * 256) % 256
        return self.block(texture, x // 4, y // 4)[x % 4 + 4 * (y % 4)]

    def origin(self, texture):
        slot = self.slots.setdefault(texture, len(self.slots))
        require(slot < COLS * COLS, "atlas overflow")
        return (slot % COLS * PITCH + GUTTER, slot // COLS * PITCH + GUTTER)

    def write_atlas(self, path):
        # TGA true-color, uncompressed BGR triples, first row at the top.
        header = struct.pack("<BBB9xHHBB", 0, 0, 2, ATLAS_SIZE, ATLAS_SIZE, 24, 0x20)
        pixels = bytearray(ATLAS_SIZE * ATLAS_SIZE * 3)
        for texture in self.slots:
            x, y = self.origin(texture)
            rows = []
            for by in range(TILE // 4):
                blocks = [self.block(texture, bx, by) for bx in range(TILE // 4)]
                for dy in range(4):
                    row = bytearray()
                    for block in blocks:
                        for r, g, b, _ in block[4*dy:4*dy+4]:
                            row.extend((b, g, r))
                    rows.append(row[-3*GUTTER:] + row + row[:3*GUTTER])
            # Keep interpolation continuous where authored UVs cross a tile edge.
            for j in range(-GUTTER, TILE + GUTTER):
                pos = ((y + j) * ATLAS_SIZE + x - GUTTER) * 3
                pixels[pos:pos+3*PITCH] = rows[j % TILE]
        path.parent.mkdir(parents=True, exist_ok=True)
        temp = path.with_suffix(".tmp")
        temp.write_bytes(header + pixels)
        temp.replace(path)

    def export(self, index, name):
        # Bake filtered atlas colors to a refined, UV-seam-aware vertex grid.
        vertices, indices = [], []
        levels = 2 if name.startswith("MSH_B_") or "PILAR" in name else 0
        for tex, points, faces in self.parts(index, {0xe0000800}):
            left, top = self.origin(tex)
            first = len(vertices)
            for _ in range(levels):
                faces = refine(points, faces)
            for x, y, z, u, v, *_ in points:
                samples = [self.sample(tex, u + i / 128, v + j / 128)
                           for i in (-1, 0, 1) for j in (-1, 0, 1)]
                valid = [s for s in samples if s[3] >= 100]
                color = [round(sum(ch) / len(ch)) for ch in zip(*valid)][:3]
                require(all(-GUTTER < t * TILE < TILE + GUTTER for t in (u, v)), "UV bounds")
                vertices.append([round(x, 5), round(z, 5), round(y, 5),
                                 *(color or [112, 90, 61]),
                                 round((left + u * TILE) / ATLAS_SIZE, 9),
                                 round((top + v * TILE) / ATLAS_SIZE, 9)])
            # Swapping Y/Z reflects the space. Preserve outward cross products.
            for a, b, c in faces:
                indices.extend((first + a, first + c, first + b))
        require(indices, f"no static geometry for {name}")
        if name.startswith("MSH_B_") and not name.endswith("_STATUE"):
            add_foundations(vertices, indices)
        return {"name": name, "vertices": vertices, "indices": indices}


def add_foundations(vertices, indices):
    """Extend bottom wall edges below the pivot to meet sloping ground."""
    for i in range(0, len(indices), 3):
        a, b, c = indices[i:i+3]
        for u, v, w in ((a, b, c), (b, c, a), (c, a, b)):
            p, q = vertices[u], vertices[v]
            if max(p[2], q[2]) >= 0.06 or vertices[w][2] <= 0.06:
                continue
            if math.dist(p[:2], q[:2]) < 0.01:
                continue
            base = len(vertices)
            vertices.extend(([*p[:3], 99, 86, 73], [*q[:3], 99, 86, 73],
                             [*p[:2], -2.5, 65, 57, 48], [*q[:2], -2.5, 65, 57, 48]))
            indices.extend((base + 1, base, base + 2, base + 1, base + 2, base + 3))


def refine(points, faces):
    edges = {}

    def half(a, b):
        edge = min(a, b), max(a, b)
        if edge not in edges:
            edges[edge] = len(points)
            points.append(tuple((p + q) * 0.5 for p, q in zip(points[a], points[b])))
        return edges[edge]

    result = []
    for a, b, c in faces:
        m, n, p = half(a, b), half(b, c), half(c, a)
        result.extend(((a, m, p), (m, b, n), (p, n, c), (m, n, p)))
    return result


def convert(root, atlas_path=None):
    archive = Archive((root / "Data/AllMeshes.g3d").read_bytes())
    header = (root / "Data/AllMeshes.h").read_text("latin1")
    names = {int(i): n for n, i in re.findall(r"(MSH_\w+)\s*=\s*(\d+),", header)}
    info = dict(sections((root / "Scripts/info.dat").read_bytes()))["Info"]
    # Anchors are relative to the record's name field in this retail release.
    mobile = info.index(b"Short Celtic Fence\0")
    trees_start = info.index(b"Beech Tree\0")
    require(info.startswith(b"Tall Celtic Fence\0", mobile + 284), "mobile layout")
    require(info.startswith(b"Birch Tree\0", trees_start + 302), "tree layout")
    slots = ("A", "B", "C", "D", "E", "F", "TOTEM", "STORAGE_PIT", "CRECHE",
             "WORKSHOP", "WONDER", "GRAVEYARD", "TOWN_CENTRE")
    scene = {"meshes": [], "instances": [], "trees": [], "treeTypes": []}
    lookup, heights, exported, skipped = {}, {}, Counter(), Counter()
    script = (root / "Scripts/Land1.txt").read_text("latin1")
    for line in script.splitlines():
        op, _, args = line.partition("(")
        if not op.startswith("CREATE_"):
            continue
        row = next(csv.reader([args.removesuffix(")")], skipinitialspace=True))
        if op in ("CREATE_ABODE", "CREATE_TOWN_CENTRE"):
            _, position, key, angle, scale, *_ = row
            tribe, slot = key.split("_ABODE_")
            anchor = info.index((tribe.title() + " Hut\0").encode("ascii"))
            index = u32(info, anchor + 440 * slots.index(slot) + 324)
            yaw, size = float(angle) / 1000, float(scale) / 1000
        elif op == "CREATE_NEW_FEATURE":
            position, key, angle, scale, _ = row
            index = u32(info, info.index(key.encode("ascii") + b"\0") + 264)
            yaw, size = float(angle) / 1000, float(scale) / 1000
        elif op == "CREATE_MOBILE_STATIC":
            position, kind, _, _, angle, _, scale = row
            if int(kind) in (0, 1):
                skipped["alpha fences"] += 1
                continue
            require(2 <= int(kind) <= 60, "mobile type")
            index = u32(info, mobile + 284 * int(kind) + 264)
            yaw, size = float(angle), float(scale)
        elif op == "CREATE_NEW_TREE":
            _, position, kind, _, angle, scale, _ = row
            kind = int(kind)
            require(0 <= kind <= 22, "tree type")
            if kind not in heights:
                index = u32(info, trees_start + 302 * kind + 232)
                parts = archive.parts(index, {0x20000800, 0xe0000800})
                heights[kind] = max(v[1] for _, vs, _ in parts for v in vs)
            yaw, size = float(angle), float(scale) * heights[kind] / 10
        else:
            skipped[op] += 1
            continue
        x, y = map(float, position.split(","))
        require(all(math.isfinite(n) for n in (x, y, yaw, size)) and size > 0, op)
        placement = [x, y, round(math.degrees(yaw), 5), round(size, 6)]
        if op == "CREATE_NEW_TREE":
            scene["trees"].append(placement)
            scene["treeTypes"].append(kind)
        else:
            if index not in lookup:
                lookup[index] = len(scene["meshes"])
                scene["meshes"].append(archive.export(index, names[index]))
            scene["instances"].append([lookup[index], *placement])
        exported[op] += 1
    if atlas_path:
        archive.write_atlas(atlas_path)
    report = {"exported": exported, "skipped": skipped, "meshes": len(lookup),
              "atlasSlots": list(archive.slots),
              "uniqueTriangles": sum(len(m["indices"]) // 3 for m in scene["meshes"])}
    return scene, report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", "--root", dest="root", type=Path, default=GAME)
    scene, report = convert(parser.parse_args().root, PROJECT / "Saved/Buildings.tga")
    target = PROJECT / "Content/Local/Props.json"
    target.parent.mkdir(parents=True, exist_ok=True)
    temp = target.with_suffix(".tmp")
    temp.write_text(json.dumps(scene, separators=(",", ":"), allow_nan=False), "utf-8")
    temp.replace(target)
    report_path = PROJECT / "Saved/PropsReport.json"
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2), "utf-8")
    print(report)
