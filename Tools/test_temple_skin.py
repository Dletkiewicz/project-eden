"""Verify the standalone and packed texture paths without exporting any assets."""
import struct
import unittest
from zipfile import ZipFile

if __package__:
    from . import props, temple_skin
else:
    import props
    import temple_skin


class SkinFormatTests(unittest.TestCase):
    def test_argb4444_channel_order_and_transparent_rgb(self):
        body = struct.pack("<HH", 0xf18a, 0x02b3) + bytes(256 * 256 * 2 - 4)
        raw = struct.pack("<4I", 0, 256, 256, 91) + body
        pixels = temple_skin.read_16b(raw)
        self.assertEqual(len(pixels), 256 * 256 * 4)
        self.assertEqual(pixels[:8], bytes((17, 136, 170, 255, 34, 187, 51, 0)))

    def test_reject_unsupported_dimensions_and_partial_pixels(self):
        header = struct.pack("<4I", 0, 256, 256, 0)
        raw = header + bytes(256 * 256 * 2)
        for data in (raw[:-1], raw + bytes(1), struct.pack("<II", 0, 512) + raw[8:]):
            with self.assertRaises(ValueError):
                temple_skin.read_16b(data)

    def test_embedded_skin_starts_at_declared_mesh_end(self):
        raw = struct.pack("<4sII", b"L3D0", 0, 76) + bytes(64)
        raw += struct.pack("<IH", 123, 0xaff0) + bytes(256 * 256 * 2 - 2)
        slot, rgba = temple_skin._embedded(raw)
        self.assertEqual(slot, 123)
        self.assertEqual(rgba[:4], bytes((255, 255, 0, 170)))
        for bad in (raw[:-1], raw + bytes(2), bytes(76) + raw[76:]):
            with self.assertRaises(ValueError):
                temple_skin._embedded(bad)

    def test_truncated_footprint_cannot_consume_trailing_skin_bytes(self):
        size = 76 + 132 + 64 * 64 * 2
        raw = bytearray(size + 64)
        struct.pack_into("<I", raw, 8, size - 1)
        struct.pack_into("<I", raw, 72, 76)
        struct.pack_into("<9I", raw, 76, 1, 0, size - 76, 64, 64, 0, 0, 0, 2)
        with self.assertRaises(ValueError):
            temple_skin._footprint(raw)


@unittest.skipUnless((props.PROJECT / "Data.zip").is_file(), "no supplied model bundle")
class LocalSkinTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with ZipFile(props.PROJECT / "Data.zip") as z:
            cls.skins = temple_skin.Skins(z)
            cls.neutral = temple_skin.read_16b(z.read("Data/Citadel/OutsideMeshes/neutral0.16B"))

    def test_first_tower_matches_external_neutral_skin(self):
        tower = self.skins.rgba("tower", self.skins.tower_id)
        self.assertTrue(tower == self.neutral)
        self.assertIs(tower, self.skins.rgba("worship", 1))
        self.assertTrue({0, 255} <= set(tower[3::4]))

    def test_entrance_has_uniform_diffuse_without_uv_image(self):
        door = self.skins.rgba("entrance", 0xffffffff)
        self.assertTrue(door == door[:4] * (256 * 256))
        self.assertEqual(door[3], 255)

    def test_ground_quads_keep_distinct_alignment_and_alpha(self):
        centers = []
        for part in ("tower", "worship"):
            patch = self.skins.footprint(part)
            self.assertEqual(len(patch["rgba"]), 4 * (128 if part == "tower" else 64) ** 2)
            self.assertTrue({0, 255} <= set(patch["rgba"][3::4]))
            self.assertEqual(len(patch["triangles"]), 2)
            corners = {point for tri in patch["triangles"] for point in tri}
            self.assertEqual(len(corners), 4)
            self.assertTrue(all(0 <= u <= 1 and 0 <= v <= 1 for x, z, u, v in corners))
            centers.append(tuple(sum(p[i] for p in corners) / 4 for i in (0, 1)))
        self.assertNotEqual(*centers)
        with self.assertRaises(ValueError):
            self.skins.footprint("altar")

    def test_unknown_roles_and_mismatched_texture_ids_rejected(self):
        for part, slot in (("tower", 1), ("worship", 8), ("entrance", 0),
                           ("site", 0xffffffff), ("unknown", 1)):
            with self.assertRaises(ValueError):
                self.skins.rgba(part, slot)

    def test_global_pages_preserve_bc1_and_bc2_row_order(self):
        for part, slot in (("site", 60), ("altar", 8), ("hunger", 17), ("sleep", 16)):
            rgba = self.skins.rgba(part, slot)
            self.assertEqual(len(rgba), 256 * 256 * 4)
            self.assertIs(rgba, self.skins.rgba(part, slot))
            for x, y in ((0, 0), (3, 5), (4, 17), (117, 204), (255, 255)):
                offset = 4 * (y * 256 + x)
                self.assertEqual(tuple(rgba[offset:offset + 4]),
                                 self.skins.archive.sample(slot, x / 256, y / 256))
