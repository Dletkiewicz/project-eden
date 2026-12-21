"""Read local hh.HBN finger poses for the neutral hand skeleton."""
import hashlib
import math
import struct

from props import require

HAND_HASH = "e870e0048787b715c6f5ac6a808d70c737b49b1efaf3959f7962d7c45eaeaa6d"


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


def read_pose(payload, offset, bind):
    count, bones, rotations, translations = struct.unpack_from("<4I", payload, offset+28)
    require(count and bones == len(bind) == 22, "invalid hand clip")
    keys = struct.unpack_from(f"<{rotations}I", payload, offset+44)
    stride = rotations+translations
    require(max(keys) < bones and len(set(keys)) == rotations, "invalid hand tracks")
    frame = offset+44+4*stride + 12*stride*(count-1)
    pose = list(bind)
    # Keep the wrist anchor and its translation under camera control.
    for i, bone in enumerate(keys):
        if bone:
            angles = struct.unpack_from("<3f", payload, frame+12*i)
            pose[bone] = rotate(bind[bone], angles)
    return pose


def poses(game):
    data = game / "Data"
    archive = (data / "CTR/hh.HBN").read_bytes()
    require(hashlib.sha256(archive).hexdigest() == HAND_HASH, "unknown hand animation revision")
    payload = archive[44:]
    model = (data / "CreatureMesh/Hand_Boned_Base2.l3d").read_bytes()
    spec = (data / "hndspec5.txt").read_text("ascii").splitlines()
    require(int(spec[0]) == struct.unpack_from("<I", payload, 4)[0] == 5, "hand spec version")
    names = [name for name in spec if name.startswith(("C", "L"))]
    offsets = struct.unpack_from(f"<{len(names)}I", payload, 236)
    clips = dict(zip(names, offsets))
    bind = [struct.unpack_from("<12f", model, 112+60*i) for i in range(22)]
    selected = dict(idle="Cwiggle", point="Cpoint", grip="Chold_above", drag="Cgrip", hover="Ccan_pickup")
    return {key: read_pose(payload, clips[name], bind) for key, name in selected.items()}
