"""Read local hh.HBN clips for the neutral hand skeleton."""
import hashlib
import math
import struct

from props import require

HAND_HASH = "e870e0048787b715c6f5ac6a808d70c737b49b1efaf3959f7962d7c45eaeaa6d"
SPEC_HASH = "1a55fe8259708d2c420013c7f10420d65f8d77104a4d9448127a87c093fb1fac"
ACTIONS = dict(idle="wiggle", point="point", grip="hold_above", drag="grip",
               hover="can_pickup", rotate="rotate", pitch="pitch", zoom="zoom",
               side="hold_side", fingers="hold_fingers")
LEGACY = ("idle", "point", "grip", "drag", "hover")


def rotate(bind, angles):
    """Apply a local Y-X-Z Euler delta to a column-major bind basis."""
    sx, sy, sz = map(math.sin, angles)
    cx, cy, cz = map(math.cos, angles)
    delta = (cy*cz + sy*sx*sz, cx*sz, -sy*cz + cy*sx*sz,
             -cy*sz + sy*sx*cz, cx*cz, sy*sz + cy*sx*cz,
             sy*cx, -sx, cy*cx)
    basis = tuple(sum(bind[3*k+i]*delta[3*j+k] for k in range(3))
                  for j in range(3) for i in range(3))
    return basis + bind[9:]


def read_clip(payload, offset, end, bind):
    """Decode packed rotations and absolute local translations, including the wrist."""
    require(0 < offset <= end-44 and end <= len(payload), "hand clip bounds")
    duration, = struct.unpack_from("<I", payload, offset)
    count, bones, rotations, translations = struct.unpack_from("<4I", payload, offset+28)
    stride = rotations+translations
    require(duration and count >= 2 and bones == len(bind) == 22, "invalid hand clip")
    require(0 < stride <= 2*bones and end-offset == 44+stride*(4+12*count), "hand frame span")
    keys = struct.unpack_from(f"<{stride}I", payload, offset+44)
    require(max(keys) < bones and len(set(keys[:rotations])) == rotations
            and len(set(keys[rotations:])) == translations, "invalid hand tracks")
    frames = []
    position = offset+44+4*stride
    for _ in range(count):
        pose = list(bind)
        for i, bone in enumerate(keys):
            values = struct.unpack_from("<3f", payload, position)
            position += 12
            require(all(map(math.isfinite, values)), "non-finite hand key")
            if i < rotations:
                pose[bone] = rotate(bind[bone], values)
            else:
                pose[bone] = pose[bone][:9] + values
        frames.append(pose)
    # No per-frame timestamps in this revision. Infer milliseconds and uniform spacing.
    return dict(duration=duration/1000, times=[i/(count-1) for i in range(count)], frames=frames)


def animations(game, bind):
    data = game / "Data"
    archive = (data / "CTR/hh.HBN").read_bytes()
    require(hashlib.sha256(archive).hexdigest() == HAND_HASH, "unknown hand animation revision")
    payload = archive[44:]
    spec = (data / "hndspec5.txt").read_bytes()
    require(hashlib.sha256(spec).hexdigest() == SPEC_HASH, "unknown hand spec revision")
    lines = spec.decode("ascii").splitlines()
    require(int(lines[0]) == struct.unpack_from("<I", payload, 4)[0] == 5, "hand spec version")
    names = [name for name in lines if name.startswith(("C", "L"))]
    offsets = struct.unpack_from(f"<{len(names)}I", payload, 236)
    directory = dict(zip(names, offsets))
    clips = {}
    for action, stem in ACTIONS.items():
        for suffix in ("", "_lr", "_fb"):
            name = ("L" if suffix else "C")+stem+suffix
            offset = directory[name]
            if suffix and not offset:
                continue  # Some named directional tracks have no data.
            end = min(value for value in offsets if value > offset)
            clips[action+suffix] = dict(source=name, **read_clip(payload, offset, end, bind))
    return clips


def joint_transform(matrix, root):
    """Encode a reflected local basis as a unit quaternion and translation."""
    # The L3D root has determinant -1. Mirror X in every bone's coordinate
    # system, leaving the final source-space (outside the root) unchanged.
    a, d, g, b, e, h, c, f, i, tx, ty, tz = matrix
    a, d, g = -a, -d, -g
    if not root:
        a, b, c, tx = -a, -b, -c, -tx
    require(abs(a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g)-1) < 1e-5, "hand basis")
    # Use the largest quaternion component to remain stable at half turns.
    candidates = ((1+a-e-i, b+d, c+g, h-f),
                  (b+d, 1-a+e-i, f+h, c-g),
                  (c+g, f+h, 1-a-e+i, d-b),
                  (h-f, c-g, d-b, 1+a+e+i))
    q = candidates[max(range(4), key=lambda k: candidates[k][k])]
    norm = math.hypot(*q)
    return [*(v/norm for v in q), tx, ty, tz]


def rig_clips(clips, wrist):
    result = {}
    anchor = joint_transform(wrist, True)
    for name, clip in clips.items():
        frames, roots = [], []
        for pose in clip["frames"]:
            roots.append(joint_transform(pose[0], True))
            frames.append([anchor, *(joint_transform(m, False) for m in pose[1:])])
            if len(frames) > 1:
                # q and -q represent the same orientation. Keep adjacent keys
                # on the same hemisphere, especially across Cpoint half turns.
                for previous, current in zip(frames[-2]+[roots[-2]], frames[-1]+[roots[-1]]):
                    if sum(a*b for a, b in zip(previous[:4], current[:4])) < 0:
                        current[:4] = [-v for v in current[:4]]
        result[name] = dict(clip, frames=frames, sourceRoot=roots)
    return result
