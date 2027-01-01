"""Verify the cow's first desire sources and actions against the local PL campaign."""
from hashlib import sha256
import struct
import unittest

from creature_research import GAME, INFO_HASH, cow_body, cow_learning


class CreatureMindReference(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            cls.data = (GAME / "Scripts/info.dat").read_bytes()
        except OSError as exc:
            raise unittest.SkipTest("Local reference unavailable") from exc
        if sha256(cls.data).hexdigest() != INFO_HASH:
            raise unittest.SkipTest("Different campaign data version")
        cls.body = cow_body(cls.data)

    def check_float(self, offset, expected):
        self.assertEqual(self.data[offset:offset + 4], struct.pack("<f", expected), f"Offset {offset}")

    def test_cow_desires(self):
        self.assertEqual(self.body["species"], 1)
        column = 4 * self.body["species"]
        # Desire ID, first source, initial source value, threshold, cycle (s), cap, sample actions.
        rows = (
            (38, 59, 1, .34, 5, .5, (190, 191, 192, 193, 194)),
            (6, 20, 1, .5, 5, .3, (20, 79, 10)),
            (10, 28, 1, .5, 60, .3, (77, 76, 25, 27)),
            (9, 27, 0, .5, 1, .99, (8, 89, 90)),
            (35, 56, 0, .5, 5, .4, (165, 190)),
            (4, 14, 0, .4, 20, 2, (158, 65)),
            (8, 22, 0, .4, 2, 2, (17, 313)),
            (23, 44, 1, .5, 40, .5, (81, 161, 218)),
        )
        for desire, source, start, threshold, cycle, cap, examples in rows:
            with self.subTest(desire=desire):
                row = 412580 + 432 * desire
                self.assertEqual(struct.unpack_from("<I", self.data, row)[0], source)
                self.check_float(row + 60, cap)
                self.check_float(65740 + 68 * desire + column, cycle)
                self.check_float(438888 + 68 * source + column, start)
                threshold_offset = 443036 + 68 * source + column
                self.check_float(threshold_offset, threshold)
                if source in (14, 22):
                    key = "hungerThreshold" if source == 14 else "tiredThreshold"
                    self.assertEqual(self.body["offsets"][key], threshold_offset)
                actions = struct.unpack_from("<30I", self.data, 394540 + 120 * desire)
                for action in examples:
                    self.assertIn(action, actions)

    def test_curiosity_and_motion(self):
        self.check_float(412580 + 432 * 6 + 88, .4)
        for key, factor in (("walkFactor", .6), ("runFactor", .8)):
            self.check_float(self.body["offsets"][key], factor)

    def test_mimic_desire_and_phases(self):
        rows = cow_learning(self.data)["mimic"]
        for index, copies in (("1", 1), ("3", 1), ("42", 2)):
            with self.subTest(mimic=index):
                row = rows[index]
                self.assertEqual(row["noticeAction"], 242)
                desire, limit, after = struct.unpack_from("<3I", self.data, row["record"] + 164)
                self.assertEqual((desire, limit, after), (1, copies, 1))
