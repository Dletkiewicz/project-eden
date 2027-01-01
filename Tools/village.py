"""Build simulation inputs for Eden from the local first island, without executing scripts."""
import argparse
import hashlib
import json
import math
import re
import struct
from collections import Counter
from pathlib import Path

from fidelity import commands
from miracle_data import read_miracles
from belief_audit import INFO_HASH, REACTION, REACTION_KEYS, verify
from terrain import GAME, LAND, LAND_SHA256, ROOT

# Land1 store amounts and the villager/pot tables use the same raw units.
STOCK_UNIT = 1
# Uncalibrated parser fixtures can run without the game. read() always passes info.dat.
DEFAULT_BEDS = dict(A=3, B=4, C=5, D=6, E=7, F=4)
JOB = dict(HOUSEWIFE=0, FORESTER=1, FISHERMAN=3, SHEPHERD=0, FARMER=2)
SIDES = {"PLAYER_" + n for n in "ONE TWO THREE FOUR FIVE SIX SEVEN".split()} | {"NEUTRAL"}


def belief_towns(rows):
    """Preserve declarations before filtering; an omitted side is not an explicit zero."""
    towns = {}
    for op, args in rows:
        if op != "CREATE_TOWN":
            continue
        town, owner = int(args[0]), args[2]
        if town in towns or owner not in SIDES:
            raise ValueError("Invalid town declaration")
        x, y = point(args[1])
        towns[town] = dict(id=town, owner=owner, tribe=args[4], x=x, y=y, entries=[])
    for op, args in rows:
        if op not in ("CREATE_TOWN_CENTRE", "SET_TOWN_BELIEF", "SET_TOWN_BELIEF_CAP"):
            continue
        town = towns.get(int(args[0]))
        if town is None:
            raise ValueError("Unknown town in belief input")
        if op == "CREATE_TOWN_CENTRE":
            if "centreX" in town:
                raise ValueError("Repeated town centre")
            town["centreX"], town["centreY"] = point(args[1])
            continue
        player, token = args[1], args[2].strip()
        if player not in SIDES or not re.fullmatch(r"[+-]?[0-9]+(?:\.[0-9]+)?", token):
            raise ValueError("Invalid belief declaration")
        try:
            if not math.isfinite(struct.unpack("<f", struct.pack("<f", float(token)))[0]):
                raise ValueError("Non-finite belief")
        except OverflowError as error:
            raise ValueError("Belief outside float32 range") from error
        town["entries"].append(dict(player=player, kind="cap" if op.endswith("_CAP") else "belief",
                                    value=token))
    return list(towns.values())


def reaction_ranges(info):
    """Only ranges for measurement. No inference of belief gain from reaction flags."""
    verify(info, INFO_HASH, "info.dat")
    # Verified base campaign disk layout, see Docs/BeliefInfo.md.
    ranges = {}
    for name, index in (("food", 7), ("wood", 12), ("pickup", 16), ("store", 22), ("drop", 24),
                        ("spell", 21), ("creature", 6)):
        values = REACTION.unpack_from(info, 307292 + index * REACTION.size)
        row = dict(zip(REACTION_KEYS, values, strict=True))
        ranges[name] = row["maxReactionDistance"]
    return ranges


def point(value):
    x, y = map(float, value.split(","))
    if not (math.isfinite(x) and math.isfinite(y)):
        raise ValueError("Non-finite village coordinate")
    return x, y


def village_rules(info):
    """Verified campaign layout on disk. Runtime class offsets differ from these."""
    verify(info, INFO_HASH, "info.dat")

    def integer(at):
        return struct.unpack_from("<I", info, at)[0]

    def scalar(at):
        return struct.unpack_from("<f", info, at)[0]

    def record(at, name):
        if not info.startswith(name.encode("ascii") + b"\0", at + 8):
            raise ValueError(f"Unexpected {name} row at {at}")
        return at

    residents = []
    tribes = {}
    for tribe, first, houses in (("Norse", 49, 125844), ("Aztec", 14, 90644)):
        female = record(141244 + first*916, f"{tribe} Housewife Female")
        male = record(female + 916, f"{tribe} Forester Male")
        residents.extend(female + i*916 for i in range(7))
        if any(integer(female + i*916 + 712) != integer(male + 712) for i in range(2, 7)):
            raise ValueError("Dinner varies within a tribe and sex")
        record(houses, f"{tribe} Hut")
        beds = {}
        for i, kind in enumerate("ABCDEF"):
            adults, children = struct.unpack_from("<II", info, houses + i*440 + 356)
            beds[kind] = adults + children
        tribes[tribe.upper()] = dict(mealFemale=integer(female + 712), mealMale=integer(male + 712), beds=beds)

    def common(offset, reader=integer):
        values = {reader(p + offset) for p in residents}
        if len(values) != 1:
            raise ValueError(f"Villager field +{offset} requires separate values")
        return values.pop()

    grain = record(285732, "Storage Pit Food Pile")
    stacks = [record(grain + i*308, f"Wood Pile {i}") for i in range(1, 6)]
    if [integer(p + 276) for p in [grain, *stacks]] != [19, 4, 5, 6, 7, 19]:
        raise ValueError("Unexpected storage pile chain")
    # All six field types agree on growth and yield. No rain or player modifier.
    field = record(301208, "Wheat Field")
    if any(info[field+j:field+j+4] != info[field+324*i+j:field+324*i+j+4]
           for i in range(1, 6) for j in (272, 276, 288, 296, 300)):
        raise ValueError("Field variants require separate rates")
    early = 2*scalar(field+296)
    late = 2*scalar(field+300)
    ticks = math.ceil(scalar(field+272)/early)
    ticks += math.ceil((scalar(field+276)-ticks*early)/late)
    tree = record(221836, "Beech Tree")
    record(tree + 22*302, "Burnt Tree")
    town = 231582
    rules = dict(adultAge=common(296), elderAge=common(300), deathAge=common(304),
                 sleepTurns=common(572), foodLoad=common(596), woodLoad=common(600),
                 foodLoss=common(684, scalar), hungry=1-common(688, scalar), starving=1-common(692, scalar),
                 woodWorkSpeed=common(868, scalar), foodWorkSpeed=common(872, scalar),
                 foodFactor=scalar(town+204), woodLow=scalar(town+208),
                 woodHigh=scalar(town+212), woodBuildings=scalar(town+216),
                 foodDisplay=integer(grain+268), woodDisplay=sum(integer(p+268) for p in stacks),
                 treeWood=[integer(tree+i*302+92) for i in range(23)],
                 cropTurns=ticks*10, fieldStock=int(scalar(field+288)))
    return rules, tribes


def convert(rows, tuning=None):
    """Keep source town IDs. Home, person and work site IDs follow script order."""
    rows = list(rows)
    declarations = belief_towns(rows)
    tribes = {t["id"]: t["tribe"] for t in declarations}
    rules, profiles = tuning or ({}, {})
    adult_age = rules.get("adultAge", 18)
    stores = {}
    blocked = set()
    for op, args in rows:
        if op == "SET_TOWN_UNINHABITABLE":
            blocked.add(int(args[0]))
        elif op == "CREATE_ABODE" and args[2].endswith("_ABODE_STORAGE_PIT"):
            town, (x, y) = int(args[0]), point(args[1])
            food, wood = int(args[5]), int(args[6])
            if town in stores or min(food, wood) < 0:
                raise ValueError("Invalid village storage")
            stores[town] = dict(id=town, x=x, y=y, food=food, wood=wood)
    if not (stores.keys() | blocked) <= tribes.keys():
        raise ValueError("Missing town declaration")
    active = stores.keys() - blocked
    data = dict(version=1, beliefTowns=declarations, towns=[stores[t] for t in stores if t in active],
                homes=[], people=[], fields=[], fish=[], nurseries=[])
    if tuning:
        data["villageRules"] = rules
        # The town centre is a built abode. Fields and planned buildings are separate.
        buildings = Counter(int(args[0]) for op, args in rows if op in ("CREATE_ABODE", "CREATE_TOWN_CENTRE"))
        for store in data["towns"]:
            profile = profiles[tribes[store["id"]]]
            store.update(mealFemale=profile["mealFemale"], mealMale=profile["mealMale"],
                         buildings=buildings[store["id"]])
    skipped = Counter()
    occupancy, anchors = Counter(), {}
    current_town = home = None
    sites = {"CREATE_NEW_TOWN_FIELD": "fields", "CREATE_TOWN_FISH_FARM": "fish"}
    for op, args in rows:
        if op in ("CREATE_TOWN", "CREATE_ABODE", "CREATE_PLANNED_ABODE", "CREATE_TOWN_CENTRE"):
            current_town, home = int(args[0]), None
            if op != "CREATE_ABODE" or current_town not in active:
                continue
            x, y = point(args[1])
            prefix = tribes[current_town] + "_ABODE_"
            if not args[2].startswith(prefix):
                raise ValueError("House tribe differs from town tribe")
            kind = args[2][len(prefix):]
            if kind == "CRECHE":
                data["nurseries"].append(dict(town=current_town, x=x, y=y))
            elif kind in DEFAULT_BEDS:
                home = len(data["homes"])
                # Only empty AZTEC A houses lack a recorded anchor in this revision.
                # Estimate the offset from occupied houses of the same type.
                angle, offset = int(args[3]) * .001, int(args[4]) * .0008
                capacity = profiles[tribes[current_town]]["beds"][kind] if tuning else DEFAULT_BEDS[kind]
                data["homes"].append(dict(town=current_town, x=x, y=y, capacity=capacity,
                                          doorX=x+math.sin(angle)*offset, doorY=y+math.cos(angle)*offset))
        elif op == "CREATE_VILLAGER_POS":
            if current_town is not None and current_town not in active:
                skipped[op] += 1
                continue
            if home is None:
                raise ValueError("Person without a residential building")
            house = data["homes"][home]
            # First pair is shared by the household. The spawn may be far away.
            door, (x, y) = point(args[0]), point(args[1])
            if (anchors.setdefault(home, door) != door or
                    math.dist(door, (house["x"], house["y"])) > 15):
                raise ValueError("Unmatched household anchor")
            house["doorX"], house["doorY"] = door
            tribe, role = args[2].split("_", 1)
            age = int(args[3])
            if tribe != tribes[current_town] or role not in JOB or not 0 <= age <= 120:
                raise ValueError("Invalid resident tribe, role or age")
            occupancy[home] += 1
            if occupancy[home] > house["capacity"]:
                raise ValueError("Initial household exceeds capacity")
            # The role is a presentation hint, not evidence that a child works.
            data["people"].append(dict(town=current_town, home=home, x=x, y=y, age=age,
                                       female=role == "HOUSEWIFE", job=JOB[role] if age >= adult_age else 0))
        elif op in sites:
            town = int(args[0])
            if town not in tribes:
                raise ValueError("Work site without a town")
            if town in active:
                x, y = point(args[1])
                data[sites[op]].append(dict(town=town, x=x, y=y))
            else:
                skipped[op] += 1
    audit = dict(declared=sorted(tribes), uninhabitable=sorted(blocked), skipped=skipped,
                 inferredDoors=sorted(set(range(len(data["homes"]))) - anchors.keys()),
                 stockUnit=STOCK_UNIT, counts={})
    for town in sorted(active):
        counts = {key: sum(item["town"] == town for item in data[key])
                  for key in ("homes", "nurseries", "fields", "fish", "people")}
        counts["under18"] = sum(p["town"] == town and p["age"] < 18 for p in data["people"])
        counts["children"] = sum(p["town"] == town and p["age"] < adult_age for p in data["people"])
        counts["beds"] = sum(h["capacity"] for h in data["homes"] if h["town"] == town)
        audit["counts"][town] = counts
    return data, audit


def read(game):
    entry = dict(commands(game / "Scripts/map.txt"))["LOAD_FEATURE_SCRIPT"][0]
    rows = list(commands(game / "Scripts/Land1.txt"))
    settings = dict(rows)
    if (entry.replace("\\", "/").lower() != "./scripts/land1.txt" or
            settings["SET_LAND_NUMBER"] != ["1"] or
            settings["LOAD_LANDSCAPE"][0].replace("\\", "/").lower() != "./" + LAND.as_posix().lower() or
            hashlib.sha256((game / LAND).read_bytes()).hexdigest() != LAND_SHA256):
        raise ValueError("Unsupported village map")
    info = (game / "Scripts/info.dat").read_bytes()
    data, audit = convert(rows, village_rules(info))
    data["reactionRanges"] = reaction_ranges(info)
    data["miracles"] = dict(read_miracles(game), stockUnit=STOCK_UNIT)
    return data, audit


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    village, report = read(parser.parse_args().game)
    for name, value in (("Content/Local/Village.json", village), ("Saved/VillageAudit.json", report)):
        path = ROOT / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(value, indent=2, allow_nan=False) + "\n", encoding="utf-8")
    print("Eden village census", report["counts"])
