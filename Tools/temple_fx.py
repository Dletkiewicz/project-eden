"""Read the supplied citadel effect atlases as top-down, straight RGBA8."""
import math
import struct
import zlib
from zipfile import ZipFile

if __package__:
    from . import props, temple_mesh, temple_skin
else:
    import props
    import temple_mesh
    import temple_skin


def _plane(z: ZipFile, path: str, length: int) -> bytes:
    info = z.getinfo(path)
    props.require(info.file_size == length, f"effect texture size for {path}")
    return z.read(info)


def _page(z: ZipFile, path: str, side: int = 256, *, has_alpha: bool = True) -> tuple[int, bytes]:
    count = side * side
    rgb = _plane(z, path, count * 3)
    rgba = bytearray(count * 4)
    for channel in range(3):
        rgba[channel::4] = rgb[channel::3]
    # The light map has no alpha file. Its black pixels contribute nothing in additive mode.
    rgba[3::4] = _plane(z, path[:-4] + "a.raw", count) if has_alpha else b"\xff" * count
    return side, bytes(rgba)


def _ring(z: ZipFile) -> tuple[int, bytes]:
    # The band is a single quad with an embedded ARGB4444 atlas. Its UVs select
    # the upper left 64x64 tile, with a small inset on each edge.
    raw = temple_skin._entry(z, "Data/Spells/Meshes/Power_Up_Band.L3d", 1 << 20)
    texture, rgba = temple_skin._embedded(raw)
    parts = temple_mesh.parse(raw)
    props.require(len(parts) == 1 and parts[0]["texture"] == texture, "power band skin")
    uv = {(round(v[3] * 256), round(v[4] * 256)) for v in parts[0]["vertices"]}
    props.require(uv == {(0, 0), (64, 0), (0, 64), (64, 64)}, "power band UVs")
    return 64, b"".join(rgba[row * 1024:row * 1024 + 256] for row in range(64))


def pages(z: ZipFile) -> dict[str, tuple[int, bytes]]:
    """Retain the original grids so FileOffset and animated frame indices stay valid."""
    return {
        "beam": _page(z, "Data/Textures/S_Beam.raw"),
        "sprites": _page(z, "Data/Textures/S_SpriteSheet1.raw"),
        "mana": _page(z, "Data/Textures/S_SpriteSheet2.raw"),
        # SF_VolFXCitadel specifies a material index only. The first volume map is inferred.
        "volume": _page(z, "Data/Textures/S_VolLight.raw"),
        "ground": _page(z, "Data/Spells/LightMaps/S_Lightmap.RAW", 144, has_alpha=False),
        "ring": _ring(z),
    }


def _properties(z: ZipFile, effect: str) -> dict:
    entry = z.getinfo(f"Data/Spells/ZSpellFiles/SF_{effect}_txt.zzz")
    props.require(4 < entry.file_size <= 65536, "effect file length")
    data = z.read(entry)
    length, = struct.unpack_from("<I", data)
    props.require(0 < length <= 65536, "effect payload length")
    stream = zlib.decompressobj()
    try:
        text = stream.decompress(data[4:], length + 1)
    except zlib.error as exc:
        raise ValueError("invalid effect data") from exc
    props.require(stream.eof and not stream.unused_data and len(text) == length, "effect stream")
    result = {}
    instance = None
    for line in text.decode("latin1").splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "BEGINCLASS" and len(fields) == 3:
            instance = fields[2]
        elif fields[0] == "ENDCLASS":
            instance = None
        elif fields[0] == "PROPERTY" and instance and len(fields) == 4:
            result[instance, fields[1]] = fields[3]
    return result


def settings(z: ZipFile) -> tuple[float, ...]:
    """EDCT0003 order. Read the emitter inputs, never execute a spell script."""
    volume = _properties(z, "VolFXCitadel")
    heal = _properties(z, "HealChakraOnHolder")
    mana = _properties(z, "ManaPathNew")
    spark = _properties(z, "SpellSelection")
    beam = _properties(z, "SimpleBeamCitadel")
    for effect, creator, cell, count in (
            (heal, "ParticleSpriteCreator0", 57, 7),
            (mana, "ParticleSpriteCreatorGood", 40, 8),
            (spark, "ParticleSpriteCreator_Spark", 48, 8)):
        props.require(int(effect[creator, "FileOffset"]) == cell and
                      int(effect[creator, "NumFrames"]) == count, "unexpected effect atlas")
    values = (
        *(volume["UR_VolFXOnObject0", k] for k in ("AnimSpeedU", "AnimSpeedV", "TextFracU", "TextFracV")),
        heal["UpdateRuleRotatePrincipalAxis0", "AngularVel"], heal["UR_HealInHand0", "WiggleFreq"],
        heal["ParticleSpriteCreator0", "ColorA"], heal["ParticleSpriteCreator1", "ColorA"],
        mana["UR_ManaPathNew0", "TimeToTravel"], mana["ParticleSpriteCreatorGood", "FrameRate"],
        mana["ParticleSpriteCreatorGood", "ColorA"], spark["ParticleSpriteCreator_Spark", "FrameRate"],
        spark["UR_WillowWisp_HandGlow", "DieAge"], spark["AR_FadeAlpha_HandGlow", "StartAlpha"],
        *(beam["UR_Plasma0", k] for k in ("SpeedV", "WiggleFreq", "WiggleSpeed")),
        *(beam["ParticleChainCreator0", k] for k in ("ColorA", "InitialScale", "NumTexturesForWholeChain")))
    values = tuple(map(float, values))
    props.require(all(math.isfinite(x) and abs(x) <= 255 for x in values) and
                  min(values[8], values[9], values[11], values[12]) > .01, "effect parameters")
    return values


def cast_settings(z: ZipFile) -> tuple[float, ...]:
    """EDCT0004. Read the grain emitter, healing impact and in-hand orbit."""
    pour = _properties(z, "Food")
    heal = _properties(z, "HealChakra")
    hand = _properties(z, "HealChakraInHand")
    for effect, creator, start, count in (
            (pour, "ParticleSpriteCreator_Grain", 0, 32),
            (heal, "ParticleSpriteCreator1", 57, 7),
            (hand, "ParticleSpriteCreator0", 57, 7),
            (hand, "ParticleSpriteCreator1", 57, 7)):
        props.require(effect[creator, "TextureFileName"].endswith(r"\S_SpriteSheet1.raw")
                      and int(effect.get((creator, "FileOffset"), 0)) == start
                      and int(effect[creator, "NumFrames"]) == count, "cast atlas layout")
    props.require(hand["UR_FollowLocalHand0", "UseGraspPos"] == "1", "spell grip")
    values = tuple(map(float, (
        *(pour["UR_HandSprinkle0", key] for key in ("TotalTime", "HeightToRaise", "AngleToRaise")),
        pour["UpdateRuleGravity0", "Gravity"], pour["ParticleSpriteCreator_Grain", "FrameRate"],
        pour["UR_WillowWisp_HandGlow", "MaxAtoms"], pour["UR_ChangeScale0", "StartScale"],
        pour["UR_ChangeScale0", "StopScale"],
        *(heal["UR_HealSpellChakra0", key] for key in ("AtomAgeMaxAlpha", "AtomAgeZeroAlpha", "MaxAlpha")),
        heal["ConstFloatProvider0", "ConstValue"], heal["UpdateRuleRotatePrincipalAxis2", "AngularVel"],
        hand["CreateRuleSphere0", "NumAtoms"], hand["UpdateRuleRotatePrincipalAxis0", "AngularVel"],
        hand["UR_HealInHand0", "WiggleFreq"])))
    props.require(all(math.isfinite(x) and .001 < x <= 255 for x in values)
                  and values[8] < values[9] and values[5] <= 64 and values[13] <= 16, "cast parameters")
    return values
