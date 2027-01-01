"""Check hand cue timing against PCM from the user's local banks, in memory."""
import argparse
from array import array
import io
import json
import math
from pathlib import Path
import re
import wave

ROOT = Path(__file__).resolve().parents[1]
QA = ROOT / "Saved/AudioQA"


def read_left(source):
    with wave.open(source, "rb") as wav:
        if wav.getsampwidth() != 2 or wav.getnchannels() not in (1, 2):
            raise ValueError("Expected mono or stereo PCM16")
        samples = array("h", wav.readframes(wav.getnframes()))[::wav.getnchannels()]
        return wav.getframerate(), samples


def match(source, rate, recording, out_rate, expected):
    # The source plays at native pitch. Search a short window for the
    # strongest normalized correlation, then refine at full sample rate.
    size = int(min(.25, (len(source) - 1) / rate) * out_rate)
    template = []
    for i in range(size):
        x = i * rate / out_rate
        k = int(x)
        template.append(int(source[k] + (source[k+1]-source[k]) * (x-k)))
    base = max(0, round((expected-.12)*out_rate))
    audio = recording[base:round((expected+.22)*out_rate)+size].tolist()
    start, stop = 0, len(audio)-size
    if stop <= start:
        raise ValueError("Missing signal window")

    def best(interval, stride):
        ref = template[::stride]
        norm = math.sumprod(ref, ref)
        def score(t):
            part = audio[t:t+size:stride]
            return math.sumprod(ref, part) / math.sqrt(max(1, norm*math.sumprod(part, part)))
        return max((score(t), t) for t in interval)

    _, offset = best(range(start, stop, 2), 47)
    corr, offset = best(range(max(start, offset-5), min(stop, offset+6)), 1)
    return corr, (offset+base) / out_rate - expected


def check(mode, hz):
    config = json.loads((ROOT / "Content/Local/AudioEvents.json").read_text(encoding="utf-8"))
    groups = {g["event"]: g for g in config["groups"]}
    log = (QA / f"{mode}-Scene-{hz}.log").read_text(encoding="utf-8", errors="replace")
    with wave.open(str(QA / f"{mode}-{hz}.wav"), "rb") as wav:
        if wav.getnchannels() != 2 or wav.getsampwidth() != 2:
            raise ValueError("Expected stereo PCM16")
        rate = wav.getframerate()
        pcm = array("h", wav.readframes(wav.getnframes()))
    if any(pcm[43*rate:44*rate]):
        raise ValueError("World leaking into menu pause")
    for start, end in [(1, 2), (3, 4), (6, 7), (8, 9), (24, 25), (30, 30.75)]:
        for ch in (0, 1):
            segment = pcm[2*rate*start+ch:round(2*rate*end):2]
            if not segment or max(map(abs, segment)) < 32:
                raise ValueError(f"Missing ambience near {start}s on channel {ch}")
    if pcm[::2] == pcm[1::2]:
        raise ValueError("Unexpected mono mix")
    mixed = pcm[::2]
    pattern = r"EDEN_CUE t=([.0-9]+) name=(Uproot|Tap|Gift|Man|Woman|Child) row=(\d+)"
    events = re.findall(pattern, log)
    if len(events) != 4:
        raise ValueError("Expected four hand cues")
    gift = next(float(t) for t, name, _ in events if name == "Gift")
    # Check the two cuts just before the stock update, ignoring villagers' axes.
    chops = re.findall(r"EDEN_CUE t=([.0-9]+) name=(Chop) row=(\d+)", log)
    for delay in (1.08, .70):
        beat = min(chops, key=lambda event: abs(gift - float(event[0]) - delay))
        if abs(gift - float(beat[0]) - delay) > .04:
            raise ValueError(f"Missing cut {delay}s before delivery")
        events.append(beat)
    for t, name, row in events:
        group = groups[name]
        clip = next(c for c in group["clips"] if c["id"] == int(row))
        with (Path(config["audioRoot"]) / group["bank"]).open("rb") as stream:
            stream.seek(clip["offset"])
            original_rate, source = read_left(io.BytesIO(stream.read(clip["length"])))
        corr, delta = match(source, original_rate, mixed, rate, float(t))
        print(f"EDEN_TIMING mode={mode} fps={hz} cue={name} correlation={corr:.3f} deltaMs={delta*1000:.2f}")
        if corr < .65 or abs(delta) > .12:
            raise ValueError(f"{name} missing or out of sync")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mode", choices=["Editor", "Win64"], default="Win64")
    parser.add_argument("--fps", type=int, nargs="+", default=[60])
    args = parser.parse_args()
    for fps in args.fps:
        check(args.mode, fps)
