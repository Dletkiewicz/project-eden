"""Synthetic records exercise the SAD indexer without game assets."""
from io import BytesIO
from pathlib import Path
import struct
import tempfile
import unittest

if __package__:
    from . import eden_audio as sad
else:
    import eden_audio as sad

PCM = struct.pack("<HHIIHH", 1, 1, 22050, 44100, 2, 16)


def chunk(name, body):
    return struct.pack("<4sI", name, len(body)) + body + bytes(len(body) % 2)


def wave(data=bytes(16), fmt=PCM, fact=None, tail=b""):
    body = b"WAVE" + chunk(b"fmt ", fmt)
    if fact is not None:
        body += chunk(b"fact", struct.pack("<I", fact))
    return chunk(b"RIFF", body + chunk(b"data", data) + tail)


def row(index, pos, size, fmt=PCM, name=b"Test", region=(0xffffffff, 0xffffffff)):
    record = bytearray(640)
    struct.pack_into("<260s4I", record, 0, b"private\\" + name + b".wav", index + 1, index + 1, size, pos)
    record[292:308] = fmt[:16]
    struct.pack_into("<II", record, 312, *region)
    return record


def section(name, body):
    return struct.pack("<32sI", name.encode("ascii"), len(body)) + body


def bank(data, *rows, extra=b"", secondary=0):
    table = struct.pack("<HH", len(rows), secondary) + b"".join(rows)
    return (b"LiOnHeAd" + section(sad.TABLE, table) + extra + section(sad.WAVES, data)
            + section(sad.INFO, b"synthetic"))


def parse(blob):
    return sad.read_bank(BytesIO(blob), len(blob))


class AudioIndexTests(unittest.TestCase):
    def test_section_order_aliases_and_absolute_payload(self):
        clip = wave()
        alias = row(1, 0, len(clip), name=b"Alias")
        struct.pack_into("<I", alias, 264, 1)
        blob = bank(clip, row(0, 0, len(clip)), alias,
                    secondary=2, extra=section("LHAudioWaveNumTable", b"optional"))
        sounds, audit = parse(blob)
        self.assertEqual([s["name"] for s in sounds], ["Test", "Alias"])
        self.assertEqual(audit["codecs"], {"pcm": 2})
        for sound in sounds:
            self.assertEqual(sound["offset"], blob.index(b"RIFF"))
            self.assertEqual(sound["dataOffset"], blob.index(b"RIFF") + 44)
            self.assertEqual((sound["frames"], sound["bits"], sound["dataLength"]), (8, 16, 16))
        struct.pack_into("<I", alias, 272, len(clip))
        sounds, audit = parse(bank(clip * 2, row(0, 0, len(clip)), alias))
        self.assertEqual(audit["rejected"][0]["id"], 1)
        self.assertEqual(len(sounds), 1)

    def test_container_errors(self):
        clip = wave()
        one = row(0, 0, len(clip))
        good = bank(clip, one)
        wrong_size = bytearray(good)
        struct.pack_into("<H", wrong_size, 44, 2)
        for invalid in [b"invalid!", good[:-1], good + b"x", good + section(sad.INFO, b"x"),
                        good.replace(sad.WAVES.encode(), b"x" * len(sad.WAVES)), wrong_size,
                        bank(clip, one, secondary=7)]:
            with self.assertRaises(ValueError):
                parse(invalid)

    def test_invalid_rows_and_placeholders_do_not_shift_ids(self):
        clip = wave()
        empty = wave(b"")
        n = len(clip)
        sounds, audit = parse(bank(clip + empty, bytes(640), row(1, n, len(empty), name=b"NULL"),
                                   row(2, n, len(empty) + 1), row(12, 0, n), row(4, 0, n)))
        self.assertEqual([s["id"] for s in sounds], [4])
        self.assertEqual(audit["empty"], [0, 1])
        self.assertEqual([r["id"] for r in audit["rejected"]], [2, 3])

    def test_riff_cannot_read_the_next_clip(self):
        clip = wave()
        bad = bytearray(clip)
        struct.pack_into("<I", bad, 40, 1000)
        n = len(bad)
        sounds, audit = parse(bank(bad + clip, row(0, 0, n), row(1, n, len(clip))))
        self.assertEqual(audit["rejected"][0]["id"], 0)
        self.assertEqual([s["id"] for s in sounds], [1])

    def test_format_mismatch_and_invalid_pcm(self):
        for fmt in (struct.pack("<HHIIHH", 1, 3, 22050, 132300, 6, 16),
                    struct.pack("<HHIIHH", 1, 1, 0, 0, 2, 16),
                    struct.pack("<HHIIHH", 1, 1, 22050, 44100, 0, 16)):
            clip = wave(fmt=fmt)
            self.assertFalse(parse(bank(clip, row(0, 0, len(clip), fmt=fmt)))[0])
            self.assertFalse(parse(bank(clip, row(0, 0, len(clip))))[0])

    def test_loop_is_distinct_from_cue_region(self):
        for start, end in [(0, 7), (0, 8), (2, 1)]:
            loop = bytes(28) + struct.pack("<8I", 1, 0, 0, 0, start, end, 0, 0)
            clip = wave(tail=chunk(b"smpl", loop))
            samples, _ = parse(bank(clip, row(0, 0, len(clip), region=(1, 4))))
            if end == 7:
                self.assertEqual((samples[0]["loopStart"], samples[0]["loopEnd"]), (0, 7))
                self.assertEqual((samples[0]["regionStart"], samples[0]["regionEnd"]), (1, 4))
            else:
                self.assertFalse(samples)
        clip = wave()
        self.assertFalse(parse(bank(clip, row(0, 0, len(clip), region=(2, 8))))[0])
        sound = parse(bank(clip, row(0, 0, len(clip), region=(2, 7))))[0][0]
        self.assertNotIn("loopStart", sound)

    def test_msadpcm_block_and_fact(self):
        fmt = struct.pack("<HHIIHHHHHhh", 2, 1, 22050, 11155, 512, 4, 8, 1012, 1, 256, 0)
        for length, count, valid in ((512, 1012, True), (511, 1000, False),
                                     (512, 1013, False), (512, None, False)):
            clip = wave(bytes(length), fmt, count)
            samples, _ = parse(bank(clip, row(0, 0, len(clip), fmt=fmt)))
            self.assertEqual(bool(samples), valid)
            if valid:
                self.assertEqual(samples[0]["codec"], "msadpcm")

    def test_mpeg_frame_boundaries_and_odd_padding(self):
        frame = bytes.fromhex("ff f4 80 c0") + bytes(413)
        fmt = struct.pack("<HHIIHH", 80, 1, 22050, 8000, 417, 0)
        clip = bytearray(wave(frame, fmt, 1152, chunk(b"LIST", b"info")))
        struct.pack_into("<I", clip, 4, len(clip) - 9)
        sounds, _ = parse(bank(clip, row(0, 0, len(clip), fmt=fmt)))
        self.assertEqual((sounds[0]["codec"], sounds[0]["dataLength"]), ("mp2", 417))
        samples, _ = parse(bank(frame * 2, row(0, 0, 834)))
        self.assertEqual(samples[0]["frames"], 2304)
        for payload in (frame[:-1], frame + bytes(417), bytes(417)):
            self.assertFalse(parse(bank(payload, row(0, 0, len(payload))))[0])

    def test_optional_install_and_selective_index(self):
        with tempfile.TemporaryDirectory() as root:
            game = Path(root)
            index, report = sad.collect(game)
            self.assertFalse(index["banks"])
            self.assertIn("warning", report)
            clip = wave()
            for name in ("SFX/Game/InGame.sad", "SFX/Game/editor.sad", "SFX/Atmos/test.sad",
                         "Dialogue/villagers.sad", "Music/test.sad", "SFX/Script/test.sad"):
                path = game / "Audio" / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(bank(clip, row(0, 0, len(clip))))
            (game / "Audio/Dialogue/bad.sad").write_bytes(b"bad")
            index, report = sad.collect(game)
            self.assertEqual(len(report["banks"]), 7)
            self.assertEqual(sum("error" in b for b in report["banks"]), 1)
            self.assertEqual(len(index["banks"]), 4)
            self.assertNotIn(root, str(index))
            self.assertNotIn("Music", str(index))


if __name__ == "__main__":
    unittest.main()
