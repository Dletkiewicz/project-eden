"""Build deterministic, vertex-painted scenery for Project Eden. Units are metres."""
from __future__ import annotations

import json
import math
import random
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "Content/Local/Flora.json"
GOLDEN_ANGLE = math.pi * (3 - math.sqrt(5))


def offset(p, angle=0, radius=0, z=0):
    return p[0] + radius * math.cos(angle), p[1] + radius * math.sin(angle), p[2] + z


def tint(color, factor):
    return tuple(min(255, max(0, round(c * factor))) for c in color)


def blend(a, b, t):
    return tuple(round(x + t * (y - x)) for x, y in zip(a, b))


class Mesh:
    def __init__(self, name):
        self.name = name
        self.vertices = []
        self.indices = []
        self.rng = random.Random("eden-v1:" + name)

    def vertex(self, p, color):
        self.vertices.append([*(round(x, 4) for x in p), *color])
        return len(self.vertices) - 1

    def face(self, a, b, c):
        self.indices.extend((a, b, c))

    def join(self, bottom, top):
        """Stitch two counterclockwise rings, or cap one with a single vertex."""
        for i in range(max(len(bottom), len(top))):
            if len(bottom) > 1:
                self.face(bottom[i - 1], bottom[i], top[i % len(top)])
            if len(top) > 1:
                self.face(bottom[(i - 1) % len(bottom)], top[i], top[i - 1])

    def branch(self, path, color, sides):
        """Swept trunk with continuous bark ridges and ambient occlusion at base."""
        prev = []
        shades = [self.rng.uniform(.78, 1.14) for _ in range(sides)]
        for p, r, light in path:
            ring = [self.vertex(offset(p, i * math.tau / sides, r), tint(color, s * light))
                    for i, s in enumerate(shades)]
            if prev:
                self.join(prev, ring)
            prev = ring

    def crown(self, center, r, h, shade, sunlight, sectors=7):
        """Interlocking lobes with small outward leaf sprays to break the outline."""
        rand = self.rng.uniform
        phase = rand(0, math.tau)
        prev = [self.vertex(offset(center, z=-h), shade)]
        for level, scale in ((-.62, .76), (0, 1), (.64, .77)):
            ring = []
            phase += .29
            for i in range(sectors):
                angle = phase + (i + rand(-.22, .22)) * math.tau / sectors
                z = level + rand(-.18, .18)
                p = offset(center, angle, r * scale * rand(.79, 1.14), h * z)
                light = blend(shade, sunlight, (z + 1) / 2)
                ring.append(self.vertex(p, tint(light, rand(.78, 1.18))))
                if level < 0:
                    continue
                # Fanned sprays with a broad face at the outer edge, like a cluster of leaves.
                base = offset(p, angle, -.22 * r, -.17 * h)
                for j in (-1, 0, 1):
                    yaw = angle + j * .88 + rand(-.17, .17)
                    tip = offset(p, yaw, r * rand(.16, .29), h * rand(-.23, .35))
                    left = offset(tip, yaw - math.pi / 2, .13 * r)
                    right = offset(tip, yaw + math.pi / 2, .13 * r, rand(-.08, .08) * h)
                    self.face(self.vertex(base, tint(light, .76)),
                              self.vertex(left, tint(light, rand(.97, 1.28))),
                              self.vertex(right, light))
            self.join(prev, ring)
            prev = ring
        self.join(prev, [self.vertex(offset(center, z=h), sunlight)])

    def broadleaf(self, center, radius, height, shade, sun):
        """Staggered whorls of flattened, tilted leaf clusters around one bough."""
        rand = self.rng.uniform
        phase = rand(0, math.tau)
        # A low central pad supports a loose skirt, a raised tier and a small summit.
        for count, reach, level, scale in ((1, 0, -.2, .78), (7, .69, -.27, .45),
                                          (5, .47, .28, .53), (2, .19, .67, .42)):
            phase += GOLDEN_ANGLE
            for i in range(count):
                angle = phase + (i + rand(-.23, .23)) * math.tau / count
                z = level + rand(-.25, .21)
                hub = offset(center, angle, reach * radius * rand(.74, 1.15), z * height)
                length = radius * scale * rand(1.02, 1.44)
                width = radius * scale * rand(.72, 1.07)
                depth = height * scale * rand(.59, .93)
                tilt = rand(-.76, .35) if reach > .5 else rand(-.36, .51)
                tone = rand(.88, 1.13)
                shadow = tint(blend(shade, sun, .19 + .19 * z), tone)
                light = tint(blend(shade, sun, .82 + .19 * z), tone)
                prev = [self.vertex(offset(hub, z=-depth), shadow)]
                for layer, size in ((-.37, .88), (.27, 1)):
                    ring = []
                    for j in range(7):
                        theta = (j + rand(-.14, .14)) * math.tau / 7 + layer * .53
                        x = math.cos(theta) * size * rand(.72, 1.18)
                        y = math.sin(theta) * size * rand(.75, 1.21)
                        point = offset(hub, angle, x * length)
                        point = offset(point, angle + math.pi / 2, y * width,
                                       depth * (layer + tilt * x + rand(-.22, .22)))
                        color = blend(shadow, light, .5 + layer * .66 + x * .11)
                        ring.append(self.vertex(point, tint(color, rand(.81, 1.17))))
                    self.join(prev, ring)
                    prev = ring
                top = offset(hub, angle, length * rand(-.19, .14), depth)
                self.join(prev, [self.vertex(top, light)])

    def data(self):
        if len(self.indices) % 3 or set(self.indices) != set(range(len(self.vertices))):
            raise ValueError(f"{self.name}: invalid index buffer")
        for x, y, z, *rgb in self.vertices:
            if not all(map(math.isfinite, (x, y, z))) or any(not 0 <= c <= 255 for c in rgb):
                raise ValueError(f"{self.name}: invalid vertex")
        for i in range(0, len(self.indices), 3):
            a, b, c = [self.vertices[j] for j in self.indices[i:i + 3]]
            u, v = [[q - p for p, q in zip(a[:3], pt[:3])] for pt in (b, c)]
            area2 = math.hypot(*(u[k - 1] * v[k] - u[k] * v[k - 1] for k in range(3)))
            if area2 < 1e-8:
                raise ValueError(f"{self.name}: degenerate triangle {i // 3}")
        z_max = max(v[2] for v in self.vertices)
        print(f"{self.name:9} {len(self.vertices):5} vertices {len(self.indices)//3:5} triangles {z_max:5.2f} m")
        return dict(name=self.name, vertices=self.vertices, indices=self.indices)


def tree(name, height, spread, shade, sun, bark):
    m = Mesh(name)
    rand = m.rng.uniform
    trunk = [(0, 0, -.5)]
    for level in (.12, .29, .45, .62, .79):
        trunk.append(offset(trunk[-1], rand(-1.7, 1.7), rand(.1, .35), level * height - trunk[-1][2]))
    m.branch(zip(trunk, (.65, .35, .29, .24, .17, .08), (.52, 1, .91, .78, .68, .47)), bark, 8)
    for i in range(10):
        a = i * GOLDEN_ANGLE
        origin = trunk[2 + i // 4]
        t = i / 9
        width = spread * rand(.83, 1.06) * (1 - .9 * t ** 2)
        z = height * (.47 + t * .39 + rand(-.05, .06)) - origin[2]
        elbow = offset(origin, a + .2, width * .59, z * .33)
        end = offset(origin, a, width, z)
        m.branch([(origin, .19 - t * .1, .83), (elbow, .115 - t * .06, .94),
                  (end, .048, .5)], bark, 5)
        tone = rand(.9, 1.08) * (.85 + .18 * t)
        m.broadleaf(end, spread * rand(.53, .78), height * rand(.103, .154),
                    tint(shade, tone), tint(sun, tone))
    return m.data()


def conifer(name, layers, base, green, tips):
    """Whorled evergreen boughs, with more open lower branches on the pine."""
    m = Mesh(name)
    rand = m.rng.uniform
    pine = name == "pine"
    lean = rand(-.18, .18)

    def axis(z):
        return (lean * math.sin(.49 * z), .08 * math.sin(.88 * z), z)

    bark = (128, 83, 55) if pine else (91, 64, 51)
    m.branch([(axis(z), r, light) for z, r, light in
              [(-.45, .39, .6), (1, .21, 1), (3, .15, .95), (6, .1, .67),
               (8, .065, .58), (9.63, .024, .79)]], bark, 7)
    for level in range(layers):
        t = level / (layers - 1)
        z = base + (9.46 - base) * t
        span = 2.54 * (1 - t) ** (.58 if pine else .92) + .25
        count = round(8 - t * 3)
        for j in range(count):
            yaw = level * GOLDEN_ANGLE + (j + rand(-.12, .12)) * math.tau / count
            length = span * rand(.81, 1.08)
            drop = length * (rand(.17, .42) if not pine else rand(-.2, .07))
            root = axis(z + rand(-.19, .19) * (1 - t))
            middle = offset(root, yaw, length * .29, -.23 * drop)
            light = tint(blend(green, tips, .47 + t * .43), rand(.91, 1.13))
            if pine and t < .63:
                m.branch([(root, .078, .76), (middle, .045, .72)], bark, 4)
            prev = [m.vertex(middle if pine and t < .63 else root, tint(green, .73))]
            for f, width in ((.45 if pine else .23, .29), (.62, .32), (.83, .14)):
                hub = offset(root, yaw, length * f, -drop * f + .09)
                ring = []
                for q in range(10):
                    a = math.tau * q / 10
                    side = math.cos(a) * width * length * rand(.62, 1.26)
                    lift = math.sin(a)
                    point = offset(hub, yaw + math.pi / 2, side,
                                   lift * (.26 + width * .47) * (1 - .63 * t ** 4) - .5 * abs(side))
                    point = offset(point, yaw, length * rand(-.08, .08))
                    color = blend(green, light, .52 + .46 * lift)
                    ring.append(m.vertex(point, tint(color, rand(.78, 1.19))))
                m.join(prev, ring)
                prev = ring
            tip = offset(root, yaw, length, -drop + rand(-.08, .24))
            m.join(prev, [m.vertex(tip, light)])
    top = [m.vertex(offset(axis(8.82), i * math.tau / 7, rand(.42, .61), rand(-.25, .08)), green)
           for i in range(7)]
    m.join(top, [m.vertex(axis(10), tips)])
    return m.data()


def burnt():
    m = Mesh("burnt")
    rand = m.rng.uniform
    bark = (73, 58, 52)
    trunk = [(0, 0, -.62), (.15, 0, 1.1), (-.18, .16, 3.1), (.31, .34, 5.3),
             (.48, .03, 7.6), (.19, -.19, 9.18), (.34, -.17, 10)]
    m.branch(zip(trunk, (.89, .52, .43, .32, .21, .11, .073),
                 (.64, 1.1, .74, .82, 1, .66, 1.41)), bark, 9)
    for i in range(11):
        angle = GOLDEN_ANGLE * i
        origin = trunk[1 + i // 3]
        length = rand(2.94, 4.12) * (1 - .047 * i)
        elbow = offset(origin, angle, .48 * length, rand(.42, 1.13))
        fork = offset(elbow, angle + rand(-.53, .53), .32 * length, rand(.14, .49))
        tip = offset(fork, angle - .12, .22 * length, rand(.28, .71))
        m.branch([(origin, .23, .72), (elbow, .17, .91), (fork, .12, .75), (tip, .05, 1.4)], bark, 6)
        split = offset(elbow, angle + .84, .29 * length, .49)
        snapped = offset(split, angle + 1.34, .18 * length, rand(.19, .61))
        m.branch([(elbow, .1, .89), (split, .07, .74), (snapped, .035, 1.31)], bark, 5)
    return m.data()


def palm():
    m = Mesh("palm")
    rand = m.rng.uniform
    path = []
    for i in range(13):
        t = i / 12
        apex = (1.9 * math.sin(t * 2), .38 * t, 7.8 * t - .42)
        path.append((apex, .16 + .17 * (1 - t) ** 4 + .04 * (i % 2), .79 + .22 * (i % 2)))
    m.branch(path, (151, 110, 75), 7)
    for i in range(14):
        t = i / 13
        angle = i * GOLDEN_ANGLE
        span = rand(3.1, 4.1) * (1 - .47 * t ** 3)
        green = blend((51, 112, 62), (161, 195, 72), t)
        last = None
        for j in range(8):
            f = j / 7
            z = (1.57 + .97 * t) * math.sin(f * 2.4) + (4 * t - 3.28) * f
            p = offset(apex, angle, span * f, z)
            width = (.08 + .52 * math.sin(f * math.pi) ** .68) * (1 - .3 * t)
            tone = tint(green, .62 + .52 * math.sin(f * 2.5))
            mid = m.vertex(p, tint(tone, 1.25))
            if last is not None:
                for side in (-1, 1):
                    a = angle + side * rand(.91, 1.25)
                    tip1 = offset(prev, a, width * rand(.93, 1.07), -width * rand(.34, .68))
                    tip2 = offset(tip1, angle, span / 9, .74 * (p[2] - prev[2]) - .025)
                    l = m.vertex(tip1, tint(tone, .8))
                    r = m.vertex(tip2, tint(tone, rand(.96, 1.18)))
                    if side == 1:
                        m.face(last, mid, l)
                        m.face(mid, r, l)
                    else:
                        m.face(last, l, mid)
                        m.face(mid, l, r)
            prev, last = p, mid
    return m.data()


def shrub():
    m = Mesh("shrub")
    for i in range(4):
        p = offset((0, 0, .34), i * GOLDEN_ANGLE, .54 - .15 * i, .16 * i)
        m.crown(p, .63, .55, (27, 67, 45), (116 + 13 * i, 167 + 9 * i, 75), 5)
    return m.data()


def meadow(flowers=False):
    m = Mesh("flowers" if flowers else "grass")
    rand = m.rng.uniform
    for i in range(12):
        a = GOLDEN_ANGLE * i
        p = offset((0, 0, -.065), a, rand(.02, .38))
        height = rand(.23, .6)
        waist = offset(p, a, .065, height * .63)
        tip = offset(p, a, rand(.09, .32), height)
        points = []
        for point, w, color in [(p, .027, (44, 71, 23)), (waist, .037, (115, 156, 53))]:
            points.extend(m.vertex(offset(point, a + math.pi / 2, sign * w), color) for sign in (-1, 1))
        m.face(points[0], points[2], points[1])
        m.face(points[1], points[2], points[3])
        m.face(points[2], m.vertex(tip, (193, 205, 91)), points[3])
    if flowers:
        for i in range(5):
            a = GOLDEN_ANGLE * i
            p = offset((0, 0, -.06), a, rand(.17, .44))
            head = offset(p, a, rand(.04, .13), rand(.47, .83))
            m.face(m.vertex(p, (66, 104, 35)), m.vertex(offset(p, a + 1.5, .027), (83, 109, 47)),
                   m.vertex(head, (164, 170, 47)))
            center = m.vertex(head, (255, 142, 0))
            color = (255, 216, 61) if i % 2 else (255, 250, 229)
            for j in range(6):
                angle = j * math.tau / 6
                petal = [m.vertex(offset(head, angle + k, .078, rand(.012, .052)), color)
                         for k in (-.48, .48)]
                m.face(center, *petal)
    return m.data()


def rock(name, width, depth, height):
    m = Mesh(name)
    rand = m.rng.uniform
    profile = [(i * math.tau / 8 + rand(-.18, .18), rand(.83, 1.12)) for i in range(8)]
    prev = [m.vertex((0, 0, -.52 * height), (50, 54, 59))]
    for z, size, tint_rgb in [(-.32, .94, (61, 64, 66)), (.22, 1, (107, 102, 96)),
                              (.77, .87, (146, 141, 130)), (.94, .6, (181, 176, 152))]:
        ring = []
        for a, r in profile:
            scale = size * r * rand(.94, 1.06)
            x = math.cos(a) * scale
            y = math.sin(a) * scale
            p = (width * (x - .21 * z), depth * y, height * (z + .19 * x + rand(-.056, .056)))
            ring.append(m.vertex(p, tint(tint_rgb, rand(.79, 1.1))))
        m.join(prev, ring)
        prev = ring
    m.join(prev, [m.vertex((-.24 * width, 0, height), (185, 184, 164))])
    return m.data()


def main():
    meshes = [
        tree("tree", 9.5, 2.95, (33, 86, 47), (161, 197, 83), (121, 84, 55)),
        tree("tree2", 12.8, 2.45, (26, 75, 55), (107, 171, 90), (163, 138, 104)),
        tree("tree3", 8.3, 3.15, (64, 96, 42), (191, 181, 73), (99, 74, 57)),
        palm(), shrub(), meadow(), meadow(flowers=True),
        rock("rock", 1.72, 1.28, 1.9), rock("rock2", 2.08, .95, .76), rock("rock3", 1.35, 1.2, 2.75),
        conifer("conifer", 10, 2.15, (22, 68, 51), (120, 166, 87)),
        conifer("conifer2", 11, 1.78, (21, 63, 54), (98, 155, 110)),
        conifer("pine", 8, 3.42, (44, 75, 43), (136, 176, 76)),
        burnt(),
    ]
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps({"meshes": meshes}, separators=(",", ":"), allow_nan=False), encoding="utf-8")


if __name__ == "__main__":
    main()
