"""Exercise the bundle consumed by FCitadelModel without storing test assets."""
import struct
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

if __package__:
    from . import citadel, props
else:
    import citadel
    import props


class CitadelBundleTests(unittest.TestCase):
    def test_incomplete_archive_preserves_previous_import(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "incomplete.zip"
            target = Path(directory) / "Citadel.bin"
            target.write_bytes(b"previous")
            with ZipFile(source, "w"):
                pass
            with self.assertRaises(KeyError):
                citadel.build(source, target)
            self.assertEqual(target.read_bytes(), b"previous")
            self.assertFalse(target.with_suffix(".tmp").exists())

    @unittest.skipUnless((props.PROJECT / "Data.zip").is_file(), "no supplied model bundle")
    def test_complete_land1_bundle(self):
        with ZipFile(props.PROJECT / "Data.zip") as z:
            data, counts = citadel.convert(z)
        self.assertEqual(counts, dict(tower=1466, entrance=50, worship=91, altar=154,
                                      hunger=18, sleep=18, towerGround=2048, worshipGround=2048,
                                      heal=30, food=60, palm=36, column=6, horn=48, chakra=512, grain=50,
                                      pitFood=157, pitWood=90))
        magic, pages, sections = struct.unpack_from("<8sII", data)
        self.assertEqual((magic, pages, sections), (b"EDCT0004", 17, 22))
        self.assertAlmostEqual(struct.unpack_from("<f", data, 16 + 12 * 8)[0], -28.198, places=2)
        forward, _, height = struct.unpack_from("<3f", data, 16 + 17 * 12)
        self.assertAlmostEqual(forward, 1.271, places=3)
        self.assertAlmostEqual(height, 2.525, places=3)
        offset = 16 + 26 * 12
        sizes = []
        for _ in range(pages):
            side, = struct.unpack_from("<I", data, offset)
            sizes.append(side)
            offset += 4 + 4 * side**2
        self.assertCountEqual(sizes, [64, 128] + [256] * 15)
        self.assertEqual(data[offset:offset+3], bytes([254, 47, 30]))
        offset += 3
        values = struct.unpack_from("<20f", data, offset)
        self.assertEqual([round(x, 3) for x in values],
                         [.9, .13, .7, .2, 1.5, .6, 49, 99, 3, 24, 15, 15, .5, 95, .3, 3, -4, 200, 3, 4])
        offset += 80
        casting = struct.unpack_from("<16f", data, offset)
        self.assertEqual([round(x, 4) for x in casting],
                         [4, 10, 1.0726, 15, 20, 36, .6, 1.6, 1.5, 3, 100.46, .6, 1.3854, 5, 1.5, .6])
        offset += 64
        for side in (256, 256, 256, 256, 64):
            size = side * side * 4
            self.assertGreater(max(data[offset+3:offset+size:4]), 0)
            offset += size
        for _ in range(sections):
            role, page, nv, ni = struct.unpack_from("<4I", data, offset)
            self.assertLess(page, pages)
            self.assertEqual(ni % 3, 0)
            offset += 16
            vertices = list(struct.iter_unpack("<8f", data[offset:offset+32*nv]))
            offset += 32 * nv
            indices = struct.unpack_from(f"<{ni}I", data, offset)
            offset += 4 * ni
            self.assertLess(max(indices), nv)
            if citadel.ROLES[role] == "pitFood":
                self.assertGreater(min(v[0] for v in vertices), 0)
                for i in range(0, ni, 3):
                    a, b, c = (vertices[j] for j in indices[i:i+3])
                    self.assertLess((b[0]-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(b[1]-a[1]), 0)
                self.assertGreater(max(v[1] for v in vertices) - min(v[1] for v in vertices), 20)
            if citadel.ROLES[role] == "pitWood":
                self.assertLess(max(v[0] for v in vertices), 0)
            if citadel.ROLES[role].endswith("Ground"):
                # The engine uses clockwise front faces as seen from above.
                for i in range(0, ni, 3):
                    a, b, c = (vertices[j] for j in indices[i:i+3])
                    self.assertLess((b[0]-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(b[1]-a[1]), 0)
        self.assertEqual(offset, len(data))
