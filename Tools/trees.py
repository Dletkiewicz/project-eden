"""Export the retail Land1 tree meshes and their masked texture atlas."""
import argparse
import csv
import json
import struct
from pathlib import Path

from props import Archive, GAME, PROJECT, TILE, GUTTER, PITCH, require, sections, u32

SIZE = 1024
COLS = SIZE // PITCH


def origin(slot):
    require(0 <= slot < COLS * COLS, "tree atlas overflow")
    return slot % COLS * PITCH + GUTTER, slot // COLS * PITCH + GUTTER


def raster(archive, slots):
    """Uncompressed TGA, top left origin, eight bits of alpha."""
    header = struct.pack("<BBB9xHHBB", 0, 0, 2, SIZE, SIZE, 32, 0x28)
    pixels = bytearray(SIZE * SIZE * 4)
    for texture, slot in slots.items():
        left, top = origin(slot)
        rows = []
        for by in range(TILE // 4):
            blocks = [archive.block(texture, bx, by) for bx in range(TILE // 4)]
            for dy in range(4):
                row = bytearray()
                for block in blocks:
                    for r, g, b, a in block[4*dy:4*dy+4]:
                        row.extend((b, g, r, a))
                rows.append(row[-4*GUTTER:] + row + row[:4*GUTTER])
        for j in range(-GUTTER, TILE + GUTTER):
            pos = ((top + j) * SIZE + left - GUTTER) * 4
            pixels[pos:pos+4*PITCH] = rows[j % TILE]
    return header + pixels


def pick_mask(atlas):
    """Row-major alpha for CPU ray hits, from the same pixels as the tree material."""
    require(len(atlas) == 18 + SIZE * SIZE * 4, "tree atlas size")
    return atlas[21::4]


def convert(root):
    archive = Archive((root / "Data/AllMeshes.g3d").read_bytes())
    info = dict(sections((root / "Scripts/info.dat").read_bytes()))["Info"]
    start = info.index(b"Beech Tree\0")
    require(info.startswith(b"Birch Tree\0", start + 302), "tree layout")
    lines = (root / "Scripts/Land1.txt").read_text("latin1").splitlines()
    types = {int(next(csv.reader([line.partition("(")[2]], skipinitialspace=True))[2])
             for line in lines if line.startswith("CREATE_NEW_TREE(")}
    require(types and min(types) >= 0 and max(types) <= 22, "tree types")
    meshes, slots = [], {}
    for kind in sorted(types):
        index = u32(info, start + 302 * kind + 232)
        vertices, indices = [], []
        for tex, points, faces in archive.parts(index, {0x20000800, 0xe0000800}):
            left, top = origin(slots.setdefault(tex, len(slots)))
            first = len(vertices)
            for x, y, z, u, v, *_ in points:
                require(all(-GUTTER < t*TILE < TILE+GUTTER for t in (u, v)), "tree UV")
                vertices.append([x, z, y, 255, 255, 255, (left+u*TILE)/SIZE, (top+v*TILE)/SIZE])
            for a, b, c in faces:
                indices.extend((first+a, first+c, first+b))
        require(indices and max(v[2] for v in vertices) > 0, f"tree mesh {kind}")
        meshes.append(dict(name=f"Tree_{kind}", height=max(v[2] for v in vertices),
                           vertices=vertices, indices=indices))
    return dict(meshes=meshes, atlasSlots=list(slots)), raster(archive, slots)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    data, atlas = convert(parser.parse_args().game)
    for output, payload in ((PROJECT / "Saved/Trees.tga", atlas),
                            (PROJECT / "Content/Local/TreeAlpha.bin", pick_mask(atlas)),
                            (PROJECT / "Content/Local/Trees.json", json.dumps(data).encode())):
        output.parent.mkdir(parents=True, exist_ok=True)
        temp = output.with_suffix(".tmp")
        temp.write_bytes(payload)
        temp.replace(output)
    print(len(data["meshes"]), "tree meshes,", len(data["atlasSlots"]), "atlas tiles")
