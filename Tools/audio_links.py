"""Verify local action-to-sample links without reading wave payloads."""
import argparse
import json
from pathlib import Path, PureWindowsPath
import struct

if __package__:
    from .inventory import directory
    from .terrain import GAME, ROOT
else:
    from inventory import directory
    from terrain import GAME, ROOT

WORLD = "SFX/Game/editor.sad"
HAND = "SFX/Game/InGame.sad"
ANIM = "LHAudioAnimArrayTable"
WAVES = "LHAudioWaveNumTable"
SAMPLES = "LHAudioBankSampleTable"
ANY = 0x0FFF0000

# These predicates describe the supported edition. The actual row IDs come
# from two linked tables and are compared against the expected sample set.
# Size 1/2/3 selects large, medium or small. A wildcard is an exact table key.
LINKS = {
    # Event: sizes, object, surface, action, first, last, expected name prefix.
    "Chop": ((1, 2, 3), 1, ANY, 28, 210, 219, "H_Axechop_"),
    "AxeRelease": ((1, 2, 3), 1, ANY, 29, 230, 234, "H_AxeRemove_"),
    "DigPush": ((1, 2, 3), 1, ANY, 63, 248, 250, "H_DigPush_"),
    "DigEmpty": ((1, 2, 3), 1, ANY, 64, 251, 251, "H_DigEmpty_"),
    "Cast": ((1, 2, 3), 1, ANY, 66, 252, 254, "H_FishCast_"),
    "Grass": ((1, 2, 3), 1, 1, 4, 288, 297, "H_Footstep_Grass_"),
    "Gravel": ((1, 2, 3), 1, 2, 4, 258, 267, "H_Footstep_Gravel_"),
    "Mud": ((1, 2, 3), 1, 4, 4, 268, 277, "H_Footstep_Mud_"),
    "Wade": ((1, 2, 3), 1, 6, 4, 235, 238, "H_Footstep_Water_"),
    "Gossip": ((ANY,), 1, ANY, 137, 0, -1, ""),  # Explicit empty list.
    "Birth": ((ANY,), 1, ANY, 136, 346, 350, "H_WomanHit_"),
    "Tree": ((ANY,), 20, ANY, 70, 306, 320, "G_Tree"),
    "Splash": ((ANY,), ANY, 17, 75, 388, 391, "G_BigSplash_"),
    "Fence": ((1, 2), 25, 16, 75, 406, 411, "G_Crash_Fence_"),
    "RockL": ((1,), 22, 16, 75, 412, 421, "G_Rock_V_Ground_L_"),
    "RockM": ((2,), 22, 16, 75, 422, 424, "G_Rock_V_Ground_M_"),
    "RockS": ((3,), 22, 16, 75, 425, 429, "G_Rock_V_Ground_S_"),
    "Rocks": ((1, 2), 22, 12, 75, 430, 435, "G_Rock_V_Rock_"),
    "RocksSmall": ((3,), 22, 12, 75, 436, 441, "G_Rock_V_Rock_"),
    "Trunk": ((1,), 20, ANY, 75, 442, 446, "G_Crash_Tree_L_"),
    "Branches": ((2,), 20, ANY, 75, 447, 454, "G_Crash_Tree_M_"),
}

# Hand events have named samples, not animation links. Do not label their
# gameplay timing or contextual choice as verified by the animation table.
PICKUPS = {
    "Land": (3, 8, "G_HandGrabLand_"),
    "Lift": (9, 9, "G_PickUpObject"),
    "Uproot": (31, 33, "G_TreeBreak_"),
    "Tap": (129, 132, "G_RockTap_"),
    "Menu": (158, 158, "G_MenuButton"),
    "Child": (179, 185, "G_PickUpChild_"),
    "Man": (186, 192, "G_PickUpMan_"),
    "Woman": (193, 199, "G_PickUpWoman_"),
}


def decode_links(anim, waves, sample_count):
    """Translate wave-list word offsets and one-based sample IDs to row IDs."""
    if len(anim) < 8 or not waves or len(waves) % 4:
        raise ValueError("truncated link tables")
    count, width = struct.unpack_from("<II", anim)
    if width != 6 or not count or len(anim) != 8 + count * 24:
        raise ValueError("unexpected animation table shape")
    words = struct.unpack(f"<{len(waves) // 4}I", waves)
    # Reject pointers into a list, even when the value at that offset looks
    # like a valid count. A zero-length list is meaningful in this edition.
    groups = {}
    offset = 0
    while offset < len(words):
        end = offset + 1 + words[offset]
        if end > len(words):
            raise ValueError("wave list exceeds section")
        ids = words[offset + 1:end]
        if any(not 1 <= i <= sample_count for i in ids):
            raise ValueError("wave ID outside sample table")
        groups[offset] = [i - 1 for i in ids]
        offset = end
    links = {}
    for *fields, offset in struct.iter_unpack("<6I", anim[8:]):
        key = tuple(fields)
        if offset not in groups or key in links:
            raise ValueError("invalid wave list pointer or duplicate action")
        links[key] = groups[offset]
    return links


def read_metadata(path):
    blocks = {}
    with path.open("rb") as stream:
        if stream.read(8) != b"LiOnHeAd":
            raise ValueError("unknown SAD header")
        for key, size in directory(stream, path.stat().st_size):
            if key not in (ANIM, WAVES, SAMPLES):
                continue
            if key in blocks or not 0 < size <= 2_000_000:
                raise ValueError("invalid or duplicate metadata block")
            blocks[key] = stream.read(size)
            if len(blocks[key]) != size:
                raise ValueError("truncated metadata block")
    table = blocks.get(SAMPLES, b"")
    if len(table) < 4:
        raise ValueError("missing sample table")
    count, = struct.unpack_from("<I", table)
    if not count or len(table) != 4 + 640 * count:
        raise ValueError("unexpected sample table shape")
    names = {}
    for i in range(count):
        pos = 4 + i * 640
        name = table[pos:pos + 256].split(b"\0", 1)[0].decode("latin1")
        number, = struct.unpack_from("<I", table, pos + 260)
        if number == 0 and not name:
            continue  # Preserve the physical index after an unused slot.
        if number != i + 1:
            raise ValueError("sample number differs from table row")
        names[i] = PureWindowsPath(name).stem
    links = decode_links(blocks.get(ANIM, b""), blocks.get(WAVES, b""), count)
    if any(i not in names for ids in links.values() for i in ids):
        raise ValueError("link to an unused sample")
    return names, links


def animation_actions(path):
    """Look up human action numbers only. Source animation times stay local."""
    selected = {"M_P_Chopping_Tree": {28, 29}, "M_P_Farmer": {63, 64},
                "M_P_Fisherman": {66}, "M_P_Walk_Man": {4}, "M_P_Walk_Woman": {4},
                "M_P_Carrying_Bag": {4}, "M_P_Talk_to_Neighbour": {137}}
    found = {name: set() for name in selected}
    label = None
    with path.open(encoding="latin1") as stream:
        for line in stream:
            fields = line.split()
            if len(fields) == 2:
                label = fields[0] if fields[1] == "1" else None
            elif label in found and len(fields) == 4 and fields[1].isdigit():
                found[label].add(int(fields[1]))
    return {name: dict(ids=sorted(ids), status="verified" if selected[name] <= ids else "mismatch")
            for name, ids in found.items()}


def verify_links(game: Path) -> dict:
    """Audit metadata independently of decoding or generating the runtime manifest."""
    checks, problems = {}, {}
    for bank in (WORLD, HAND):
        try:
            names, links = read_metadata(game / "Audio" / bank)
        except FileNotFoundError:
            problems[bank] = "missing"
            continue
        except (OSError, ValueError) as error:
            problems[bank] = type(error).__name__ if isinstance(error, OSError) else str(error)
            continue
        if bank == HAND:
            for event, (first, last, prefix) in PICKUPS.items():
                ids = [i for i in range(first, last + 1) if names.get(i, "").startswith(prefix)]
                checks[event] = dict(bank=bank, source="sampleTable", ids=ids,
                                     status="verified" if len(ids) == last - first + 1 else "mismatch")
            continue
        for event, (sizes, obj, surface, action, first, last, prefix) in LINKS.items():
            groups = [links.get((size, ANY, obj, surface, action)) for size in sizes]
            ids = sorted({i for group in groups if group for i in group})
            valid = (all(group == list(range(first, last + 1)) for group in groups)
                     and all(names[i].startswith(prefix) for i in ids))
            checks[event] = dict(bank=bank, source="animationTable", action=action,
                                 object=obj, surface=surface, sizes=list(sizes), ids=ids,
                                 status="verified" if valid else "mismatch")
    try:
        animations = animation_actions(game / "Data/SmallSounds.SAS")
    except (OSError, ValueError):
        animations = {}
        problems["Data/SmallSounds.SAS"] = "missing or unreadable"
    status = "verified"
    if problems.get(WORLD) == "missing":
        status = "missing"
    elif WORLD in problems:
        status = "invalid"
    elif problems or any(c["status"] != "verified" for c in (*checks.values(), *animations.values())):
        status = "partial"
    return dict(status=status, checks=checks, animations=animations, problems=problems)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    report = verify_links(parser.parse_args().game)
    output = ROOT / "Saved/AudioLinks.json"
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"EDEN_AUDIO_LINKS status={report['status']} checks={len(report['checks'])}")
