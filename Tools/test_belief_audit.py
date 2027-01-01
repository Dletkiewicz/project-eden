"""Synthetic fixtures only. The optional local check uses the user's own verified files."""
from collections import Counter
import json
from pathlib import Path
import struct
import unittest

import belief_audit as audit


class BeliefAuditTests(unittest.TestCase):
    def test_map_keeps_order_sign_limits_and_missing_sides(self):
        rows = list(audit.map_entries(
            'CREATE_TOWN(9, "1,2", "NEUTRAL", 0, "TEST")\n'
            'SET_TOWN_BELIEF(9, "NEUTRAL", 0.0000)\n'
            'SET_TOWN_BELIEF(9, "PLAYER_ONE", -2.985100)\n'
            'SET_TOWN_BELIEF_CAP(9, "PLAYER_TWO", 4.50000)\n'
            'SET_TOWN_BELIEF(9, "PLAYER_ONE", 1.7)\n'
            'SET_TOWN_UNINHABITABLE(9)'))
        self.assertEqual(rows[0]["position"], "1,2")
        self.assertEqual([r["token"] for r in rows[1:-1]], ["0.0000", "-2.985100", "4.50000", "1.7"])
        self.assertEqual([r["line"] for r in rows], list(range(1, 7)))
        self.assertEqual(rows[3]["command"], "SET_TOWN_BELIEF_CAP")
        self.assertEqual(rows[-1]["town"], 9)

    def test_partial_or_mismatched_input_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            audit.read_info(bytes(582066), "", "")
        with self.assertRaisesRegex(ValueError, "layout"):
            audit.layout("")
        with self.assertRaisesRegex(ValueError, "Incomplete"):
            audit.labels("REACTION_TEST = 1,", "REACTION", 2)
        with self.assertRaisesRegex(ValueError, "LHVM"):
            audit.challenge(b"LHVM\x08\x00\x00\x00")

    def test_reaction_disk_offsets_and_types(self):
        data = bytearray(160)
        struct.pack_into("<I", data, 44, 50)
        struct.pack_into("<f", data, 60, 0.000123)
        struct.pack_into("<i", data, 64, -1)
        struct.pack_into("<I", data, 80, 14)
        first, second = audit.records(data, (0, 80, 2), ["A", "B"], audit.REACTION, audit.REACTION_KEYS)
        self.assertEqual(first["stealthRandomChance"], 50)
        self.assertEqual(first["correspondingTownDesire"], -1)
        self.assertEqual(second["priority"], 14)
        self.assertEqual(struct.pack("<f", first["additionToTownBoredomMultipliers"]), data[60:64])

    def test_lhvm_calls_are_assigned_to_the_right_script(self):
        def words(*values):
            return struct.pack(f"<{len(values)}I", *values)

        def script(start, number):
            return b"Test\0file\0" + words(1, 0, 0, start, 0, number)

        binary = (b"LHVM" + words(7, 0, 3) + words(5, 0, 0, 247, 25) +
                  words(2, 0, 0, 325, 29) + words(5, 0, 0, 325, 30) +
                  words(0, 2) + script(2, 5) + script(0, 4) + words(0))
        result = audit.challenge(binary)
        self.assertEqual([(c["script"], c["pc"], c["line"]) for c in result["calls"]],
                         [(4, 0, 25), (5, 2, 30)])
        with self.assertRaisesRegex(ValueError, "length"):
            audit.challenge(binary + b"!")


SCRIPTS = Path("C:/Games/Black and White Complete Collection/Scripts")
ARCHIVE = audit.OUTPUT / "bw-eb48ae2.zip"


@unittest.skipUnless(ARCHIVE.is_file() and (SCRIPTS / "info.dat").is_file(), "Local reference unavailable")
class LocalBeliefTests(unittest.TestCase):
    def test_map_counts_and_first_island_ownership(self):
        counts = {}
        for stem in audit.MAPS:
            data = (SCRIPTS / (stem + ".txt")).read_text(encoding="latin1")
            entries = list(audit.map_entries(data))
            commands = Counter(e["command"] for e in entries)
            counts[stem] = (commands["CREATE_TOWN"], commands["SET_TOWN_BELIEF"],
                            commands["SET_TOWN_BELIEF_CAP"])
            if stem == "Land1":
                aztec = [e for e in entries if e.get("town") == 4 and e["command"] == "SET_TOWN_BELIEF"]
                self.assertEqual([(e["line"], e["player"], e["token"]) for e in aztec],
                                 [(118, "NEUTRAL", "0.300000")])
        self.assertEqual(counts, {
            "Land1": (6, 6, 0), "Land2": (15, 11, 20), "Land3": (6, 6, 4),
            "Land4": (8, 9, 0), "Land5": (8, 8, 0), "LandT": (3, 2, 0),
            "Playgrounds/TwoGods": (10, 9, 10), "Playgrounds/ThreeGods": (13, 13, 26),
            "Playgrounds/FourGods": (13, 4, 39),
        })

    def test_campaign_reference_sites(self):
        data = (SCRIPTS / "Quests" / "Challenge.chl").read_bytes()
        audit.verify(data, audit.CHL_HASH, "Challenge.chl")
        campaign = audit.challenge(data)
        self.assertEqual((campaign["globals"], campaign["scripts"], campaign["instructions"]),
                         (398, 514, 157160))
        calls = campaign["calls"]
        self.assertEqual(Counter(c["native"] for c in calls), {247: 21, 251: 1, 325: 5})
        self.assertEqual([(c["pc"], c["native"]) for c in calls if c["name"] == "SetAztecTownBeliefToZero"],
                         [(23109, 247), (23116, 325)])

    def test_base_campaign_and_json_roundtrip(self):
        from zipfile import ZipFile

        raw = (SCRIPTS / "info.dat").read_bytes()
        with ZipFile(ARCHIVE) as archive:
            result = audit.read_info(raw, archive.read("bw-master/src/include/black/InfoDatLayout.gen.h").decode(),
                                     archive.read("bw-master/vendor/bw1-decomp/libs/chlasm/Enum.h").decode())
        saved = json.loads(json.dumps(result, allow_nan=False))
        for table, fmt, keys, start, count in (
            ("TOWN_DESIRE_INFO", audit.DESIRE, audit.DESIRE_KEYS, 292536, 17),
            ("REACTION", audit.REACTION, audit.REACTION_KEYS, 307292, 41),
        ):
            self.assertEqual(len(saved[table]), count)
            for i, record in enumerate(saved[table]):
                at = start + i * fmt.size
                self.assertEqual(record["offset"], at)
                self.assertEqual(fmt.pack(*(record[k] for k in keys)), raw[at:at + fmt.size])
        self.assertEqual(sum(r["whetherItImpresses"] for r in saved["REACTION"]), 23)
        self.assertEqual(saved["REACTION"][22]["whetherItImpresses"], 0)
        for index, key, distance in ((21, "LOOK_AT_NICE_SPELL", 60.), (6, "REACT_TO_CREATURE", 55.)):
            row = saved["REACTION"][index]
            self.assertEqual((row["name"], row["maxReactionDistance"]), (key, distance))
        self.assertEqual(saved["TOWN_DESIRE_INFO"][0]["name"], "FOR_FOOD")
        states = saved["VILLAGER_STATE_TABLE_INFO"]
        self.assertEqual(len(states), 255)
        self.assertEqual([(s["id"], s["offset"]) for s in states if s["name"] == "Impressed(Reaction)"],
                         [(141, 507892), (142, 508152)])
        self.assertEqual(saved["POT_INFO"][0]["name"], "Food Pot")
        self.assertNotEqual(saved["POT_INFO"][0]["f32"]["+216"], saved["POT_INFO"][1]["f32"]["+216"])
        for table in saved.values():
            if isinstance(table, list):
                for record in table:
                    for offset, value in record.get("f32", {}).items():
                        at = record["offset"] + int(offset)
                        self.assertEqual(struct.pack("<f", value), raw[at:at + 4])


if __name__ == "__main__":
    unittest.main()
