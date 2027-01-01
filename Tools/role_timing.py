"""Verify the role speech actually reaches the recorded stereo UE mix."""
import argparse
from pathlib import Path
from audio_timing import read_left, match

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--editor", action="store_true")
args = parser.parse_args()
base = ROOT if args.editor else ROOT / "Builds/Windows/ProjectEden"
rate, mixed = read_left(str(base / "Saved/AudioQA/Roles.wav"))
for i, role in enumerate(("Wood", "Farm", "Fish", "Family")):
    hz, source = read_left(str(ROOT / f"Saved/RoleVoice/Role{role}.wav"))
    corr, delta = match(source, hz, mixed, rate, .5+i*2.5)
    print(f"EDEN_ROLE_TIMING {role} correlation={corr:.3f} deltaMs={delta*1000:.2f}")
    if corr < .65 or abs(delta) > .12:
        raise ValueError(f"{role}: expected recorded speech missing or out of sync")
