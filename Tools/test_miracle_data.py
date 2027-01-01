"""Cross-check prayer parameters against the verified base campaign and independent layout."""
import json
import struct
import unittest
from zipfile import ZipFile

import belief_audit as audit
from miracle_data import _parameters, _plan, read_miracles
from terrain import GAME


class TemplePlanTests(unittest.TestCase):
    def setUp(self):
        self.home = ("CREATE_TOWN", ["42", "3,4", "PLAYER_ONE", "7", "NORSE"])
        self.temple = ("CREATE_PLANNED_CITADEL", ["42", "5.25,9.5", "0", "PLAYER_ONE", "1600", "1000"])

    def test_owner_id_is_not_list_index(self):
        other = ("CREATE_PLANNED_CITADEL", ["7", "1,3", "0", "PLAYER_TWO", "20", "1000"])
        self.assertEqual(_plan([other, self.temple, self.home]),
                         {"townId": 42, "x": 5.25, "y": 9.5, "yaw": 1600})

    def test_no_fallback_to_alien_or_duplicate_temple(self):
        foreign = ("CREATE_TOWN", ["42", "3,4", "NEUTRAL", "7", "NORSE"])
        for rows in ([self.home], [self.temple], [foreign, self.temple],
                     [self.home, self.temple, self.temple], [self.home, self.home, self.temple]):
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                _plan(rows)

    def test_non_finite_position_is_invalid(self):
        self.temple[1][1] = "nan,3"
        with self.assertRaisesRegex(ValueError, "coordinates"):
            _plan([self.temple, self.home])

    def test_different_edition_requires_review(self):
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            _parameters(bytes(582066))


REFERENCE = audit.OUTPUT / "bw-eb48ae2.zip"


@unittest.skipUnless((GAME / "Scripts/info.dat").is_file(), "Local campaign unavailable")
class LocalMiracleTests(unittest.TestCase):
    def test_land_one_base_spells_and_norse_site(self):
        params = read_miracles(GAME)
        self.assertEqual((params["townId"], params["x"], params["y"], params["yaw"]),
                         (0, 1915.05, 2508.89, 36000))
        self.assertEqual((params["foodCost"], params["healCost"]), (7000, 6000))
        self.assertEqual((params["foodAmount"], params["foodLater"], params["foodManaPerUnit"]),
                         (200, 18, 7))
        self.assertEqual((params["healAmount"], params["healRadius"], params["healDuration"],
                          params["healVillagerMultiplier"]), (1, 2, 20, 1))
        self.assertEqual((params["prayerRate"], params["maxDancers"], params["manaBase"],
                          params["manaPerDancer"]), (3, 20, 9000, 300))
        self.assertEqual((params["spellGesture"], params["foodGesture"], params["healGesture"],
                          params["selectionTimeout"]), (1, 3, 13, 30))
        self.assertEqual(struct.pack("<f", params["chantLifeRate"]), struct.pack("<f", .000005))

    @unittest.skipUnless(REFERENCE.is_file(), "Local reference unavailable")
    def test_json_round_trip_against_section_layout(self):
        values = json.loads(json.dumps(read_miracles(GAME), allow_nan=False))
        with ZipFile(REFERENCE) as bundle:
            layout = audit.layout(bundle.read("bw-master/src/include/black/InfoDatLayout.gen.h").decode())
        data = (GAME / "Scripts/info.dat").read_bytes()
        for section, record, fields in [
            ("MAGIC_EFFECT_INFO", 10, [(104, "f", "healCost"), (12, "f", "healAmount"),
                                       (28, "f", "healRadius"), (88, "f", "healDuration")]),
            ("MAGIC_EFFECT_INFO", 14, [(104, "f", "foodCost")]),
            ("MAGIC_FOOD_INFO", 0, [(76, "I", "foodAmount"), (80, "I", "foodLater"),
                                    (84, "I", "foodManaPerUnit")]),
            ("WORSHIP_SITE_INFO", 7, [(308, "f", "prayerRate"), (316, "I", "maxDancers"),
                                      (320, "f", "manaBase"), (324, "f", "manaPerDancer")]),
            ("SPELL_SYSTEM_INFO", 0, [(12, "f", "selectionTimeout")]),
            ("SPELL_SEEDS", 3, [(240, "I", "spellGesture"), (244, "I", "foodGesture"), (304, "I", "foodHandMesh")]),
            ("SPELL_SEEDS", 7, [(240, "I", "spellGesture"), (244, "I", "healGesture"), (304, "I", "healHandMesh")]),
            ("VILLAGER_INFO", 0, [(636, "f", "chantLifeRate"), (140, "f", "healVillagerMultiplier")]),
        ]:
            base, width, count = layout[section]
            self.assertLess(record, count)
            for offset, kind, key in fields:
                with self.subTest(key=key):
                    pos = base + record * width + offset
                    self.assertEqual(struct.pack("<" + kind, values[key]), data[pos:pos+4])
