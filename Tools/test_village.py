"""Census, source relationships and isolation from inactive settlement records."""
from collections import Counter
import unittest

from fidelity import commands
from terrain import GAME, LAND
from village import belief_towns, convert, reaction_ranges, read, village_rules


class VillageRecords(unittest.TestCase):
    def setUp(self):
        self.rows = [
            ("CREATE_TOWN", ["3", "1,1", "NEUTRAL", "0", "TEST"]),
            ("CREATE_ABODE", ["3", "10,20", "TEST_ABODE_A", "0", "1000", "0", "0"]),
            ("CREATE_VILLAGER_POS", ["10,23", "105,300", "TEST_FORESTER", "9"]),
            ("CREATE_ABODE", ["3", "14,20", "TEST_ABODE_STORAGE_PIT", "0", "1000", "7000", "4000"]),
        ]

    def test_house_is_not_spawn(self):
        data, _ = convert(self.rows)
        self.assertEqual(data["people"], [dict(town=3, home=0, x=105, y=300, age=9, female=False, job=0)])
        self.assertEqual(data["homes"][0]["doorY"], 23)
        self.assertEqual(data["towns"], [dict(id=3, x=14, y=20, food=7000, wood=4000)])

    def test_storage_preserves_partial_thousands(self):
        self.rows[-1][1][-2:] = ["711", "3498"]
        data, _ = convert(self.rows)
        self.assertEqual((data["towns"][0]["food"], data["towns"][0]["wood"]), (711, 3498))
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            village_rules(bytes(582066))

    def test_inactive_and_storage_less(self):
        for rows in (self.rows[:-1], self.rows + [("SET_TOWN_UNINHABITABLE", ["3"])]):
            data, audit = convert(rows)
            self.assertFalse(data["homes"] or data["towns"] or data["people"])
            self.assertEqual(audit["skipped"]["CREATE_VILLAGER_POS"], 1)

    def test_inactive_belief_keeps_player_order_and_distinct_centre(self):
        rows = self.rows + [
            ("SET_TOWN_UNINHABITABLE", ["3"]),
            ("CREATE_TOWN_CENTRE", ["3", "50,60"]),
            ("SET_TOWN_BELIEF", ["3", "PLAYER_ONE", "-2.1000"]),
            ("SET_TOWN_BELIEF_CAP", ["3", "PLAYER_ONE", "4.00"]),
            ("SET_TOWN_BELIEF", ["3", "NEUTRAL", "0.00"]),
            ("SET_TOWN_BELIEF", ["3", "PLAYER_ONE", "3.5"]),
        ]
        data, _ = convert(iter(rows))
        self.assertEqual(data["towns"], [])
        town, = data["beliefTowns"]
        self.assertEqual((town["centreX"], town["centreY"]), (50, 60))
        self.assertEqual([(e["player"], e["kind"], e["value"]) for e in town["entries"]], [
            ("PLAYER_ONE", "belief", "-2.1000"), ("PLAYER_ONE", "cap", "4.00"),
            ("NEUTRAL", "belief", "0.00"), ("PLAYER_ONE", "belief", "3.5")])

    def test_invalid_belief_never_defaults_to_neutral(self):
        for args in [["3", "MISSING", "1"], ["5", "NEUTRAL", "1"], ["3", "NEUTRAL", "NaN"],
                     ["3", "NEUTRAL", "2_0"], ["3", "NEUTRAL", "9"*50]]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                belief_towns([self.rows[0], ("SET_TOWN_BELIEF", args)])
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            reaction_ranges(bytes(582066))

    def test_invalid_assignments(self):
        for kind in ("CREATE_PLANNED_ABODE", "CREATE_TOWN_CENTRE"):
            with self.assertRaises(ValueError):
                convert([self.rows[0], (kind, self.rows[1][1]), *self.rows[2:]])
        for idx, value in [(0, "90,90"), (1, "NaN,0"), (2, "OTHER_FORESTER"), (3, "-1")]:
            with self.subTest(field=idx), self.assertRaises(ValueError):
                rows = [(op, args.copy()) for op, args in self.rows]
                rows[2][1][idx] = value
                convert(rows)

    def test_capacity_and_identical_twins(self):
        data, _ = convert(self.rows[:2] + [self.rows[2]]*2 + self.rows[3:])
        self.assertEqual(len(data["people"]), 2)
        with self.assertRaises(ValueError):
            convert(self.rows[:2] + [self.rows[2]]*4 + self.rows[3:])


@unittest.skipUnless((GAME / LAND).is_file(), "no retail data")
class VillageIntegration(unittest.TestCase):
    def test_town_map_and_local_ranges(self):
        data, _ = read(GAME)
        towns = {t["id"]: t for t in data["beliefTowns"]}
        self.assertEqual(sorted(towns), list(range(6)))
        self.assertEqual([(t["id"], towns[t["id"]]["owner"]) for t in data["towns"]],
                         [(0, "PLAYER_ONE"), (4, "NEUTRAL")])
        self.assertEqual(towns[0]["entries"][0]["value"], "9.238012")
        self.assertEqual(towns[4]["entries"], [dict(player="NEUTRAL", kind="belief", value="0.300000")])
        self.assertEqual((towns[4]["centreX"], towns[4]["centreY"]), (2420.45, 2546.35))
        self.assertEqual(data["reactionRanges"], dict(food=35, wood=35, pickup=35, store=35,
                                                      drop=10, spell=60, creature=55))

    def test_raw_stores_and_pile_thresholds(self):
        data, _ = read(GAME)
        rules = data["villageRules"]
        self.assertEqual([(t["food"], t["wood"], t["mealFemale"], t["mealMale"]) for t in data["towns"]],
                         [(20000, 30000, 90, 95), (10000, 10000, 60, 70)])
        self.assertEqual((rules["foodDisplay"], rules["woodDisplay"]), (15000, 25000))
        self.assertEqual((rules["foodFactor"], rules["woodLow"], rules["woodHigh"], rules["woodBuildings"]),
                         (5, 500, 5000, 10))
        self.assertEqual([t["buildings"] for t in data["towns"]], [17, 15])
        for town, expected in zip(data["towns"], (20350, 3650), strict=True):
            budget = sum(town["mealFemale" if p["female"] else "mealMale"]
                         for p in data["people"] if p["town"] == town["id"])
            self.assertEqual(budget * rules["foodFactor"], expected)
        self.assertEqual((rules["foodLoad"], rules["woodLoad"], rules["fieldStock"]), (150, 250, 350))
        self.assertEqual((rules["cropTurns"], rules["sleepTurns"]), (4540, 100))
        self.assertAlmostEqual(rules["foodWorkSpeed"], .85)
        self.assertAlmostEqual(rules["woodWorkSpeed"], .75)
        self.assertEqual((rules["treeWood"][5], rules["treeWood"][12]), (800, 350))
        self.assertEqual((rules["adultAge"], rules["elderAge"], rules["deathAge"]), (13, 60, 100))
        self.assertEqual((rules["hungry"], rules["starving"]), (.5, .75))
        self.assertAlmostEqual(rules["foodLoss"], .00009)

    def test_land1_miracles(self):
        data, report = read(GAME)
        magic = data["miracles"]
        self.assertEqual(magic["stockUnit"], report["stockUnit"])
        self.assertEqual(magic["stockUnit"], 1)
        self.assertEqual(magic["townId"], data["towns"][0]["id"])
        self.assertEqual((magic["healCost"], magic["foodCost"]), (6000, 7000))

    def test_land1_households(self):
        data, report = read(GAME)
        self.assertEqual(report["uninhabitable"], [1, 2, 3, 5])
        self.assertEqual(report["skipped"], {"CREATE_TOWN_FISH_FARM": 8})
        self.assertEqual(report["counts"], {
            0: dict(homes=13, nurseries=1, fields=17, fish=5, people=44, under18=29, children=19, beds=67),
            4: dict(homes=11, nurseries=1, fields=2, fish=0, people=11, under18=3, children=3, beds=49),
        })
        occupants = Counter(p["home"] for p in data["people"])
        self.assertEqual(set(report["inferredDoors"]), set(range(len(data["homes"]))) - occupants.keys())
        raw = [args for op, args in commands(GAME / "Scripts/Land1.txt") if op == "CREATE_VILLAGER_POS"]
        for p, args in zip(data["people"], raw, strict=True):
            h = data["homes"][p["home"]]
            self.assertEqual(p["town"], h["town"])
            self.assertEqual((h["doorX"], h["doorY"]), tuple(map(float, args[0].split(","))))
            self.assertEqual((p["x"], p["y"]), tuple(map(float, args[1].split(","))))
            self.assertEqual(p["age"], int(args[3]))
            if p["age"] < data["villageRules"]["adultAge"]:
                self.assertEqual(p["job"], 0)
