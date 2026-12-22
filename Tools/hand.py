"""Export the local neutral hand, its original UVs and skinned interaction poses."""
import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

from props import GAME, PROJECT, require


MODEL_HASH = "cb0be5f1959aa4e23767f49308cf42958db65c777567d08a03f40a495d044b06"


def skin(vertices, influences, parents, transforms):
    """Transform bone-local positions through the L3D hierarchy in source units."""
    require(len(transforms) == len(parents), "hand pose length")
    points = []
    for vertex, bone in zip(vertices, influences, strict=True):
        point = vertex[:3]
        while bone != -1:
            matrix = transforms[bone]
            point = [matrix[9+i] + sum(point[j]*matrix[3*j+i] for j in range(3))
                     for i in range(3)]
            bone = parents[bone]
        require(all(math.isfinite(x) for x in point), "non-finite hand position")
        points.append(point)
    return points


def geometry(data, game):
    from hand_anim import LEGACY, animations, rig_clips

    # This revision has one submesh and one rigidly skinned primitive.
    require(hashlib.sha256(data).hexdigest() == MODEL_HASH, "unknown neutral hand revision")
    mesh, = struct.unpack_from("<I", data, 76)
    _, count, directory, bones, skeleton = struct.unpack_from("<5I", data, mesh)
    require(count == 1 and bones == 22, "hand skeleton")
    records = [struct.unpack_from("<3i12f", data, skeleton+60*i) for i in range(bones)]
    parents = [record[0] for record in records]
    require(all(-1 <= parent < i for i, parent in enumerate(parents)), "hand parent")
    bind = [record[3:] for record in records]
    primitive, = struct.unpack_from("<I", data, directory)
    nv, offset, nf, triangles, groups, palette, mixed = struct.unpack_from("<7I", data, primitive+16)
    require(mixed == 0, "blended hand weights")
    vertices = [struct.unpack_from("<8f", data, offset+32*i) for i in range(nv)]
    indices = struct.unpack_from(f"<{3*nf}H", data, triangles)
    require(max(indices) < nv, "hand index")
    influences = []
    for i in range(groups):
        length, bone = struct.unpack_from("<HH", data, palette+4*i)
        require(bone < bones, "hand bone")
        influences.extend([bone]*length)
    require(len(influences) == nv, "hand skin groups")
    points = skin(vertices, influences, parents, bind)
    result = dict(vertices=[[*point, v[3], v[4]] for point, v in zip(points, vertices)],
                  indices=indices)
    clips = animations(game, bind)
    # Match the reflected local coordinate system in joint_transform.
    local = [[-v[0], v[1], v[2], joint] for v, joint in zip(vertices, influences)]
    result["rig"] = dict(parents=parents, vertices=local, clips=rig_clips(clips, bind[0]))
    for name in LEGACY:
        # Retain the original rotation-only fallback poses with a fixed wrist.
        transforms = clips[name]["frames"][-1]
        pose = [bind[0]] + [transforms[i][:9]+bind[i][9:] for i in range(1, bones)]
        result[name] = skin(vertices, influences, parents, pose)
    return result


def texture(rgb):
    require(len(rgb) == 64*64*3, "hand RAW size")
    header = struct.pack("<BBB9xHHBB", 0, 0, 2, 64, 64, 24, 0x20)
    bgr = bytearray(len(rgb))
    for component in range(3):
        bgr[component::3] = rgb[2-component::3]
    return header + bgr


def export(game):
    data = game / "Data"
    model = geometry((data / "CreatureMesh/Hand_Boned_Base2.l3d").read_bytes(), game=game)
    atlas = texture((data / "hand.raw").read_bytes())
    for output, payload in ((PROJECT / "Saved/Hand.tga", atlas),
                            (PROJECT / "Content/Local/Hand.json",
                             json.dumps(model, separators=(",", ":"), allow_nan=False).encode())):
        output.parent.mkdir(parents=True, exist_ok=True)
        temp = output.with_suffix(".tmp")
        temp.write_bytes(payload)
        temp.replace(output)
    clips = model["rig"]["clips"]
    print("Hand:", len(model["vertices"]), "vertices,", len(model["indices"])//3, "triangles,",
          len(clips), "clips,", sum(len(clip["frames"]) for clip in clips.values()), "frames")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    export(parser.parse_args().game)
