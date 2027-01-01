"""Read standalone, static L3D meshes from the supplied model bundle."""
import math
import struct
import zlib

if __package__:
    from .props import bind_pose, require, span, u32
else:
    from props import bind_pose, require, span, u32


_LIMIT = 16 * 1024 * 1024
_HEADER = 76


def unpack(raw: bytes) -> bytes:
    """Keep skin data beyond the declared mesh size. ZZZ stores the full size."""
    require(4 < len(raw) <= _LIMIT, "model size")
    if raw[:4] != b"L3D0":
        size = u32(raw, 0)
        require(_HEADER <= size <= _LIMIT, "ZZZ output size")
        stream = zlib.decompressobj()
        try:
            raw = stream.decompress(raw[4:], size + 1)
        except zlib.error as exc:
            raise ValueError("Invalid ZZZ stream") from exc
        require(stream.eof and not stream.unused_data and len(raw) == size, "ZZZ size or end")
    require(raw[:4] == b"L3D0" and _HEADER <= u32(raw, 8) <= len(raw), "L3D header")
    return raw


def _mesh(raw):
    data = unpack(raw)
    return memoryview(data)[:u32(data, 8)]


def _array(mesh, at, count, layout):
    item = struct.Struct(layout)
    require(at >= _HEADER, "offset into file header")
    return item.iter_unpack(span(mesh, at, count * item.size))


def _floats(mesh, at, count, layout):
    rows = list(_array(mesh, at, count, layout))
    require(all(math.isfinite(x) for row in rows for x in row), "non-finite model value")
    return rows


def points(raw: bytes) -> list[tuple]:
    """Return extra points in authored coordinates, with Y up."""
    m = _mesh(raw)
    n = u32(m, 64)
    return _floats(m, u32(m, 68), n, "<3f") if n else []


def matrices(raw: bytes) -> list[tuple]:
    """Read the attachment transforms. The last three floats are the position."""
    m = _mesh(raw)
    flags = u32(m, 4)
    if not flags & 0x100000:
        return []
    start = u32(m, 72)
    require(start >= _HEADER, "extra data offset")
    if flags & 0x8000:
        # A variable-length ground footprint precedes the transform table.
        length = u32(m, start + 8)
        require(length >= 12, "footprint size")
        start += length
    size, count, data = struct.unpack("<3I", span(m, start, 12))
    require(size == 12 + count * 48 and data == start + 12, "matrix table")
    return _floats(m, data, count, "<12f")


def parse(raw: bytes) -> list[dict]:
    """Read every primitive, including collision, without filtering or swapping axes."""
    m = _mesh(raw)
    count = u32(m, 12)
    require(0 < count <= 1024, "submesh count")
    parts = []
    # Bound total allocations even if malformed offsets repeatedly alias data.
    remaining = len(m)
    for sub, (offset,) in enumerate(_array(m, u32(m, 16), count, "<I")):
        require(offset >= _HEADER, "submesh offset")
        flags, n, directory, bones, _ = struct.unpack("<5I", span(m, offset, 20))
        require(0 < n <= 4096 - len(parts), "primitive count")
        for i, (p,) in enumerate(_array(m, directory, n, "<I")):
            require(p >= _HEADER, "primitive offset")
            material, _, texture, color, nv, v, nf, f = struct.unpack("<8I", span(m, p, 32))
            require(0 < nv <= 65536 and 0 < nf <= 65536, "primitive counts")
            remaining -= 32 * nv + 6 * nf
            require(remaining >= 0, "overlapping primitive data")
            vertices = _floats(m, v, nv, "<8f")
            faces = list(_array(m, f, nf, "<3H"))
            require(all(max(face) < nv for face in faces), "triangle indices")
            if bones:
                vertices = bind_pose(m, offset, p, vertices)
                require(all(math.isfinite(x) for row in vertices for x in row), "invalid pose")
            parts.append(dict(sub=sub, primitive=i, flags=flags, material=material,
                              texture=texture, color=color, vertices=vertices, faces=faces))
    return parts
