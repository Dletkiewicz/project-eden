"""Build a local reference index and audit the base campaign's cow parameters."""
import argparse
import json
import math
import re
import struct
from pathlib import Path

from belief_audit import INFO_HASH, verify
from terrain import GAME, ROOT


def cow_body(data):
    """Offsets on disk exclude the 16-byte in-memory GBaseInfo header."""
    verify(data, INFO_HASH, "info.dat")
    species = 1
    start = 48876 + 900 * species
    if data[start + 8:start + 21] != b"Cow creature\0":
        raise ValueError("Unexpected cow record")
    offsets = {
        "initialSize": 492, "initialEnergy": 500, "ageSeconds": 512, "growthMinutes": 516,
        "lowEnergy": 524, "exhaustionPerTurn": 528, "energyPerTurn": 544, "restPerTurn": 560,
        "walkFactor": 580, "runFactor": 584, "digest": 872,
    }
    positions = {key: start + offset for key, offset in offsets.items()}
    # Source IDs HUNGER_FROM_ENERGY and TIREDNESS_FROM_EXHAUSTION.
    positions["hungerThreshold"] = 443036 + 14 * 68 + 4 * species
    positions["tiredThreshold"] = 443036 + 22 * 68 + 4 * species
    values = {key: struct.unpack_from("<I" if key == "ageSeconds" else "<f", data, position)[0]
              for key, position in positions.items()}
    return dict(sha256=INFO_HASH, species=species, record=start, offsets=positions, values=values)


def cow_learning(data):
    """Audit the base campaign's spell and mimic rows. See Docs/CreatureLearningData.md."""
    verify(data, INFO_HASH, "info.dat")
    species = 1
    body = 48876 + 900 * species
    balance = 64176 + 92 * species
    if not data.startswith(b"Cow creature\0", body + 8):
        raise ValueError("Unexpected cow record")
    # CREATURE_BALANCE, not the older default in CREATURE_INFO.
    factor = struct.unpack_from("<f", data, balance + 84)[0]
    spells = {}
    for index, name in ((10, "Heal"), (14, "Food")):
        at = 450044 + 96 * index
        if not data.startswith(name.encode("ascii") + b"\0", at):
            raise ValueError(f"Unexpected learning record at {at}")
        base, stage = struct.unpack_from("<I8xI", data, at + 68)
        # Round the product once as float32. Keeping 15 * float32(2.2)
        # in double precision would introduce a spurious twelfth lesson.
        threshold = struct.unpack("<f", struct.pack("<f", base * factor))[0]
        spells[name] = dict(id=index, record=at, base=base, minStage=stage,
                            threshold=threshold, estimatedShowsOnLearningLeash=math.ceil(threshold / 3))

    mimic = {}
    for index, name in ((1, "Cast magic food in worship site"), (3, "Cast magic food in storage pit"),
                        (42, "Heal")):
        at = 454076 + 176 * index
        if not data.startswith(name.encode("ascii") + b"\0", at):
            raise ValueError(f"Unexpected mimic record at {at}")
        priority, leash, notice, action = struct.unpack_from("<fIII", data, at + 128)
        mimic[str(index)] = dict(record=at, priority=priority, requiresLearningLeash=bool(leash),
                                 noticeAction=notice, firstAction=action)
    return dict(species=species, multiplierOffset=balance + 84, multiplier=factor,
                spells=spells, mimic=mimic)


def variant(meshes, base, name):
    stems = (base.rsplit("_", 1)[0], base)
    matches = {meshes[key] for stem in stems for suffix in ("", "2")
               if (key := f"{stem}_{name}{suffix}") in meshes}
    if len(matches) > 1:
        raise ValueError(f"Ambiguous {name} variant for {base}")
    return next(iter(matches), None)


def help_index(lines):
    # Keep one-based line numbers. Do not copy dialogue, format strings or voices.
    result = {}
    for number, line in enumerate(lines, 1):
        match = re.match(r'\s*ADD_TEXT\([^"]*"HELP_TEXT_([A-Z0-9_]+)"', line)
        if not match:
            continue
        key = match[1]
        if key.startswith(("CREATURE_", "NEW_DEVELOPMENT_STAGE_", "NEWEST_GET_CREATURE_",
                           "NEW_TEMPLE_WELCOME_")) or "LEASH" in key or key in {
                "DYK_20", "DYK_41", "DYK_68", "DYK_75", "DYK_77", "DYK_100",
                "DYK_108", "DYK_109", "DYK_111"}:
            result.setdefault(key, []).append(number)
    if not result:
        raise ValueError("No matching help identifiers")
    return result


def model_index(files):
    meshes = {Path(p).stem.lower(): p for p, item in files.items()
              if p.lower().startswith("data/creaturemesh/") and item.get("l3d0")}
    result = []
    for path, entry in files.items():
        if not path.lower().startswith("data/ctr/") or not path.lower().endswith(".cbn"):
            continue
        base = entry["mesh"].lower()
        # Candidate names only. A matching name cannot validate the rig or vertex order.
        variants = {name: variant(meshes, base, name)
                    for name in ("good", "evil", "fat", "thin", "strong", "weak")}
        result.append(dict(container=path, binary=entry["binary"], spec=entry["spec"],
                           specFound=entry["spec_found"], base=meshes.get(base), variants=variants))
    return result


def research(game):
    saved = ROOT / "Saved"
    inventory = json.loads((saved / "Inventory.json").read_text(encoding="utf-8"))
    audio = json.loads((saved / "AudioAudit.json").read_text(encoding="utf-8"))
    if inventory["errors"]:
        raise ValueError("Resolve inventory errors before indexing")
    files = {f["path"]: f for f in inventory["files"]}
    source = "Scripts/InfoScript2.txt"
    path = game / source
    if path.is_symlink() or path.parent.is_symlink() or path.parent.is_junction():
        raise ValueError("Redirected help source")
    if path.stat().st_size != files[source]["bytes"]:
        raise ValueError("Refresh the inventory for this installation")
    with path.open(encoding="utf-16") as stream:
        help_lines = help_index(stream)
    banks = {b["path"]: b["indexed"] for b in audio["banks"]
             if b["path"].lower().startswith("sfx/creature/")}
    if not banks or any("Audio/" + bank not in files for bank in banks):
        raise ValueError("Check the inventory against the audio audit")
    related = [p for p in files if p.lower().startswith(
        ("data/misc/leash.", "data/textures/leash", "data/ctrspec", "scripts/dance/creature"))]
    info = (game / "Scripts/info.dat").read_bytes()
    return dict(version=2, helpSource=source, helpLines=help_lines, models=model_index(files),
                indexedRowsByBank=banks, related=related,
                cowBody=cow_body(info), cowLearning=cow_learning(info))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    report = research(parser.parse_args().game)
    output = ROOT / "Saved/CreatureResearch.json"
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{len(report['models'])} model families, {len(report['indexedRowsByBank'])} banks, "
          f"{len(report['helpLines'])} help identifiers. See Saved/CreatureResearch.json")
