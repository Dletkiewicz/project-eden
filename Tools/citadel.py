"""Build the Land 1 temple bundle from the user-supplied Data.zip only."""
import argparse
import collections
import math
from pathlib import Path
import struct
from zipfile import ZipFile

if __package__:
    from . import props, temple_mesh, temple_fx
    from .temple_skin import Skins
else:
    import props
    import temple_mesh
    import temple_fx
    from temple_skin import Skins

OUTSIDE = "Data/Citadel/OutsideMeshes/"
ROLES = ("tower", "entrance", "worship", "altar", "hunger", "sleep", "towerGround", "worshipGround",
         "heal", "food", "palm", "column", "horn", "chakra", "grain", "pitFood", "pitWood")
MAGIC = b"EDCT0004"
LAYERS = ("beam", "sprites", "mana", "volume", "ring")
PIXELS = 256 * 256
# Align the wall's altar-to-gate axis with the west approach in the Eden scene.
YAW = math.radians(115)


def orient(v, yaw=YAW):
    x, y, z = v
    c, s = math.cos(yaw), math.sin(yaw)
    return (c*x + s*z, s*x - c*z, y)


def ground(skin):
    # Tessellate before projecting the authored ground stamps onto the island.
    vertices, faces = [], []
    for tri in skin["triangles"]:
        a = len(vertices)
        vertices.extend((x, 0., z, u, v, 0., 1., 0.) for x, z, u, v in tri)
        # Footprint corners are stored clockwise, unlike the exterior triangles.
        faces.append((a, a+2, a+1))
    for _ in range(5):
        faces = props.refine(vertices, faces)
    return dict(vertices=vertices, faces=faces, material=9)


def packed_mesh(archive, index):
    buf = archive.table
    start = props.u32(buf, 8 + index * 4)
    return bytes(props.span(buf, start, props.u32(buf, start + 8)))


def convert(z):
    skins = Skins(z)
    # These are the base campaign's indices. Expansion mesh numbering differs.
    names = z.read("Data/AllMeshes.h").decode("latin1")
    for name, slot in (("I_HEAL", 310), ("S_HORN_OF_PLENTY", 534),
                       ("S_HEAL_MESH", 532), ("S_GRAIN_PILE", 533)):
        props.require(any(line.split()[:3] == ["MSH_" + name, "=", f"{slot},"]
                          for line in names.splitlines()), "cast mesh slot")

    for index, name in [(225, "B_GRAIN"), (228, "B_NORS_STORAGE_PIT"),
                        *((230 + i, f"B_WOOD_{i:02d}") for i in range(5))]:
        props.require(any(line.split()[:3] == ["MSH_" + name, "=", f"{index},"]
                          for line in names.splitlines()), "stock mesh slot")

    def exterior(name):
        entry = z.getinfo(OUTSIDE + name + "_l3d.zzz")
        props.require(0 < entry.file_size <= 1024 * 1024, "exterior size")
        return z.read(entry)

    tower = exterior("b_first_temple")
    court = exterior("B_WORSHIP")
    mounts = temple_mesh.matrices(court)
    props.require(len(mounts) == 16, "worship sockets")
    anchors = [orient(m[9:]) for m in mounts]
    anchors.append(orient(temple_mesh.matrices(tower)[15][9:]))
    palm = packed_mesh(skins.archive, 203)
    # The palm faces +Z in the source and +X after conversion. The two sets
    # of mounts are relative to different parents (citadel, Norse centre).
    anchors.append(orient(temple_mesh.matrices(palm)[0][9:], math.pi / 2))
    agora = temple_mesh.matrices(packed_mesh(skins.archive, 179))
    for matrix, angle in ((mounts[12], YAW), (mounts[13], YAW), (agora[0], 0), (agora[2], 0)):
        anchors.extend((orient(matrix[9:], angle), orient(matrix[6:9], angle)))
    dance = z.getinfo("Data/Textures/DanceLightRed.raw")
    props.require(dance.file_size == 6 * 6 * 3, "dance light dimensions")
    red = z.read(dance)[42:45]
    props.require(all(math.isfinite(x) and abs(x) < 80 for p in anchors for x in p), "mount bounds")

    pages = {}
    groups = collections.defaultdict(lambda: ([], []))

    def append(role, prim, pixels, mount=None):
        if prim["material"] not in (4, 9):
            solid = bytearray(pixels)
            solid[3::4] = b"\xff" * PIXELS
            pixels = bytes(solid)
        props.require(len(pixels) in (4 * 64**2, 4 * 128**2, 4 * PIXELS), "skin size")
        page = 0 if role == "entrance" else pages.setdefault(pixels, len(pages))
        vertices, indices = groups[(role, page)]
        start = len(vertices)
        angle = math.pi / 2 if role in ("hunger", "sleep", "heal", "food", "palm", "column", "horn", "grain", "chakra") else YAW
        # Pit and contents use the island prop axes X,Z,Y. Apply the same
        # rotation to normals, but only translate positions by the socket.
        def transform(a, b, c, position):
            if mount is None:
                return orient((a, b, c), angle)
            return tuple(a * mount[k] + b * mount[k+3] + c * mount[k+6] +
                         (mount[k+9] if position else 0.) for k in (0, 2, 1))

        for x, y, z, u, v, nx, ny, nz in prim["vertices"]:
            point = transform(x, y, z, True)
            if role == "horn":
                point = (point[0], point[1]+.65, point[2]-1.42)
            if role == "chakra":
                point = (point[0]*.01, point[1]*.01, (point[2]-2.)*.01)
            if role in ("heal", "food"):
                # Centre the actual fruit, leaving its stem above it.
                point = (*point[:2], point[2] - (1.28 if role == "heal" else 1.4))
            normal = transform(nx, ny, nz, False)
            props.require(max(map(abs, point)) < (801 if role == "column" else 100) and max(abs(u), abs(v)) <= 16, "vertex bounds")
            vertices.append((*point, u, v, *normal))
        for a, b, c in prim["faces"]:
            # Stock swaps the source Y/Z axes. Its reflection already reverses winding.
            order = (a, b, c) if mount is not None else (a, c, b)
            indices.extend(start + i for i in order)

    for role, raw in (("tower", tower), ("entrance", exterior("Entrance")), ("worship", court),
                      ("altar", packed_mesh(skins.archive, 101)),
                      ("hunger", packed_mesh(skins.archive, 96)),
                      ("sleep", packed_mesh(skins.archive, 97)),
                      ("heal", packed_mesh(skins.archive, 310)),
                      ("food", packed_mesh(skins.archive, 307)),
                      ("palm", palm), ("column", packed_mesh(skins.archive, 530)),
                      ("horn", packed_mesh(skins.archive, 534)),
                      ("chakra", packed_mesh(skins.archive, 532)),
                      ("grain", packed_mesh(skins.archive, 533))):
        for p in temple_mesh.parse(raw):
            # Neither the physical hull nor the timber construction scaffold is visible.
            if p["flags"] == 0x2800 or (role == "tower" and p["flags"] == 0xe0000810):
                continue
            props.require(p["flags"] in (0xe0000800, 0xe0000801), "unexpected render layer")
            # Entrance is a separate picking volume. Its visible arch belongs to the tower.
            append(role, p, skins.rgba(role, p["texture"]))
    pit = temple_mesh.matrices(packed_mesh(skins.archive, 228))
    other = temple_mesh.matrices(packed_mesh(skins.archive, 222))
    props.require(len(pit) >= 6 and pit[:6] == other[:6], "Land 1 storage sockets")
    for slot, index in enumerate((230, 231, 232, 233, 234, 225)):
        role = "pitWood" if slot < 5 else "pitFood"
        for p in temple_mesh.parse(packed_mesh(skins.archive, index)):
            if p["flags"] == 0x2800:
                continue
            props.require(p["flags"] == 0xe0000800, "unexpected stock layer")
            append(role, p, skins.rgba(role, p["texture"]), pit[slot])
    for role in ("tower", "worship"):
        stamp = skins.footprint(role)
        append(role + "Ground", ground(stamp), stamp["rgba"])
    props.require(set(k for k, _ in groups) == set(ROLES), "incomplete citadel")
    props.require(0 < len(pages) <= 20 and len(groups) <= 32, "bundle size")
    out = bytearray(struct.pack("<8sII", MAGIC, len(pages), len(groups)))
    for point in anchors:
        out.extend(struct.pack("<3f", *point))
    for pixel in pages:
        out.extend(struct.pack("<I", math.isqrt(len(pixel) // 4)))
        out.extend(pixel)
    out.extend(red)
    out.extend(struct.pack("<20f", *temple_fx.settings(z)))
    out.extend(struct.pack("<16f", *temple_fx.cast_settings(z)))
    layers = temple_fx.pages(z)
    for name in LAYERS:
        side, rgba = layers[name]
        props.require(side == (64 if name == "ring" else 256) and len(rgba) == 4 * side**2,
                      "invalid spell layer")
        out.extend(rgba)
    counts = collections.Counter()
    for (role, page), (vertices, indices) in groups.items():
        props.require(0 < len(vertices) <= 65536 and 0 < len(indices) <= 196608, "section size")
        out.extend(struct.pack("<4I", ROLES.index(role), page, len(vertices), len(indices)))
        for v in vertices:
            out.extend(struct.pack("<8f", *v))
        out.extend(struct.pack(f"<{len(indices)}I", *indices))
        counts[role] += len(indices) // 3
    return bytes(out), dict(counts)


def build(source, target):
    with ZipFile(source) as z:
        data, counts = convert(z)
    target.parent.mkdir(parents=True, exist_ok=True)
    temp = target.with_suffix(".tmp")
    temp.write_bytes(data)
    temp.replace(target)
    return counts


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=props.PROJECT / "Data.zip")
    source = parser.parse_args().source
    print("EDEN_CITADEL_IMPORT", build(source, props.PROJECT / "Content/Local/Citadel.bin"))
