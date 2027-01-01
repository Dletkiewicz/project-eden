"""Read-only audit of the pinned BW reference and the base campaign data."""
import argparse
from collections import Counter
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import struct
from zipfile import ZipFile

OUTPUT = Path(__file__).resolve().parents[1] / "Saved" / "BWReference"
REVISION = "eb48ae2773c016723778957ff19665a9beb72e52"
ZIP_HASH = "77132c43f495f33ce9b905313e7a26b054470507fe7c0c06c1332ef6e647e50e"
INFO_HASH = "e618f3127b6c53af1d2e845c4d9d66c28ead5c83bc4628075affa0e655115830"
CHL_HASH = "0cc4cf1c0a84a3aefef3f091cb5bddbe4b036d4b451579a9e9099531ed7ff9b9"
MAPS = ("Land1", "Land2", "Land3", "Land4", "Land5", "LandT",
        "Playgrounds/TwoGods", "Playgrounds/ThreeGods", "Playgrounds/FourGods")
NATIVES = {247: "BELIEF_FOR_PLAYER", 251: "OBJECT_RELATIVE_BELIEF",
           325: "SET_PLAYER_BELIEF", 428: "SET_OBJECT_BELIEF_SCALE"}
REACTION = struct.Struct("<7I2fIfI4f2ifI")
REACTION_KEYS = (
    "priority normalTurns normalRetry creatureTurns creatureRetry whetherItImpresses "
    "endsIfHeld maxReactionDistance howImportantIsDistance grows growthPerTurn "
    "stealthRandomChance minRunDistance maxRunDistance defaultReactionImpressiveMultiplier "
    "additionToTownBoredomMultipliers correspondingTownDesire desireForAlignment "
    "alignmentModifier alignmentForSFX"
).split()
DESIRE = struct.Struct("<I3f3iIif7fI9f5I")
DESIRE_KEYS = (
    "prayerSite showsAfterPercent action emergencyAction birth0 birth1 birth2 "
    "siteMesh siteSlot siteScale desireToBeliefScale desireAffectsBeliefAfter "
    "desireBuildWonderReducer desireValueGreaterCausesDecayInBelief desireToBeliefThresholdDecay "
    "desireAffectsAlignmentAfter howImportantDesireIsToAlignment maxTimeForAlignmentChange "
    "tribe0 tribe1 tribe2 tribe3 tribe4 tribe5 tribe6 tribe7 tribe8 "
    "helpStart helpEnd helpStat helpMessage helpCondition"
).split()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(data, expected, label):
    digest = sha256(data).hexdigest()
    require(digest == expected, f"Unverified {label} SHA-256: {digest}. Review layout before use.")


def layout(header):
    """Use disk widths, never the struct pitch. Only valid for the verified local edition."""
    offset = 44
    tables = {}
    for key, width, count, _ in re.findall(r'{ "DETAIL_(\w+)", (\d+), (\d+), (\d+) }', header):
        width, count = int(width), int(count)
        if key == "CREATURE_ACTION":
            require((offset, width, count) == (310572, 252, 328), "Unexpected action layout")
            width = 256
        tables[key] = (offset, width, count)
        offset += width * count
    require(len(tables) == 102 and offset == 582066, "Inconsistent layout")
    return tables


def labels(enum, prefix, count):
    names = {int(i): name for name, i in re.findall(r"\b" + prefix + r"_(\w+)\s*=\s*(\d+)\s*,", enum)
             if name not in ("FIRST", "LAST", "NONE")}
    require(set(names) == set(range(count)), f"Incomplete {prefix} names")
    return names


def records(data, shape, names, fmt, keys):
    start, size, count = shape
    require(size == fmt.size and count == len(names), "Record shape mismatch")
    rows = []
    for i in range(count):
        at = start + i * size
        fields = dict(zip(keys, fmt.unpack_from(data, at), strict=True))
        rows.append(dict(id=i, name=names[i], offset=at, **fields))
    return rows


def read_info(data, header, enum):
    verify(data, INFO_HASH, "info.dat")
    require(data[:12] == b"LiOnHeAdInfo" and struct.unpack_from("<I", data, 40)[0] == len(data) - 44,
            "Unexpected Info header")
    tables = layout(header)
    result = {"sha256": INFO_HASH}
    for key, prefix, count, fmt, keys in (
        ("TOWN_DESIRE_INFO", "TOWN_DESIRE_INFO", 17, DESIRE, DESIRE_KEYS),
        ("REACTION", "REACTION", 41, REACTION, REACTION_KEYS),
    ):
        result[key] = records(data, tables[key], labels(enum, prefix, count), fmt, keys)
    for key, offsets in (
        ("BELIEF_INFO", range(0, 24, 4)), ("INFLUENCE_INFO", range(0, 12, 4)),
        ("TOWN_INFO", (104, 168, 204, 208, 212, 216)),
        ("VILLAGER_INFO", (124, 152, 216, 224, 912)), ("TREE_INFO", (124, 152, 216, 224)),
        ("POT_INFO", (216, 224)), ("CREATURE_INFO", (216, 224)),
        ("MOBILE_OBJECT_INFO", (216, 224)), ("MOBILE_STATIC_INFO", (216, 224)),
    ):
        start, size, count = tables[key]
        result[key] = []
        for i in range(count):
            at = start + i * size
            values = {f"+{k}": struct.unpack_from("<f", data, at + k)[0] for k in offsets}
            entry = dict(id=i, offset=at, f32=values)
            if 216 in offsets and key != "TOWN_INFO":
                entry["name"] = data[at+8:at+48].split(b"\0")[0].decode("latin1")
            result[key].append(entry)
    # This table follows CREATURE_ACTION. Labels are not unique, keep the index.
    start, size, count = tables["VILLAGER_STATE_TABLE_INFO"]
    require((start, size, count) == (471232, 260, 255), "Unexpected villager state layout")
    states = []
    for i in range(count):
        at = start + size * i
        name = data[at+40:at+168].split(b"\0")[0].decode("ascii")
        require(bool(name), "Empty villager state label")
        states.append(dict(id=i, name=name, offset=at))
    result["VILLAGER_STATE_TABLE_INFO"] = states
    return result


COMMAND = re.compile(r"^\s*(CREATE_TOWN|SET_TOWN_UNINHABITABLE|SET_TOWN_BELIEF(?:_CAP)?|"
                     r"SET_(?:TOWN|PLAYER)_INFLUENCE_MULTIPLIER|SET_LAND_NUMBER|LOAD_LANDSCAPE)\s*\((.*)\)")


def map_entries(text):
    """Keep ordered decimal tokens. Missing sides and explicit zeros are distinct."""
    for line, raw in enumerate(text.splitlines(), 1):
        m = COMMAND.match(raw)
        if not m:
            continue
        command, args = m.groups()
        fields = next(csv.reader([args], skipinitialspace=True, strict=True))
        entry = dict(line=line, command=command)
        if command.startswith("SET_TOWN_BELIEF"):
            town, player, token = fields
            entry.update(town=int(town), player=player, token=token.strip())
        elif command == "CREATE_TOWN":
            town, position, player, _, tribe = fields
            entry.update(town=int(town), position=position, player=player, tribe=tribe)
        elif command == "SET_TOWN_UNINHABITABLE":
            entry.update(town=int(fields[0]))
        else:
            entry.update(token=fields[0])
        yield entry


def challenge(data):
    """Index op 5 call sites in LHVM v7. Do not execute the script or infer branches."""
    require(data[:8] == b"LHVM\x07\x00\x00\x00", "Expected LHVM v7")
    pos = 8

    def word():
        nonlocal pos
        value = struct.unpack_from("<I", data, pos)[0]
        pos += 4
        return value

    def string():
        nonlocal pos
        end = data.index(0, pos)
        value = data[pos:end].decode("latin1")
        pos = end + 1
        return value

    globals_count = word()
    for _ in range(globals_count):
        string()
    instructions = word()
    begin = pos
    pos += 20 * instructions
    autostart = [word() for _ in range(word())]
    scripts = []
    for _ in range(word()):
        name, file = string(), string()
        pos += 8  # script type, variable base
        for _ in range(word()):
            string()
        start, _, script_id = word(), word(), word()
        scripts.append((start, script_id, name, file))
    size = word()
    require(pos + size == len(data), "Inconsistent LHVM data length")
    scripts.sort()
    calls = []
    for (start, script_id, name, file), stop in zip(scripts, [s[0] for s in scripts[1:]] + [instructions]):
        require(start < stop <= instructions, "Inconsistent script range")
        for pc in range(start, stop):
            op, mode, kind, operand, line = struct.unpack_from("<5I", data, begin + 20 * pc)
            if (op, mode, kind) == (5, 0, 0) and operand in NATIVES:
                calls.append(dict(script=script_id, name=name, file=file, line=line, pc=pc,
                                  native=operand, function=NATIVES[operand]))
    return dict(globals=globals_count, instructions=instructions, autostart=autostart,
                scripts=len(scripts), dataBytes=size, calls=calls)


TOPICS = re.compile(rb"belief|impress|boredom|town_?desire|worship|influence|reaction", re.I)


def index_files(archive):
    """Paths and line references only. Never unpack or execute files from the ZIP."""
    yield ("path", "bytes", "lines", "topic@line")
    for item in archive.infolist():
        if item.is_dir():
            continue
        name = item.filename.removeprefix("bw-master/")
        if Path(name).suffix.lower() not in {".h", ".cpp", ".c", ".py", ".md", ".txt", ".asm", ".java", ".js"}:
            yield (name, item.file_size, "", "")
            continue
        data = archive.read(item)
        hits = []
        line, previous = 1, 0
        for match in TOPICS.finditer(data):
            line += data.count(b"\n", previous, match.start())
            previous = match.start()
            reference = f"{match.group().decode('ascii').lower()}@{line}"
            if not hits or reference != hits[-1]:
                hits.append(reference)
        yield (name, item.file_size, data.count(b"\n") + int(bool(data) and not data.endswith(b"\n")), " ".join(hits))


def audit(archive_path, game):
    scripts = game / "Scripts"
    verify(archive_path.read_bytes(), ZIP_HASH, "reference archive")
    with ZipFile(archive_path) as archive:
        require(archive.comment == REVISION.encode("ascii"), "Unexpected revision")
        info = read_info((scripts / "info.dat").read_bytes(),
                         archive.read("bw-master/src/include/black/InfoDatLayout.gen.h").decode("utf8"),
                         archive.read("bw-master/vendor/bw1-decomp/libs/chlasm/Enum.h").decode("utf8"))
        index = list(index_files(archive))
    raw = (scripts / "Quests" / "Challenge.chl").read_bytes()
    verify(raw, CHL_HASH, "Challenge.chl")
    campaign = challenge(raw)
    campaign["sha256"] = CHL_HASH
    counts = Counter(c["native"] for c in campaign["calls"])
    require(counts == {247: 21, 251: 1, 325: 5}, "Unexpected LHVM sites")
    maps = {}
    for stem in MAPS:
        path = stem + ".txt"
        data = (scripts / path).read_bytes()
        entries = list(map_entries(data.decode("latin1")))
        maps[path] = dict(sha256=sha256(data).hexdigest(), entries=entries)
    return dict(revision=REVISION, archiveSha256=ZIP_HASH, info=info, challenge=campaign, maps=maps), index


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=Path("C:/Games/Black and White Complete Collection"))
    parser.add_argument("--archive", type=Path, default=OUTPUT / "bw-eb48ae2.zip")
    args = parser.parse_args()
    report, index = audit(args.archive, args.game)
    encoded = json.dumps(report, indent=2, allow_nan=False) + "\n"
    OUTPUT.mkdir(parents=True, exist_ok=True)
    (OUTPUT / "BeliefAudit.json").write_text(encoded, encoding="utf8")
    with (OUTPUT / "Index.tsv").open("w", newline="", encoding="utf8") as target:
        csv.writer(target, delimiter="\t").writerows(index)
    for name in ("TOWN_DESIRE_INFO", "REACTION"):
        rows = report["info"][name]
        with (OUTPUT / (name + ".csv")).open("w", newline="", encoding="utf8") as target:
            writer = csv.DictWriter(target, fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)
    print(f"Indexed {len(index)-1} files, {len(report['challenge']['calls'])} LHVM sites in {OUTPUT}")
    print(Counter(e["command"] for m in report["maps"].values() for e in m["entries"]))


if __name__ == "__main__":
    main()
