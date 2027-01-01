"""Read citadel skins from the supplied model ZIP. All results are top-down RGBA8."""
import math
import struct
from zipfile import ZipFile

if __package__:
    from . import props, temple_mesh
else:
    import props
    import temple_mesh


_OUTSIDE = "Data/Citadel/OutsideMeshes/"
_SIZE = 256
_TEXELS = _SIZE * _SIZE
_ARCHIVE_PARTS = {"site", "altar", "hunger", "sleep", "grain", "totem", "heal", "food", "palm", "column", "horn", "chakra", "pitFood", "pitWood"}


def _argb4444(raw: bytes, side: int = _SIZE) -> bytes:
    # Keep RGB even for alpha zero. Only cutout primitives use the alpha channel.
    props.require(len(raw) == side * side * 2, "citadel ARGB4444 payload")
    return bytes(((pixel >> shift) & 15) * 17
                 for pixel, in struct.iter_unpack("<H", raw)
                 for shift in (8, 4, 0, 12))


def read_16b(raw: bytes) -> bytes:
    """The fourth header word varies between files and is not a pixel offset."""
    props.require(len(raw) == 16 + 2 * _TEXELS, "citadel 16B length")
    props.require(struct.unpack_from("<3I", raw) == (0, _SIZE, _SIZE), "citadel 16B header")
    return _argb4444(raw[16:])


def _embedded(raw: bytes) -> tuple[int, bytes]:
    # The first tower carries its own skin after the declared L3D section.
    end = props.u32(raw, 8)
    props.require(raw[:4] == b"L3D0" and end >= 76 and
                  len(raw) == end + 4 + 2 * _TEXELS, "citadel embedded skin")
    return props.u32(raw, end), _argb4444(raw[end + 4:])


def _footprint(raw: bytes) -> dict:
    """Keep the original XZ alignment and normalize UVs from texels to 0..1."""
    model = props.span(raw, 0, props.u32(raw, 8))
    off = props.u32(model, 72)
    count, _, length, width, height, _, _, _, faces = struct.unpack(
        "<9I", props.span(model, off, 36))
    props.require(count == 1 and faces == 2 and width == height and width in (64, 128),
                  "citadel footprint format")
    pixel_start = 36 + 48 * faces
    props.require(length == pixel_start + width * height * 2, "citadel footprint length")
    section = props.span(model, off, length)
    triangles = []
    for tri in struct.iter_unpack("<12f", section[36:pixel_start]):
        props.require(all(math.isfinite(x) for x in tri) and
                      all(0 <= x <= width for x in tri[6:]), "citadel footprint mapping")
        triangles.append(tuple((tri[i], tri[i + 1], tri[6 + i] / width, tri[7 + i] / height)
                               for i in (0, 2, 4)))
    # Keep native resolution so bilinear filtering interpolates adjacent source texels.
    return {"rgba": _argb4444(section[pixel_start:], width), "triangles": triangles}


def _texture(archive: props.Archive, texture: int) -> bytes:
    props.require(f"{texture:x}" in archive.pack, "missing citadel atlas page")
    pixels = bytearray(_TEXELS * 4)
    for by in range(_SIZE // 4):
        for bx in range(_SIZE // 4):
            block = archive.block(texture, bx, by)
            for row in range(4):
                dst = ((by * 4 + row) * _SIZE + bx * 4) * 4
                pixels[dst:dst + 16] = bytes(c for p in block[row * 4:row * 4 + 4] for c in p)
    return bytes(pixels)


def _entry(z: ZipFile, path: str, limit: int) -> bytes:
    info = z.getinfo(path)
    props.require(0 < info.file_size <= limit, "citadel ZIP entry size")
    return z.read(info)


class Skins:
    """Resolve local skin IDs separately from global AllMeshes texture IDs."""

    def __init__(self, z: ZipFile, archive: props.Archive | None = None):
        tower = temple_mesh.unpack(_entry(z, _OUTSIDE + "b_first_temple_l3d.zzz", 1 << 20))
        worship = temple_mesh.unpack(_entry(z, _OUTSIDE + "B_WORSHIP_l3d.zzz", 1 << 20))
        self.tower_id, self.tower = _embedded(tower)
        self._footprints = {"tower": _footprint(tower), "worship": _footprint(worship)}
        # Entrance has no texture. Preserve its authored diffuse for inspection;
        # the visible arch is already textured on the tower mesh.
        door = temple_mesh.parse(_entry(z, _OUTSIDE + "Entrance_l3d.zzz", 1 << 20))
        props.require(len(door) == 1 and door[0]["texture"] == 0xffffffff,
                      "citadel entrance material")
        diffuse = door[0]["color"]
        self.entrance = bytes((diffuse >> shift) & 255 for shift in (16, 8, 0, 24)) * _TEXELS
        self.archive = archive if archive is not None else props.Archive(
            _entry(z, "Data/AllMeshes.g3d", 64 << 20))
        self._pages = {}

    def footprint(self, part: str) -> dict:
        props.require(part in self._footprints, "citadel footprint role")
        return self._footprints[part]

    def rgba(self, part: str, texture: int) -> bytes:
        if part == "tower":
            props.require(texture == self.tower_id, "citadel tower skin ID")
            return self.tower
        if part == "worship":
            # The freestanding worship exterior uses a local slot. Its UVs address
            # the same walls and gate as the first tower, unlike global page 1.
            props.require(texture == 1, "citadel worship skin ID")
            return self.tower
        if part == "entrance":
            props.require(texture == 0xffffffff, "citadel entrance skin ID")
            return self.entrance
        props.require(part in _ARCHIVE_PARTS, "citadel mesh role")
        if texture not in self._pages:
            self._pages[texture] = _texture(self.archive, texture)
        return self._pages[texture]
