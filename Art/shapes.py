"""Small helpers for make_art.py: build low-poly meshes and save them as OBJ files."""
import math
import numpy as np


def rotation(rx, ry, rz):
    """Rotation matrix from degrees around x, y and z (y * x * z, the same order as the game)."""
    a, b, c = (math.radians(v) for v in (rx, ry, rz))
    x = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    y = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]])
    z = np.array([[math.cos(c), -math.sin(c), 0], [math.sin(c), math.cos(c), 0], [0, 0, 1]])
    return y @ x @ z


def tile(index, margin=0.05):
    """Part of a 4 x 4 texture sheet, as (u0, v0, u1, v1). The margin keeps neighbours from bleeding in."""
    column, row = index % 4, index // 4
    m = margin / 4
    return column / 4 + m, 1 - (row + 1) / 4 + m, (column + 1) / 4 - m, 1 - row / 4 - m


class Shape:
    def __init__(self):
        self.triangles = []     # each one: three (position, normal, uv)

    def triangle(self, points, uvs, normals=None):
        points = [np.array(p, float) for p in points]
        n = np.cross(points[1] - points[0], points[2] - points[0])
        length = np.linalg.norm(n)
        if length < 1e-9: return self
        normals = normals or [n / length] * 3
        self.triangles.append(list(zip(points, normals, uvs)))
        return self

    def quad(self, a, b, c, d, r, normals=None):
        """Corners seen from outside: bottom left, bottom right, top right, top left."""
        u0, v0, u1, v1 = r
        n = normals or [None] * 4
        self.triangle([a, b, c], [(u0, v0), (u1, v0), (u1, v1)], normals and [n[0], n[1], n[2]])
        return self.triangle([a, c, d], [(u0, v0), (u1, v1), (u0, v1)], normals and [n[0], n[2], n[3]])

    def box(self, center, size, r, **faces):
        """r is the texture part of all faces, or give front, back, left, right, top, bottom."""
        x, y, z = center
        w, h, d = (v / 2 for v in size)
        p = lambda sx, sy, sz: (x + sx * w, y + sy * h, z + sz * d)
        corners = {
            "front": (p(-1, -1, 1), p(1, -1, 1), p(1, 1, 1), p(-1, 1, 1)),
            "back": (p(1, -1, -1), p(-1, -1, -1), p(-1, 1, -1), p(1, 1, -1)),
            "right": (p(1, -1, 1), p(1, -1, -1), p(1, 1, -1), p(1, 1, 1)),
            "left": (p(-1, -1, -1), p(-1, -1, 1), p(-1, 1, 1), p(-1, 1, -1)),
            "top": (p(-1, 1, 1), p(1, 1, 1), p(1, 1, -1), p(-1, 1, -1)),
            "bottom": (p(-1, -1, -1), p(1, -1, -1), p(1, -1, 1), p(-1, -1, 1))}
        for name, c in corners.items():
            part = faces.get(name, r)
            if part is not None: self.quad(*c, part)
        return self

    def lathe(self, profile, sides, r, bottom=None, top=None, smooth=True, along_axis=False):
        """Turn a list of (height, radius) around the y axis: cylinders, cones, barrels, spheres."""
        u0, v0, u1, v1 = r
        total = sum(math.dist(profile[i], profile[i + 1]) for i in range(len(profile) - 1)) or 1
        along = 0
        for i in range(len(profile) - 1):
            (y0, r0), (y1, r1) = profile[i], profile[i + 1]
            step = math.dist(profile[i], profile[i + 1])
            va, vb = v0 + (v1 - v0) * along / total, v0 + (v1 - v0) * (along + step) / total
            along += step
            slope = math.atan2(r0 - r1, y1 - y0)
            for s in range(sides):
                a0, a1 = 2 * math.pi * s / sides, 2 * math.pi * (s + 1) / sides
                ua, ub = u0 + (u1 - u0) * s / sides, u0 + (u1 - u0) * (s + 1) / sides
                ring = lambda a, y, rad: (rad * math.sin(a), y, rad * math.cos(a))
                normal = lambda a: np.array([math.sin(a) * math.cos(slope), math.sin(slope), math.cos(a) * math.cos(slope)])
                n = [normal(a0), normal(a1), normal(a1), normal(a0)] if smooth else [normal((a0 + a1) / 2)] * 4
                a, b, c, d = ring(a0, y0, r0), ring(a1, y0, r0), ring(a1, y1, r1), ring(a0, y1, r1)
                uv = [(ua, va), (ub, va), (ub, vb), (ua, vb)]
                if along_axis:
                    f, g = (lambda v: u0 + (v - v0) / (v1 - v0) * (u1 - u0)), (lambda u: v0 + (u - u0) / (u1 - u0) * (v1 - v0))
                    uv = [(f(v), g(u)) for u, v in uv]
                self.triangle([a, b, c], [uv[0], uv[1], uv[2]], [n[0], n[1], n[2]])
                self.triangle([a, c, d], [uv[0], uv[2], uv[3]], [n[0], n[2], n[3]])
        for (y, rad), part, up in ((profile[0], bottom, False), (profile[-1], top, True)):
            if part is None or rad < 1e-6: continue
            cu, cv, hu, hv = (part[0] + part[2]) / 2, (part[1] + part[3]) / 2, (part[2] - part[0]) / 2, (part[3] - part[1]) / 2
            for s in range(sides):
                a0, a1 = 2 * math.pi * s / sides, 2 * math.pi * (s + 1) / sides
                if not up: a0, a1 = a1, a0
                pt = lambda a: (rad * math.sin(a), y, rad * math.cos(a))
                uv = lambda a: (cu + hu * math.sin(a), cv + hv * math.cos(a))
                self.triangle([(0, y, 0), pt(a0), pt(a1)], [(cu, cv), uv(a0), uv(a1)])
        return self

    def ball(self, radius, r, sides=8, rings=5, stretch=(1, 1, 1), bumps=0.0, seed=1):
        """Sphere, or a rock or bush when bumps > 0."""
        random = np.random.default_rng(seed)
        sub = Shape().lathe([(-radius * math.cos(math.pi * i / rings), radius * math.sin(math.pi * i / rings)) for i in range(rings + 1)], sides, r)
        moved = {}
        for t in sub.triangles:
            pts, uvs, ns = [], [], []
            for p, n, uv in t:
                key = tuple(np.round(p, 5))
                if key not in moved: moved[key] = p * (1 + bumps * (random.random() - 0.5) * 2) * np.array(stretch)
                pts.append(moved[key]); uvs.append(uv); ns.append(n / np.array(stretch) / np.linalg.norm(n / np.array(stretch)))
            self.triangle(pts, uvs, None if bumps else ns)
        return self

    def plate(self, outline, depth, r, side=None):
        """Flat shape cut out of a board: outline is a list of (x, y), counterclockwise, visible from its middle."""
        pts = np.array(outline, float)
        low, high, middle = pts.min(0), pts.max(0), pts.mean(0)
        uv = lambda q: tuple(r[k] + (r[k + 2] - r[k]) * (q[k] - low[k]) / (high[k] - low[k]) for k in (0, 1))
        z = depth / 2
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            self.triangle([(*middle, z), (*a, z), (*b, z)], [uv(middle), uv(a), uv(b)])
            self.triangle([(*middle, -z), (*b, -z), (*a, -z)], [uv(middle), uv(b), uv(a)])
            self.quad((*a, z), (*a, -z), (*b, -z), (*b, z), side or r)
        return self

    def add(self, other, move=(0, 0, 0), turn=(0, 0, 0), size=1.0):
        """Put another shape into this one."""
        m, s = rotation(*turn), np.array([size] * 3 if np.isscalar(size) else size, float)
        for t in other.triangles:
            self.triangles.append([(m @ (p * s) + np.array(move), (lambda q: q / np.linalg.norm(q))(m @ (n / s)), uv) for p, n, uv in t])
        return self

    def save(self, path):
        lists, indexes, faces = ([], [], []), ({}, {}, {}), []
        for t in self.triangles:
            face = []
            for p, n, uv in t:
                ids = []
                for k, value in enumerate((p, uv, n)):
                    text = " ".join(f"{v:.4f}".replace("-0.0000", "0.0000") for v in value)
                    if text not in indexes[k]:
                        indexes[k][text] = len(lists[k]) + 1
                        lists[k].append(text)
                    ids.append(str(indexes[k][text]))
                face.append("/".join(ids))
            faces.append("f " + " ".join(face))
        with open(path, "w", newline="\n") as f:
            f.write("# Made by Art/make_art.py\n")
            for kind, values in zip(("v", "vt", "vn"), lists): f.writelines(f"{kind} {v}\n" for v in values)
            f.writelines(face + "\n" for face in faces)
        return len(faces)
