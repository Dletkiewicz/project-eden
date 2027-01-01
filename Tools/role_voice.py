"""Prepare optional Polish spoken confirmations from the supplied local bank."""
import io
import shutil
import subprocess
import wave
import zlib
from pathlib import Path
try:
    from .eden_audio import read_bank
except ImportError:
    from eden_audio import read_bank

BANK = "Dialogue/Guidance.sad"
ROLES = {"RoleFarm": (5, "01"), "RoleWood": (7, "03"),
         "RoleFish": (10, "06"), "RoleFamily": (11, "07")}


def prepare_voice(audio, root):
    country = audio.parent / "country.txt"
    bank = audio / BANK
    if not country.is_file() or country.read_text(encoding="ascii", errors="ignore").splitlines()[:1] != ["PL"]:
        return [], None
    if not bank.is_file():
        return [], None
    ffmpeg = shutil.which("ffmpeg") or next(iter((root / "Saved/FilmTools").rglob("ffmpeg*.exe")), None)
    if not ffmpeg:
        print("EDEN_ROLE_VOICE unavailable: FFmpeg missing")
        return [], None
    cache = root / "Saved/RoleVoice"
    cache.mkdir(parents=True, exist_ok=True)
    size = bank.stat().st_size
    groups = []
    with bank.open("rb") as stream:
        samples, _ = read_bank(stream, size)
        rows = {r["id"]: r for r in samples}
        for event, (i, suffix) in ROLES.items():
            row = rows.get(i)
            if not row or row["name"] != "HELP_TEXT_DISCIPLE_GOOD_" + suffix or row["codec"] != "mp2":
                print(f"EDEN_ROLE_VOICE skip {event}: unknown revision")
                continue
            stream.seek(row["offset"])
            original = stream.read(row["length"])
            filename = event + ".wav"
            output = cache / filename
            subprocess.run([str(ffmpeg), "-hide_banner", "-loglevel", "error", "-y",
                            "-f", "wav", "-i", "pipe:0", "-map", "0:a:0", "-c:a", "pcm_s16le",
                            "-ar", "22050", "-ac", "1", str(output)], input=original, check=True)
            data = output.read_bytes()
            with wave.open(io.BytesIO(data), "rb") as w:
                if w.getnchannels() != 1 or w.getsampwidth() != 2 or w.getframerate() != 22050 or not 0 < w.getnframes() < 22050*10:
                    raise ValueError(f"Invalid voice cache {event}")
            groups.append(dict(event=event, bank=BANK, bytes=size, clips=[
                dict(id=i, offset=row["offset"], length=row["length"], crc=zlib.crc32(original),
                     decoded=filename, decodedCrc=zlib.crc32(data))]))
    print(f"EDEN_ROLE_VOICE loaded={len(groups)}")
    return groups, cache.as_posix()
