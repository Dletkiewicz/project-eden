"""Synthetic metadata tests for the SAD action and wave numbering scheme."""
from io import BytesIO, StringIO
import json
from pathlib import Path
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

if __package__:
    from . import audio_links as al
else:
    import audio_links as al


def words(*values):
    return struct.pack(f"<{len(values)}I", *values)


def block(name, payload):
    return struct.pack("<32sI", name.encode("ascii"), len(payload)) + payload


def sample(name, number):
    row = bytearray(640)
    row[:len(name)] = name.encode("ascii")
    struct.pack_into("<I", row, 260, number)
    return row


def bank(*sections):
    blob = b"LiOnHeAd" + b"".join(sections)
    return SimpleNamespace(open=lambda mode: BytesIO(blob), stat=lambda: SimpleNamespace(st_size=len(blob)))


class LinkChecks(unittest.TestCase):
    first = (1, 2, 3, 4, 5)
    second = (6, 7, 8, 9, 10)

    def test_out_of_order_sections_skipped_slots_and_explicit_empty_group(self):
        stub = bank(block(al.WAVES, words(0, 2, 3, 1)),
                    block(al.SAMPLES, words(3) + sample("Test_A.wav", 1) + sample("", 0)
                          + sample("Test_C.wav", 3)),
                    block(al.ANIM, words(2, 6, *self.first, 1, *self.second, 0)))
        names, links = al.read_metadata(stub)
        self.assertEqual(names, {0: "Test_A", 2: "Test_C"})
        self.assertEqual(links, {self.first: [2, 0], self.second: []})

    def test_invalid_lists(self):
        ok = words(1, 6, *self.first, 0)
        for anim, waves in (
                (ok, words(2, 1)), (ok, words(1, 0)), (ok, words(1, 4)),
                (ok, words(1, 1)[:-1]), (ok[:-4], words(1, 1)),
                (words(1, 7, *self.first, 0), words(1, 1)),
                (words(1, 6, *self.first, 1), words(2, 1, 1)),
                (words(1, 6, *self.first, 3), words(1, 1)),
                (words(2, 6, *self.first, 0, *self.first, 0), words(1, 1))):
            with self.subTest(anim=anim, waves=waves), self.assertRaises(ValueError):
                al.decode_links(anim, waves, 3)

    def test_rejects_bad_sample_tables(self):
        anim = block(al.ANIM, words(1, 6, *self.first, 0))
        waves = block(al.WAVES, words(1, 1))
        for table in (words(1) + sample("", 0), words(1) + sample("Test.wav", 2),
                      words(2) + sample("Test.wav", 1)):
            with self.assertRaises(ValueError):
                al.read_metadata(bank(anim, waves, block(al.SAMPLES, table)))
        with self.assertRaises(ValueError):
            al.read_metadata(bank(anim, waves, waves))

    def test_missing_and_invalid_are_not_verified(self):
        for error, status in ((FileNotFoundError(), "missing"), (ValueError("broken table"), "invalid")):
            with patch.object(al, "read_metadata", side_effect=error), \
                    patch.object(al, "animation_actions", side_effect=FileNotFoundError()):
                result = al.verify_links(Path("."))
                self.assertEqual(result["status"], status)
                self.assertFalse(result["checks"])
                self.assertIn(al.WORLD, result["problems"])
                json.dumps(result)

    def test_no_link_is_distinct_from_empty_list(self):
        for links, expected in (({}, "mismatch"), ({(al.ANY, al.ANY, 1, al.ANY, 137): []}, "verified")):
            with patch.object(al, "read_metadata", return_value=({}, links)), \
                    patch.object(al, "animation_actions", return_value={}):
                result = al.verify_links(Path("."))
                self.assertEqual(result["checks"]["Gossip"]["status"], expected)
                self.assertEqual(result["status"], "partial")

    def test_animation_actions_do_not_leak_between_groups(self):
        path = Mock()
        path.open.return_value = StringIO("M_P_Farmer 1\n100 63 0 0\nM_Other 1\n200 64 0 0\n")
        farmer = al.animation_actions(path)["M_P_Farmer"]
        self.assertEqual(farmer, {"ids": [63], "status": "mismatch"})


@unittest.skipUnless((al.GAME / "Audio" / al.WORLD).is_file()
                     and (al.GAME / "Audio" / al.HAND).is_file()
                     and (al.GAME / "Data/SmallSounds.SAS").is_file(), "no retail action data")
class LocalLinks(unittest.TestCase):
    def test_local_edition(self):
        report = al.verify_links(al.GAME)
        self.assertEqual(report["status"], "verified")
        self.assertEqual(report["checks"]["Chop"]["ids"], list(range(210, 220)))
        self.assertEqual(report["checks"]["Gossip"]["ids"], [])
        self.assertEqual(report["checks"]["Child"]["source"], "sampleTable")
        self.assertEqual(report["animations"]["M_P_Farmer"]["ids"], [63, 64])


if __name__ == "__main__":
    unittest.main()
