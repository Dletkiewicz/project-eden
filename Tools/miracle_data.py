"""Land 1 prayer and base miracle parameters. Reads data only; see Docs/MiracleData.md."""
import math
from pathlib import Path
import struct

from belief_audit import INFO_HASH, verify
from fidelity import commands


def _plan(rows):
    # The spell grant is an Eden tutorial decision, not a CREATE_TOWN_SPELL in Land 1.
    plans = []
    towns = {}
    for op, args in rows:
        if op == "CREATE_TOWN":
            town = int(args[0])
            if town in towns:
                raise ValueError("Duplicate settlement declaration")
            towns[town] = args[2], int(args[3]), args[4]
        elif op == "CREATE_PLANNED_CITADEL" and args[3] == "PLAYER_ONE":
            plans.append(args)
    if len(plans) != 1:
        raise ValueError("Expected one player temple plan on Land 1")
    town, position, _, _, yaw, _ = plans[0]
    if towns.get(int(town)) != ("PLAYER_ONE", 7, "NORSE"):
        raise ValueError("Temple must belong to the player's Norse settlement")
    x, y = map(float, position.split(","))
    if not math.isfinite(x) or not math.isfinite(y):
        raise ValueError("Invalid temple coordinates")
    return dict(townId=int(town), x=x, y=y, yaw=int(yaw))


def _parameters(info):
    verify(info, INFO_HASH, "info.dat")
    # Absolute disk positions for the verified base campaign, including the 44-byte header.
    def f32(at):
        return struct.unpack_from("<f", info, at)[0]

    def u32(at):
        return struct.unpack_from("<I", info, at)[0]

    def record(start, width, index, label_offset, label):
        at = start + width * index
        if not info.startswith(label + b"\0", at + label_offset):
            raise ValueError(f"Unexpected record at {at}")
        return at

    site = record(72972, 336, 7, 8, b"Norse Worship Site")
    heal = record(4400, 268, 10, 36, b"HEAL")
    food = record(4400, 268, 14, 36, b"FOOD")
    heal_seed = record(15656, 384, 7, 8, b"HEAL")
    food_seed = record(15656, 384, 3, 8, b"FOOD")
    if (u32(food_seed+276), u32(heal_seed+276)) != (14, 10) or u32(food_seed+240) != u32(heal_seed+240):
        raise ValueError("Base spells do not match gesture records")

    # SPELL_SEEDS field +304 links the held object, not the altar icon.
    if (u32(food_seed+304), u32(heal_seed+304)) != (534, 310):
        raise ValueError("Unexpected in-hand meshes")

    # MAGIC_FOOD_INFO has two variants. +76/+80/+84 are inferred per-landing fields.
    resource = 1092
    if u32(resource) != 14 or u32(resource+72) != 0:
        raise ValueError("Base food resource mismatch")
    # Only export a single cross-tribe modifier if every villager type agrees.
    villagers = [141244 + 916 * i for i in range(84)]
    health = {f32(at + offset) for at in villagers for offset in (136, 140)}
    chant = {f32(at + 636) for at in villagers}
    if len(health) != 1 or len(chant) != 1:
        raise ValueError("Villager records require per-type prayer or healing")

    return dict(
        prayerRate=f32(site+308), maxDancers=u32(site+316),
        manaBase=f32(site+320), manaPerDancer=f32(site+324),
        chantLifeRate=chant.pop(),
        foodHandMesh=u32(food_seed+304), healHandMesh=u32(heal_seed+304),
        healCost=f32(heal+104), healRadius=f32(heal+28),
        healAmount=f32(heal+12), healDuration=f32(heal+88),
        healVillagerMultiplier=health.pop(),
        foodCost=f32(food+104), foodAmount=u32(resource+76),
        foodLater=u32(resource+80), foodManaPerUnit=u32(resource+84),
        spellGesture=u32(food_seed+240), foodGesture=u32(food_seed+244),
        healGesture=u32(heal_seed+244), selectionTimeout=f32(559200+12),
    )


def read_miracles(game: Path) -> dict:
    """Return raw map coordinates and base parameters, without applying any simulation."""
    scripts = game / "Scripts"
    return _plan(commands(scripts / "Land1.txt")) | _parameters((scripts / "info.dat").read_bytes())
