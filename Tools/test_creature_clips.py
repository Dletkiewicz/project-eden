"""Verify the timing metadata of cow motions in the supplied archive."""
from hashlib import sha256
from pathlib import Path
import struct
import unittest
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[1]


class CowClips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = ROOT / "Data.zip"
        if not source.is_file():
            raise unittest.SkipTest("No local Data.zip")
        # Restrict the checks to the known CBN and animation specification.
        with ZipFile(source) as archive:
            parts = []
            for name, size, digest in (
                ("Data/CTR/Bcow.CBN", 2075456, "c25b140276c845b5d60e809e30b327d8ced4a33e7a1a0e40732a4ce0be8c3bc4"),
                ("Data/ctrspec27.txt", 2525, "cf9a0e3cf4eda10c05c995feaf4d4a24462b48f51e9c73aece1c255626b1b12d"),
            ):
                if name not in archive.namelist() or archive.getinfo(name).file_size != size:
                    raise unittest.SkipTest("Different cow animation set")
                part = archive.read(name)
                if sha256(part).hexdigest() != digest:
                    raise unittest.SkipTest("Different cow animation revision")
                parts.append(part)
        cls.archive, spec = parts
        cls.data = memoryview(cls.archive)[44:]
        cls.lines = spec.decode("ascii").splitlines()
        cls.names = [line for line in cls.lines[1:-1] if line and not line.startswith("=")]
        cls.offsets = struct.unpack_from(f"<{len(cls.names) + 1}I", cls.data, 236)

    def test_base_directory_and_extents(self):
        self.assertEqual(self.archive[:16], b"LiOnHeAdCreature")
        self.assertEqual(struct.unpack_from("<I", self.archive, 40)[0], len(self.data))
        self.assertEqual(struct.unpack_from("<II", self.data, 4), (int(self.lines[0]), 6))
        self.assertEqual(self.lines[-1], "E")
        self.assertEqual(len(self.names), 232)
        starts = [p for p in self.offsets if p]
        self.assertEqual(starts[0], 236 + 4 * len(self.offsets))
        self.assertLess(starts[-1], len(self.data))
        self.assertEqual(len(starts) - 1, 178)
        for start, end in zip(starts, starts[1:]):
            with self.subTest(offset=start):
                frames, bones, rotations, translations = struct.unpack_from("<4I", self.data, start + 28)
                self.assertEqual(bones, 48)
                self.assertGreater(frames, 0)
                self.assertEqual(end - start, 44 + (4 + 12 * frames) * (rotations + translations))

    def test_cow_interaction_timings(self):
        # Index, spec entry, milliseconds, number of sampled poses.
        for index, name, duration, poses in (
            (81, "Nfront_right", 1527, 9), (82, "Nfront_left", 1527, 9),
            (83, "Nback_right", 1527, 9), (84, "Nback_left", 1527, 9),
            (86, "Nfrom_hand", 1333, 12), (91, "Nhurl_flat", 3000, 25),
            (92, "Nhurl_high", 2866, 23), (95, "Ndiscard", 1633, 10),
            (96, "Neat", 3666, 30), (97, "Nput_down", 2000, 17),
            (103, "Cexamine", 2766, 22),
        ):
            with self.subTest(name=name):
                self.assertEqual(self.names[index], name)
                self.assertGreater(self.offsets[index], 0)
                self.assertEqual(struct.unpack_from("<I24xI", self.data, self.offsets[index]), (duration, poses))
