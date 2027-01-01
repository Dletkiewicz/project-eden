"""Bind only verified source rows to Eden events. No encoded or decoded audio export."""
import argparse
import io
import json
from pathlib import Path
import zipfile
import zlib

if __package__:
    from .eden_audio import read_bank
    from .terrain import GAME, ROOT
    from .audio_links import verify_links
    from .role_voice import prepare_voice
else:
    from eden_audio import read_bank
    from terrain import GAME, ROOT
    from audio_links import verify_links
    from role_voice import prepare_voice

GAME_SFX = "SFX/Game/InGame.sad"
SPELLS = "SFX/Game/spells.sad"
SPELL_DIALOGUE = "Dialogue/SpellDialogue.sad"
# SF_HealChakra and SF_Food resolve via SoundAction.h and the spell bank's
# wave table to actions 58/59. S_HealChakra belongs to action 65 instead.
# The selection scripts contain no cue timing. The InGame rows are named
# samples, while SpellDialogue contains the complete spoken announcements.
MIRACLES = [
    ("MiracleHeal", SPELLS, 17, 17, "S_Heal", "base healing"),
    ("MiracleFood", SPELLS, 18, 18, "S_SprinkleFood", "food shower"),
    ("MiracleSelect", GAME_SFX, 41, 41, "G_ClickOnSpell_01", "spell selection"),
    ("MiracleFail", GAME_SFX, 36, 36, "G_SpellCastFailure", "invalid spell cast"),
    ("MiracleCharge", GAME_SFX, 134, 134, "G_WorshipDrain_01", "prayer energy transfer"),
    ("MiracleReady", GAME_SFX, 34, 34, "G_SpellPowerUpBand", "power-up band"),
    ("MiracleGesture", GAME_SFX, 35, 35, "G_SpellGestureRecognise", "recognized spell gesture"),
    ("MiracleCancel", GAME_SFX, 118, 118, "G_ShakeHand_01", "dismiss spell from hand"),
    ("MiracleFoodVoice", SPELL_DIALOGUE, 4, 4, "HELP_TEXT_ANNOUNCER_VOICE_FOOD_01", "food announcement"),
    ("MiracleHealVoice", SPELL_DIALOGUE, 6, 6, "HELP_TEXT_ANNOUNCER_VOICE_HEAL_01", "healing announcement"),
]
WORLD = "SFX/Game/editor.sad"
LAND = "SFX/Atmos/country.sad"
OCEAN = "SFX/Atmos/ocean.sad"
SHORE = "SFX/Atmos/shore.sad"
HIGH = "SFX/Atmos/high.sad"

# Zero-based rows. Check both row and stem to reject reordered revisions.
# The same stem can be present in several contexts, e.g. game vs. tutorial.
BINDINGS = [
    ("Menu", GAME_SFX, 158, 158, "G_MenuButton", "menu activation"),
    ("Land", GAME_SFX, 3, 8, "G_HandGrabLand_", "terrain drag"),
    ("Lift", GAME_SFX, 9, 9, "G_PickUpObject", "loose object pickup"),
    ("Child", GAME_SFX, 179, 185, "G_PickUpChild_", "child pickup"),
    ("Man", GAME_SFX, 186, 192, "G_PickUpMan_", "man pickup"),
    ("Woman", GAME_SFX, 193, 199, "G_PickUpWoman_", "woman pickup"),
    ("Uproot", GAME_SFX, 31, 33, "G_TreeBreak_", "root detachment"),
    ("Fell", GAME_SFX, 30, 30, "G_TreeFall_", "finished tree harvest"),
    ("Tap", GAME_SFX, 129, 132, "G_RockTap_", "tap split"),
    ("Water", GAME_SFX, 98, 107, "G_HandInWater_", "moving pointer enters water"),
    ("Gift", GAME_SFX, 85, 90, "G_PileWood_", "accepted tree delivery"),
    ("Wood", GAME_SFX, 91, 96, "G_PileWoodSmall_", "carrier deposits timber"),
    ("Food", GAME_SFX, 76, 81, "G_PileFoodSmall_", "carrier deposits food"),
    ("Chop", WORLD, 210, 219, "H_Axechop_", "axe contact"),
    ("Dig", WORLD, 248, 250, "H_DigPush_", "farmer soil contact"),
    ("Cast", WORLD, 252, 254, "H_FishCast_", "first cast"),
    ("Gravel", WORLD, 258, 267, "H_Footstep_Gravel_", "stony surface contact"),
    ("Grass", WORLD, 288, 297, "H_Footstep_Grass_", "grass contact"),
    ("Rustle", WORLD, 306, 316, "G_TreeRustle_", "nearby tree canopy"),
    ("Splash", WORLD, 388, 391, "G_BigSplash_", "large object enters water"),
    ("Fence", WORLD, 406, 411, "G_Crash_Fence_", "hard fence impact"),
    ("RockL", WORLD, 412, 421, "G_Rock_V_Ground_L_", "large rock impact"),
    ("RockM", WORLD, 422, 424, "G_Rock_V_Ground_M_", "medium rock impact"),
    ("RockS", WORLD, 425, 429, "G_Rock_V_Ground_S_", "small rock impact"),
    ("Rocks", WORLD, 430, 435, "G_Rock_V_Rock_", "rock pair contact"),
    ("Pebbles", WORLD, 436, 441, "G_Rock_V_Rock_", "small rock pair contact"),
    ("Trunk", WORLD, 442, 446, "G_Crash_Tree_L_", "large tree impact"),
    ("Branches", WORLD, 447, 454, "G_Crash_Tree_M_", "medium tree impact"),
    ("Inland", LAND, 0, 0, "garden", "country loop"),
    ("Bird", LAND, 1, 19, "bird", "country ambience"),
    ("Ocean", OCEAN, 0, 0, "oceanloop", "open water loop"),
    ("Wave", OCEAN, 1, 14, "wave", "wave lapping"),
    ("Shore", SHORE, 0, 0, "shoreloop", "coast loop"),
    ("Surf", SHORE, 1, 18, "shore", "coast ambience"),
    ("High", HIGH, 0, 0, "windconst", "elevated camera loop"),
    ("Wind", HIGH, 1, 7, "wind", "wind gust"),
]
APPROXIMATE = {"Uproot", "Gift", "Food", "Wood", "Fell", "High", "Wind", "Trunk",
               "Branches", "Gravel", "Grass", "RockS", "RockM", "RockL", "Splash", "Fence"}


def events(index, audio, bindings=BINDINGS):
    catalog = {bank["path"].casefold(): bank for bank in index["banks"]}
    result = []
    audit = []
    missing = []
    for key, path, first, last, prefix, context in bindings:
        bank = catalog.get(path.casefold())
        if not bank or not (audio / path).is_file() or (audio / path).stat().st_size != bank["bytes"]:
            missing.append(key)
            continue
        rows = {r["id"]: r for r in bank["samples"]}
        selected = []
        with (audio / path).open("rb") as stream:
            for i in range(first, last+1):
                row = rows.get(i)
                if (not row or not row["name"].casefold().startswith(prefix.casefold()) or
                        row["codec"] not in ("pcm", "msadpcm") or row["rate"] != 22050 or
                        row["channels"] not in (1, 2)):
                    missing.append(f"{key}/{i}")
                    continue
                start, size = row["offset"], row["length"]
                if start < 0 or not 44 <= size <= 2_000_000 or start+size > bank["bytes"]:
                    raise ValueError(f"{key} out of bounds")
                stream.seek(start)
                raw = stream.read(size)
                if len(raw) != size or raw[:4] != b"RIFF" or raw[8:12] != b"WAVE":
                    raise ValueError(f"{key} invalid WAVE")
                selected.append(dict(id=i, offset=start, length=size, crc=zlib.crc32(raw)))
        if selected:
            result.append(dict(event=key, bank=path, bytes=bank["bytes"], clips=selected))
            audit.append(dict(event=key, bank=path, context=context,
                              evidence="verified source row and sample name",
                              confidence="partial" if key in APPROXIMATE else "identified",
                              ids=[r["id"] for r in selected]))
    return result, audit, missing


def archive_miracles(archive, destinations):
    """Only add verified banks from the supplied archive. Never replace a different bank."""
    data = {}
    index = dict(banks=[])
    with zipfile.ZipFile(archive) as source:
        for name in (GAME_SFX, SPELLS, SPELL_DIALOGUE):
            entry = source.getinfo(name)
            if not 0 < entry.file_size <= 25_000_000:
                raise ValueError(f"Unexpected bank size for {name}")
            raw = data[name] = source.read(entry)
            samples, _ = read_bank(io.BytesIO(raw), len(raw))
            names = {r["id"]: r["name"] for r in samples}
            for key, path, i, _, stem, _ in MIRACLES:
                if path == name and names.get(i) != stem:
                    raise ValueError(f"Unexpected archive row for {key}")
            index["banks"].append(dict(path=name, bytes=len(raw), samples=samples))
    for folder in destinations:
        for name, raw in data.items():
            path = folder / name
            if path.exists() and path.read_bytes() != raw:
                raise ValueError(f"Existing bank differs: {path}")
    for folder in destinations:
        for name, raw in data.items():
            path = folder / name
            if not path.exists():
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(raw)
    groups, _, missing = events(index, destinations[0], MIRACLES)
    if missing:
        raise ValueError(f"Missing miracle audio: {missing}")
    return groups


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    parser.add_argument("--miracles-only", action="store_true", help="Extend installed archive audio from Music.zip")
    args = parser.parse_args()
    local = ROOT / "Content/Local"
    manifest = local / "AudioEvents.json"
    archive = ROOT / "Music.zip"
    targets = [ROOT / "Saved/ArchiveAudio", ROOT / "Builds/Windows/ProjectEden/Saved/ArchiveAudio"]
    if args.miracles_only:
        runtime = json.loads(manifest.read_text(encoding="utf-8"))
        if runtime["version"] != 1 or not targets[0].is_dir():
            raise ValueError("Install the archive audio set first")
        additions = archive_miracles(archive, [p for p in targets if p.is_dir()])
        keys = {g["event"] for g in additions}
        groups = [g for g in runtime["groups"] if g["event"] not in keys] + additions
        runtime["groups"] = groups
        manifest.write_text(json.dumps(runtime, indent=2)+"\n", encoding="utf-8")
        print(f"EDEN_ARCHIVE_SFX events={len(groups)} samples={sum(len(g['clips']) for g in groups)}")
        return
    folder = args.game.resolve() / "Audio"
    index = json.loads((ROOT / "Saved/AudioIndex.json").read_text(encoding="utf-8"))
    if index["version"] != 1:
        raise ValueError("Unsupported index version")
    links = verify_links(folder.parent)
    (ROOT / "Saved/AudioLinks.json").write_text(json.dumps(links, indent=2)+"\n", encoding="utf-8")
    groups, audit, missing = events(index, folder)
    for entry in audit:
        key = {"Rustle": "Tree", "Pebbles": "RocksSmall", "Dig": "DigPush"}.get(entry["event"], entry["event"])
        link = links["checks"].get(key)
        if link and link["status"] == "verified" and set(entry["ids"]) <= set(link["ids"]):
            entry["evidence"] = link["source"]
    local.mkdir(parents=True, exist_ok=True)
    voice, cache = prepare_voice(folder, ROOT)
    groups.extend(voice)
    if archive.is_file() and targets[0].is_dir():
        groups.extend(archive_miracles(archive, [p for p in targets if p.is_dir()]))
    runtime = dict(version=1, audioRoot=folder.as_posix(), groups=groups)
    if cache:
        runtime["voiceCacheRoot"] = cache
    (local / "AudioEvents.json").write_text(json.dumps(runtime, indent=2)+"\n", encoding="utf-8")
    report = dict(events=audit, missing=missing, links=links, unassigned={
        "gossip": "verified empty action list for this edition",
        "dialogue": "mission and help lines, no verified ordinary conversation",
        "music": "no verified music trigger for the currently simulated Land1 events",
        "harvest": "no verified harvest-specific sample",
        "split": "tap and impact are separate, no additional verified split sound",
        "weather": "outside scope"}, estimates="mix, perspective, loop boundaries, timing, intervals")
    report_path = ROOT / "Saved/AudioEvents.json"
    report_path.write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    scan_path = ROOT / "Saved/AudioAudit.json"
    if scan_path.exists():
        scan = json.loads(scan_path.read_text(encoding="utf-8"))
        if isinstance(scan, dict):
            scan["mapping"] = report
            scan_path.write_text(json.dumps(scan, indent=2)+"\n", encoding="utf-8")
    print(f"EDEN_AUDIO_INDEX events={len(groups)} samples={sum(len(g['clips']) for g in groups)} missing={missing}")


if __name__ == "__main__":
    main()
