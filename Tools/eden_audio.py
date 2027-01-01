"""Index a user's local SAD banks without extracting or transcoding recordings."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path, PureWindowsPath
import struct

if __package__:
    from . import inventory, terrain
else:
    import inventory
    import terrain

WAVES = "LHAudioWaveData"
TABLE = "LHAudioBankSampleTable"
INFO = "LHFileSegmentBankInfo"
ROW = 640
UNSET = 0xFFFFFFFF
FORMAT = struct.Struct("<HHIIHH")
RUNTIME_BANKS = {"sfx/game/ingame.sad", "sfx/game/editor.sad", "dialogue/villagers.sad"}


def _read(stream, offset, length):
    stream.seek(offset)
    data = stream.read(length)
    if len(data) != length:
        raise ValueError("truncated bank")
    return data


def _mp2(stream, start, size, rate, channels):
    # This release uses constant-size MPEG-2 Layer II frames, including
    # unwrapped rows whose table format describes the decoded PCM.
    if size < 4:
        raise ValueError("truncated MPEG frame")
    header = _read(stream, start, 4)
    if header[0] != 255 or header[1] & 254 != 244:
        raise ValueError("unsupported payload")
    kbps = (0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0)[header[2] >> 4]
    hz = (22050, 24000, 16000, 0)[(header[2] >> 2) & 3]
    if not kbps or hz != rate or channels != (1 if header[3] >> 6 == 3 else 2):
        raise ValueError("invalid MPEG format")
    block = 144000 * kbps // hz + ((header[2] >> 1) & 1)
    if size % block or _read(stream, start + size - block, 3) != header[:3]:
        raise ValueError("invalid MPEG extent")
    return size // block * 1152


def _wave(stream, start, length, table_format):
    if length < 12:
        raise ValueError("truncated sample")
    tag, channels, hz, byte_rate, align, bits = FORMAT.unpack(table_format)
    if channels not in (1, 2) or not 8000 <= hz <= 96000:
        raise ValueError("invalid channels or rate")
    magic, declared, form = struct.unpack("<4sI4s", _read(stream, start, 12))
    if magic != b"RIFF":
        frames = _mp2(stream, start, length, hz, channels)
        return dict(codec="mp2", rate=hz, channels=channels, bits=0, frames=frames,
                    dataOffset=start, dataLength=length)
    limit = start + 8 + declared
    if form != b"WAVE" or not 0 <= length - 8 - declared <= 2:
        raise ValueError("invalid RIFF size or type")
    parts = {}
    cursor = start + 12
    while cursor < limit:
        if limit - cursor < 8:
            raise ValueError("truncated WAVE chunk")
        key, size = struct.unpack("<4sI", _read(stream, cursor, 8))
        cursor += 8
        # Some MPEG encoders count an odd-sized payload but not its internal
        # pad byte in RIFF.dwSize. Permit the final LIST to use that byte
        # only if it ends exactly at the outer bank record boundary.
        if (key == b"LIST" and tag == 80 and parts.get(b"data", (0, 0))[1] & 1
                and cursor + size == limit + 1 == start + length):
            limit += 1
        if size > limit - cursor:
            raise ValueError("WAVE chunk exceeds sample")
        if key in (b"fmt ", b"data", b"fact", b"smpl"):
            if key in parts:
                raise ValueError("duplicate WAVE chunk")
            parts[key] = (cursor, size)
        cursor += size
        # Some MPEG clips omit the final odd-byte pad within the RIFF size.
        if cursor < limit:
            cursor += size & 1
    fmt, fmt_size = parts.get(b"fmt ", (0, 0))
    payload, size = parts.get(b"data", (0, 0))
    if not payload or fmt_size < FORMAT.size or _read(stream, fmt, FORMAT.size) != table_format:
        raise ValueError("missing WAVE data or inconsistent format")
    if tag == 1 and bits == 16 and align == channels * 2 and byte_rate == align * hz and not size % align:
        codec, frames = "pcm", size // align
    elif tag in (2, 80):
        fact, fact_size = parts.get(b"fact", (0, 0))
        if fact_size < 4:
            raise ValueError("missing compressed frame count")
        frames, = struct.unpack("<I", _read(stream, fact, 4))
        if tag == 2:
            if bits != 4 or fmt_size < 22 or align < 7 * channels or size % align:
                raise ValueError("invalid Microsoft ADPCM block")
            extra, per_block, coeffs = struct.unpack("<HHH", _read(stream, fmt + 16, 6))
            if (not coeffs or extra != 4 + coeffs * 4 or fmt_size < 18 + extra
                    or per_block != 2 + (align - channels * 7) * 2 // channels):
                raise ValueError("invalid Microsoft ADPCM format")
            codec, capacity = "msadpcm", size // align * per_block
        else:
            codec, capacity = "mp2", _mp2(stream, payload, size, hz, channels)
        if not 0 < frames <= capacity:
            raise ValueError("invalid compressed frame count")
    else:
        raise ValueError("unsupported or malformed WAVE format")
    result = dict(codec=codec, rate=hz, channels=channels, bits=bits, frames=frames,
                  dataOffset=payload, dataLength=size)
    if b"smpl" in parts:
        position, count = parts[b"smpl"]
        if count < 36:
            raise ValueError("truncated loop metadata")
        loops, = struct.unpack("<I", _read(stream, position + 28, 4))
        if loops > 1 or 36 + loops * 24 > count:
            raise ValueError("unsupported loop table")
        if loops:
            mode, first, last = struct.unpack("<III", _read(stream, position + 40, 12))
            if mode or not first <= last < frames:
                raise ValueError("invalid loop points")
            result.update(loopStart=first, loopEnd=last)
    return result


def _sample(stream, row, sample_id, base, span, sources):
    number, source, length, offset = struct.unpack_from("<4I", row, 260)
    if number != sample_id + 1 or not source or not length or offset + length > span:
        raise ValueError("invalid sample ID or range")
    # Repeated atmosphere variants and effects can reuse a previous
    # recording. The row ID identifies the event, not the physical extent.
    extent = (offset, length, row[292:308])
    if source != number and sources.get(source) != extent:
        raise ValueError("inconsistent sample alias")
    name = row[:260].partition(b"\0")[0]
    if not name or len(name) == 260:
        raise ValueError("invalid sample name")
    stem = PureWindowsPath(name.decode("cp1252")).stem
    start = base + offset
    meta = _wave(stream, start, length, row[292:308])
    if source == number:
        sources[number] = extent
    if meta["dataLength"] == 0:
        if stem.lower() == "null":
            return None
        raise ValueError("empty recording")
    first, last = struct.unpack_from("<II", row, 312)
    # Bank cue regions can mark subranges for editing. A region alone
    # does not prove that the sample was played as a loop.
    if (first, last) != (UNSET, UNSET):
        if not first <= last < meta["frames"]:
            raise ValueError("invalid cue region")
        meta.update(regionStart=first, regionEnd=last)
    return dict(id=sample_id, name=stem, offset=start, length=length, **meta)


def read_bank(stream, size):
    if stream.read(8) != b"LiOnHeAd":
        raise ValueError("invalid bank signature")
    sections = {}
    for key, length in inventory.directory(stream, size):
        if not key or key in sections:
            raise ValueError("empty or duplicate section name")
        sections[key] = (stream.tell(), length)
    if not {INFO, WAVES, TABLE} <= sections.keys():
        raise ValueError("missing bank section")
    base, span = sections[WAVES]
    start, length = sections[TABLE]
    if not sections[INFO][1] or not span or length < 4:
        raise ValueError("truncated bank sections")
    count, secondary = struct.unpack("<HH", _read(stream, start, 4))
    if not count or count * ROW + 4 != length or secondary not in (0, count):
        raise ValueError("unexpected record count or size")
    samples, empty, rejected = [], [], []
    sources = {}
    for i in range(count):
        row = _read(stream, start + 4 + i * ROW, ROW)
        if not any(row):
            empty.append(i)
            continue
        try:
            sample = _sample(stream, row, i, base, span, sources)
        except ValueError as exc:
            rejected.append(dict(id=i, reason=str(exc)))
        else:
            if sample is None:
                empty.append(i)
            else:
                samples.append(sample)
    audit = dict(sections=list(sections), rows=count, empty=empty, rejected=rejected,
                 codecs=Counter(s["codec"] for s in samples), indexed=len(samples))
    return samples, audit


def collect(game):
    base = game / "Audio"
    if not base.is_dir():
        return dict(version=1, banks=[]), dict(version=1, banks=[], warning="missing Audio directory")
    banks, reports = [], []
    for path in sorted(base.rglob("*.sad")):
        if not path.is_file() or path.is_symlink() or not path.resolve().is_relative_to(base.resolve()):
            continue
        relative = path.relative_to(base).as_posix()
        try:
            with path.open("rb") as stream:
                size = os.fstat(stream.fileno()).st_size
                samples, report = read_bank(stream, size)
        except (OSError, ValueError) as exc:
            reports.append(dict(path=relative, error=exc.strerror if isinstance(exc, OSError) else str(exc)))
            continue
        reports.append(dict(path=relative, **report))
        if relative.lower().startswith("sfx/atmos/") or relative.lower() in RUNTIME_BANKS:
            banks.append(dict(path=relative, bytes=size, samples=samples))
    return dict(version=1, banks=banks), dict(version=1, banks=reports)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=terrain.GAME)
    index, audit = collect(parser.parse_args().game)
    warnings = sum(len(b.get("rejected", [])) + int("error" in b) for b in audit["banks"])
    for name, value in (("Saved/AudioAudit.json", audit), ("Saved/AudioIndex.json", index)):
        target = terrain.ROOT / name
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_text(json.dumps(value, indent=2 if value is audit else None, allow_nan=False) + "\n",
                          encoding="utf-8")
    print(f'EDEN_AUDIO_INDEX banks={len(audit["banks"])} selected={len(index["banks"])} '
          f'samples={sum(len(b["samples"]) for b in index["banks"])} rejected={warnings}')
    if not any(b["samples"] for b in index["banks"]):
        print("EDEN_AUDIO_INDEX warning=no usable runtime recordings")


if __name__ == "__main__":
    main()
