#!/usr/bin/env python3
"""Make every model (OBJ) and texture (BMP) of the game. Run: python3 Art/make_art.py
This folder is not part of the submission, only its results are."""
import math
import pathlib
import textures as t
from shapes import Shape, tile

HERE = pathlib.Path(__file__).resolve().parent
MODELS, TEXTURES = HERE / "../GameEngine/Resources/Models", HERE / "../GameEngine/Resources/Textures"
OLD = pathlib.Path("/home/mihnea-rafael/repos/Total-Drama-Island-The-Final-Challenge---Project-ECG")

BARK, PLANK, DARK_PLANK, RINGS, PINE, LEAF, STONE, DARK_STONE, ROOF, WINDOW, DOOR, METAL, GOLD, WHITE, RED, BLACK = (tile(i) for i in range(16))
CABINET, COUNTER, STEEL, OVEN, BURNER, WOOD, FRIDGE, GLASS, TOMATO, CHEESE, FISH, EGG, ORANGE, GREEN, IRON, LAMP = (tile(i) for i in range(16))
FULL = (0, 0, 1, 1)
total = {}


def save(name, shape): total[name] = shape.save(MODELS / f"{name}.obj")


def log(length, radius, side=BARK, end=RINGS, sides=8):
    """Lying log along x, centered."""
    return Shape().add(Shape().lathe([(-length / 2, radius), (length / 2, radius)], sides, side, end, end), turn=(0, 0, 90))


def ring(radius, thick, r, parts=12, sides=6):
    s = Shape()
    point = lambda a, b: ((radius + thick * math.cos(b)) * math.cos(a), (radius + thick * math.cos(b)) * math.sin(a), thick * math.sin(b))
    for i in range(parts):
        for j in range(sides):
            a, a2, b, b2 = (2 * math.pi * v for v in (i / parts, (i + 1) / parts, j / sides, (j + 1) / sides))
            s.quad(point(a, b), point(a2, b), point(a2, b2), point(a, b2), r)
    return s


# ------------------------------------------------------------ camp

def camp():
    s = Shape().lathe([(-0.4, 0.3), (1.8, 0.2)], 6, BARK)
    for y, r, h in ((1.1, 1.75, 2.5), (2.5, 1.4, 2.3), (3.9, 1.0, 2.3)): s.lathe([(y, r), (y + h, 0)], 8, PINE, PINE)
    save("pine", s)

    s = Shape().lathe([(-0.4, 0.35), (2.2, 0.22)], 6, BARK)
    for x, y, z, r, k in ((0, 3.2, 0, 1.5, 1), (1.0, 2.7, 0.4, 0.95, 2), (-0.9, 2.8, -0.5, 1.0, 3)):
        s.add(Shape().ball(r, LEAF, 8, 6, (1, 0.85, 1), 0.08, k), (x, y, z))
    save("tree", s)

    s = Shape()
    for x, z, r, k in ((0, 0, 0.75, 1), (0.7, 0.2, 0.5, 2), (-0.6, 0.25, 0.55, 3)): s.add(Shape().ball(r, LEAF, 7, 5, (1, 0.8, 1), 0.1, k), (x, r * 0.55, z))
    save("bush", s)
    save("rock", Shape().ball(1.0, STONE, 8, 6, (1.1, 0.8, 1.0), 0.14, 5))
    save("log", log(3.0, 0.32))

    for name, open_door in (("cabin", False), ("chef_cabin", True)):
        s = Shape().box((0, -0.3, 0), (7.3, 0.8, 6.3), STONE)
        for i in range(8):
            y = 0.28 + i * 0.36
            for z in (-3, 3): s.box((0, y, z), (7.4 if i % 2 else 7.0, 0.34, 0.3), PLANK)
            for x in (-3.5, 3.5): s.box((x, y, 0), (0.3, 0.34, 6.0 if i % 2 else 6.5), PLANK)
        for z in (-2.95, 2.95): s.add(Shape().plate([(-3.6, 0), (3.6, 0), (0, 2.15)], 0.2, DARK_PLANK), (0, 3.0, z))
        for side in (-1, 1):
            for along in range(2):
                for piece in range(3):
                    d = 0.58 + along * 2.42 + 0.63
                    a = math.radians(31)
                    s.add(Shape().box((0, 0, 0), (2.46, 0.14, 2.5), ROOF), (side * d * math.cos(a), 5.25 - d * math.sin(a) + 0.05 * (1 - along), (piece - 1) * 2.45), (0, 0, -side * 31))
        s.box((0, 5.22, 0), (0.4, 0.2, 7.4), DARK_PLANK)
        for x in (-2.35, 2.35): s.box((x, 1.65, 3.15), (1.25, 1.1, 0.14), WOOD, front=WINDOW)
        for x in (-3.65, 3.65): s.box((x, 1.65, 0), (0.14, 1.1, 1.3), WOOD, left=WINDOW, right=WINDOW)
        s.box((0, 1.3, 3.12), (1.7, 2.7, 0.14), DARK_PLANK).box((0, 1.25, 3.17), (1.36, 2.4, 0.1), BLACK if open_door else DOOR)
        s.box((0, -0.05, 3.7), (2.4, 0.3, 1.0), DARK_PLANK)
        if open_door:
            s.box((2.0, 5.2, -1.4), (0.8, 1.8, 0.8), STONE).box((2.0, 6.15, -1.4), (0.95, 0.15, 0.95), DARK_STONE)
        save(name, s)
    save("cabin_door", Shape().box((0.67, 1.2, 0), (1.34, 2.38, 0.1), DOOR))

    s = Shape()
    for i in range(30): s.box((0, -0.06, -8.7 + i * 0.6), (4.0 - 0.1 * (i % 3), 0.12, 0.54), PLANK if i % 4 else DARK_PLANK)
    for x in (-1.6, 1.6): s.box((x, -0.24, 0), (0.2, 0.24, 18), DARK_PLANK)
    for i in range(5):
        for x in (-2.0, 2.0): s.add(Shape().lathe([(-5, 0.16), (0.55, 0.14)], 6, BARK, None, RINGS), (x, 0, 8.4 - i * 3.6))
    save("dock", s)

    s = Shape().lathe([(-0.4, 1.2), (0.25, 1.0)], 8, (0.55, 0.36, 0.95, 0.4), None, (0.55, 0.36, 0.95, 0.4), False)
    for i in range(3):
        k = 2 - i
        y, face, side = 0.25 + 1.3 * i, (0.01, 1 - (k + 1) / 3 + 0.01, 0.49, 1 - k / 3 - 0.01), (0.51, 1 - (k + 1) / 3 + 0.01, 0.99, 1 - k / 3 - 0.01)
        s.box((0, y + 0.64, 0), (1.35 - 0.1 * i, 1.26, 1.25 - 0.1 * i), side, front=face)
        s.box((0, y + 0.62, 0.72 - 0.05 * i), (0.24, 0.3, 0.3), side)
        for x in (-1, 1): s.box((x * (0.78 - 0.05 * i), y + 0.75, 0), (0.24, 0.45, 0.4), side)
    for x in (-1, 1): s.add(Shape().plate([(0, 0), (1.5, 0.35), (1.6, 0.75), (0.8, 0.8), (0, 0.55)], 0.12, (0.51, 0.02, 0.99, 0.3)), (0.5 * x, 3.2, -0.1), (0, 0 if x > 0 else 180, 0))
    save("totem", s)

    s = Shape()
    for i in range(9):
        a = 2 * math.pi * i / 9
        s.add(Shape().ball(0.3, STONE if i % 2 else DARK_STONE, 6, 4, (1, 0.8, 1), 0.15, i), (1.15 * math.sin(a), 0.1, 1.15 * math.cos(a)))
    for i in range(5): s.add(Shape().lathe([(0, 0.12), (1.0, 0.09)], 6, BARK, RINGS, RINGS), (0.6 * math.sin(i * 1.2566), 0.05, 0.6 * math.cos(i * 1.2566)), (-50, math.degrees(i * 1.2566), 0))
    save("campfire", s)

    save("torch", Shape().lathe([(-0.5, 0.09), (2.0, 0.07)], 6, BARK).lathe([(1.85, 0.09), (2.2, 0.25)], 8, METAL, METAL, BLACK))
    save("flame", Shape().lathe([(0, 0.05), (0.2, 0.27), (0.5, 0.2), (1.05, 0)], 7, FULL))

    s = Shape().lathe([(-0.5, 0.3), (-0.25, 0.375), (0, 0.4), (0.25, 0.375), (0.5, 0.3)], 12, PLANK, DARK_PLANK, DARK_PLANK, True, True)
    for y in (-0.32, 0.32): s.lathe([(y - 0.05, 0.375 if y > 0 else 0.35), (y + 0.05, 0.35 if y > 0 else 0.375)], 12, METAL)
    for y in (-0.51, 0.51): s.box((0, y, 0), (0.5, 0.03, 0.12), RED)
    save("barrel", Shape().add(s, turn=(90, 0, 0)))

    s = Shape().box((0, 0.02, 0), (3.0, 0.14, 1.0), DARK_PLANK)
    for x in range(6):
        for z in (-0.25, 0.25): s.add(Shape().lathe([(0.08, 0.2), (0.6, 0)], 4, METAL, smooth=False), (-1.25 + x * 0.5, 0, z), (0, 45, 0))
    save("spikes", s)

    s = Shape()
    for i in range(5): s.box((0, -0.06, -1.2 + i * 0.6), (3.0, 0.12, 0.56), PLANK if i % 2 else DARK_PLANK)
    for x in (-1.1, 0, 1.1): s.add(log(3.0, 0.2, sides=6), (x, -0.3, 0), (0, 90, 0))
    for x in (-1.3, 1.3):
        for z in (-1.3, 1.3): s.add(Shape().lathe([(-5, 0.13), (-0.1, 0.13)], 5, BARK), (x, 0, z))
    save("platform", s)

    s = Shape().lathe([(-0.3, 0.5), (0.25, 0.32)], 8, STONE, None, STONE).lathe([(0.2, 0.06), (3.3, 0.045)], 6, WHITE)
    save("flagpole", s.add(Shape().ball(0.11, GOLD, 6, 4), (0, 3.36, 0)))
    s, columns, rows = Shape(), 12, 4
    for i in range(columns):
        for j in range(rows):
            x0, x1, y0, y1 = i / columns, (i + 1) / columns, j / rows, (j + 1) / rows
            s.quad((x0 * 1.5, y0 - 0.5, 0), (x1 * 1.5, y0 - 0.5, 0), (x1 * 1.5, y1 - 0.5, 0), (x0 * 1.5, y1 - 0.5, 0), (x0, y0, x1, y1))
    save("flag", s)

    s = Shape().add(ring(0.15, 0.045, GOLD), (0, 0.32, 0)).box((0, -0.05, 0), (0.08, 0.5, 0.08), GOLD)
    save("key", s.box((0.1, -0.24, 0), (0.16, 0.08, 0.06), GOLD).box((0.08, -0.1, 0), (0.12, 0.07, 0.06), GOLD))

    s = Shape()
    for x in (-1.9, 0, 1.9): s.box((x, 0.45, 0), (0.18, 1.7, 0.18), DARK_PLANK)
    for y in (0.5, 1.0): s.box((0, y, 0.1), (4.0, 0.2, 0.07), PLANK)
    save("fence", s)

    row = lambda i: (0.0, 1 - (i + 1) / 4 + 0.01, 1.0, 1 - i / 4 - 0.01)
    s = Shape().lathe([(-0.5, 0.11), (3.4, 0.09)], 6, (0.02, 0.8, 0.08, 0.98))
    left, right = [(-1.35, 0), (-1.0, -0.23), (1.0, -0.23), (1.0, 0.23), (-1.0, 0.23)], [(-1.0, -0.23), (1.0, -0.23), (1.35, 0), (1.0, 0.23), (-1.0, 0.23)]
    s.add(Shape().plate(left, 0.09, row(0)), (-0.1, 3.0, 0.12)).add(Shape().plate(right, 0.09, row(1)), (0.1, 2.45, 0.12))
    s.add(Shape().plate(right, 0.09, row(3)), (0.1, 1.35, 0.12)).box((0, 1.9, 0.12), (2.0, 0.46, 0.09), row(2))
    save("signpost", s)

    s, stations = Shape(), ((-1.7, 0.6), (-0.6, 0.8), (0.7, 0.68), (1.9, 0.03))
    for (x0, w0), (x1, w1) in zip(stations, stations[1:]):
        for z in (-1, 1): s.quad((x0, 0, z * w0 * 0.6), (x1, 0, z * w1 * 0.6), (x1, 0.65, z * w1), (x0, 0.65, z * w0), RED if z else PLANK)
        s.quad((x0, 0.02, -w0 * 0.6), (x1, 0.02, -w1 * 0.6), (x1, 0.02, w1 * 0.6), (x0, 0.02, w0 * 0.6), PLANK)
    s.box((-1.7, 0.36, 0), (0.08, 0.6, 1.1), DARK_PLANK).box((-0.7, 0.42, 0), (0.35, 0.07, 1.4), PLANK).box((0.5, 0.42, 0), (0.35, 0.07, 1.2), PLANK)
    save("boat", s)

    s = Shape().add(Shape().ball(0.17, WHITE, 7, 5, (0.85, 0.85, 1.6)), (0, 0.3, 0)).add(Shape().ball(0.1, WHITE, 6, 4), (0, 0.52, 0.2))
    for x in (-1, 1): s.box((x * 0.13, 0.33, -0.05), (0.04, 0.16, 0.42), STONE).box((x * 0.05, 0.08, 0), (0.02, 0.2, 0.02), GOLD).box((x * 0.07, 0.55, 0.26), (0.03, 0.03, 0.03), BLACK)
    save("gull", s.box((0, 0.51, 0.34), (0.05, 0.05, 0.14), GOLD).box((0, 0.3, -0.32), (0.14, 0.03, 0.2), WHITE))
    save("megaphone", Shape().add(Shape().lathe([(0, 0.05), (0.36, 0.17)], 10, RED, BLACK, WHITE), turn=(90, 0, 0)).box((0, -0.1, 0.1), (0.04, 0.16, 0.05), BLACK))

    s = Shape().lathe([(-3.2, 0.05), (0, 0.05)], 5, BARK).add(Shape().ball(0.6, METAL, 10, 7), (0, -3.6, 0))
    for turn in ((0, 0, 90), (0, 0, -90), (90, 0, 0), (-90, 0, 0), (180, 0, 0)): s.add(Shape().lathe([(0.5, 0.16), (0.9, 0)], 5, GOLD), (0, -3.6, 0), turn)
    save("wrecking_ball", s)
    s = Shape().box((0, 4.95, 0), (6.6, 0.3, 0.3), DARK_PLANK)
    for x in (-3.1, 3.1): s.box((x, 2.2, 0), (0.35, 5.4, 0.35), PLANK)
    save("gallows", s)
    s = Shape().lathe([(-0.2, 0.3), (0.8, 0.22)], 8, METAL, None, GOLD)
    for i in range(8): s.box((-2.1 + i * 0.6, 0.55, 0), (0.6, 0.22, 0.22), RED if i % 2 else WHITE)
    for x in (-2.55, 2.55): s.add(Shape().ball(0.32, RED, 8, 6), (x, 0.55, 0))
    save("spinner", s)

    save("marshmallow", Shape().lathe([(-0.17, 0.1), (-0.13, 0.15), (0.13, 0.15), (0.17, 0.1)], 10, WHITE, WHITE, WHITE))
    outline = [(16 * math.sin(a) ** 3 / 60, (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)) / 60) for a in (2 * math.pi * (1 - i / 22) for i in range(22))]
    save("heart", Shape().plate(outline, 0.2, RED))
    s = Shape().box((0, 0.05, 0), (0.42, 0.1, 0.34), DARK_STONE).box((0, 0.25, 0), (0.24, 0.3, 0.2), GOLD).box((0, 0.58, 0), (0.36, 0.38, 0.3), GOLD).box((0, 0.8, -0.02), (0.38, 0.08, 0.32), BLACK)
    for x in (-1, 1): s.box((x * 0.16, 0.25, 0.06), (0.08, 0.22, 0.1), GOLD).box((x * 0.08, 0.62, 0.155), (0.07, 0.07, 0.02), BLACK)
    save("idol", s.box((0, 0.48, 0.155), (0.18, 0.05, 0.02), BLACK))


# ------------------------------------------------------------ kitchen

def kitchen():
    w, d, h = 12.0, 9.0, 5.0
    save("kitchen_floor", Shape().quad((-w, 0, d), (w, 0, d), (w, 0, -d), (-w, 0, -d), (0, 0, 6, 4.5)))
    save("kitchen_ceiling", Shape().quad((-w, h, -d), (w, h, -d), (w, h, d), (-w, h, d), (0, 0, 5, 4)))
    s = Shape().quad((-w, 0, -d), (w, 0, -d), (w, h, -d), (-w, h, -d), (0, 0, 5, 1)).quad((w, 0, d), (-w, 0, d), (-w, h, d), (w, h, d), (0, 0, 5, 1))
    save("kitchen_walls", s.quad((-w, 0, d), (-w, 0, -d), (-w, h, -d), (-w, h, d), (0, 0, 4, 1)).quad((w, 0, -d), (w, 0, d), (w, h, d), (w, h, -d), (0, 0, 4, 1)))

    s = Shape().box((0, 0.05, 0), (1.9, 0.1, 0.9), IRON).box((0, 0.96, 0), (2.04, 0.08, 1.06), COUNTER)
    for x in (-0.5, 0.5): s.box((x, 0.51, 0), (1.0, 0.82, 1.0), CABINET)
    save("counter", s)
    save("stove", Shape().box((0, 0.5, 0), (2.0, 1.0, 1.0), STEEL, front=OVEN, top=BURNER).box((0, 1.15, -0.46), (2.0, 0.3, 0.08), STEEL))
    save("fridge", Shape().box((0, 1.2, 0), (1.4, 2.4, 1.0), STEEL, front=FRIDGE))
    s = Shape().box((0, 0.94, 0), (4.0, 0.12, 1.8), WOOD)
    for x in (-1.8, 1.8):
        for z in (-0.7, 0.7): s.box((x, 0.44, z), (0.2, 0.88, 0.2), WOOD)
    save("table", s.box((0, 0.3, 0), (3.5, 0.08, 0.14), WOOD))
    s = Shape()
    for y in (0, 0.75): s.box((0, y, 0), (3.0, 0.08, 0.4), WOOD)
    for i, r in enumerate((TOMATO, GREEN, ORANGE, GLASS, CHEESE, GLASS, TOMATO, GREEN)):
        s.add(Shape().lathe([(0, 0.13), (0.32, 0.13), (0.36, 0.08)], 8, r, None, IRON), (-1.2 + (i % 4) * 0.75, 0.04 + 0.75 * (i // 4), 0))
    save("shelf", s)
    s = Shape().box((0, 1.3, -0.02), (1.7, 2.6, 0.7), WOOD)
    for x in (-0.42, 0.42):
        for y in (0.68, 1.93): s.box((x, y, 0.34), (0.8, 1.16, 0.08), CABINET)
    save("cupboard", s)
    s = Shape().lathe([(0, 0.34), (0.5, 0.36)], 12, STEEL, STEEL).lathe([(0.4, 0.33), (0.41, 0.001)], 12, ORANGE)
    for x in (-0.42, 0.42): s.box((x, 0.38, 0), (0.14, 0.06, 0.16), IRON)
    save("pot", s)
    save("lamp", Shape().lathe([(0.3, 0.02), (1.2, 0.02)], 4, IRON).lathe([(0, 0.55), (0.35, 0.1)], 10, TOMATO).lathe([(0.001, 0.54), (0.34, 0.09)], 10, EGG))
    s = Shape().box((0, 0, 0), (2.4, 1.7, 0.12), WOOD).box((0, 0, 0.05), (2.1, 1.4, 0.1), GLASS)
    save("window", s.box((0, 0, 0.09), (0.1, 1.4, 0.08), WOOD).box((0, 0, 0.09), (2.1, 0.1, 0.08), WOOD))
    save("blackboard", Shape().box((0, 0, 0), (2.4, 2.0, 0.1), (0.02, 0.45, 0.04, 0.5), front=FULL))
    s = Shape().lathe([(0.62, 0.3), (0.7, 0.3)], 10, WOOD, WOOD, WOOD)
    for x in (-0.17, 0.17):
        for z in (-0.17, 0.17): s.box((x, 0.31, z), (0.07, 0.62, 0.07), WOOD)
    save("stool", s)
    save("sack", Shape().add(Shape().ball(0.5, EGG, 8, 6, (1, 1.15, 0.85), 0.05, 4), (0, 0.5, 0)).lathe([(1.0, 0.12), (1.2, 0.22)], 7, EGG))

    save("tomato", Shape().ball(0.2, TOMATO, 10, 7, (1, 0.85, 1)).lathe([(0.15, 0.13), (0.24, 0)], 5, GREEN))
    s = Shape().add(Shape().plate([(-0.3, 0), (0.25, -0.2), (0.25, 0.2)], 0.24, CHEESE), turn=(-90, 0, 0))
    save("cheese", s)
    s = Shape().ball(0.15, FISH, 9, 7, (2.2, 1.1, 0.55)).add(Shape().plate([(0, 0), (0.24, -0.17), (0.18, 0), (0.24, 0.17)], 0.04, FISH), (0.28, 0, 0))
    s.add(Shape().plate([(-0.12, 0), (0.12, 0), (0.1, 0.12)], 0.03, FISH), (0, 0.14, 0))
    for z in (-0.06, 0.06): s.add(Shape().ball(0.03, IRON, 5, 4), (-0.23, 0.04, z))
    save("fish", s)
    save("egg", Shape().ball(0.15, EGG, 10, 8, (1, 1.3, 1)))
    s = Shape().lathe([(-0.3, 0.005), (0.15, 0.1), (0.2, 0.05)], 9, ORANGE, None, ORANGE)
    for i in range(3): s.add(Shape().lathe([(0, 0.035), (0.26, 0)], 4, GREEN), (0, 0.17, 0), (24, i * 120, 0))
    save("carrot", s)
    save("ladle", Shape().box((0, -0.3, 0), (0.05, 0.7, 0.04), STEEL).add(Shape().lathe([(-0.12, 0.01), (-0.08, 0.1), (0, 0.13)], 8, STEEL), (0, -0.62, 0.1)))


# ------------------------------------------------------------ people: the four characters share these parts

def people():
    p = t.skin_part
    skin, hair = p(t.PLAIN_SKIN), p(t.HAIR)
    s = Shape().box((0, 0.25, 0), (0.52, 0.5, 0.46), skin, front=p(t.FACE), left=p(t.HEAD_SIDE), right=p(t.HEAD_SIDE), back=p(t.HEAD_BACK), top=p(t.HEAD_TOP))
    s.box((0, 0.17, 0.25), (0.08, 0.09, 0.07), skin)
    for x in (-1, 1): s.box((x * 0.275, 0.22, 0.02), (0.05, 0.12, 0.1), skin)
    save("head", s)
    save("torso", Shape().box((0, 0.31, 0), (0.56, 0.64, 0.3), p(t.FLANK), front=p(t.CHEST), back=p(t.BACK), top=p((130, 66, 28, 20))))
    save("arm", Shape().box((0, -0.24, 0), (0.17, 0.62, 0.19), p(t.ARM), bottom=skin, top=p((2, 146, 28, 8))))
    shoe = p((34, 226, 28, 12))
    save("leg", Shape().box((0, -0.375, 0), (0.23, 0.75, 0.26), p(t.LEG), bottom=shoe).box((0, -0.68, 0.06), (0.25, 0.14, 0.4), shoe))

    s = Shape().box((0, 0.5, -0.02), (0.6, 0.12, 0.54), hair).box((0, 0.2, -0.26), (0.6, 0.56, 0.12), hair)
    for x in (-1, 1): s.box((x * 0.31, 0.2, -0.08), (0.1, 0.62, 0.34), hair)
    s.add(Shape().box((0, 0, 0), (0.34, 0.1, 0.08), hair), (-0.16, 0.44, 0.25), (0, 0, 24))
    save("hair_gwen", s)
    s = Shape()
    for i in range(6): s.add(Shape().lathe([(0, 0.1), (0.36 - 0.03 * abs(i - 2), 0)], 4, hair, smooth=False), (0, 0.46, 0.2 - i * 0.09), (-22 * (i - 1.5) / 3, 45, 0))
    save("hair_duncan", s)
    s = Shape().box((0, 0.52, -0.02), (0.56, 0.12, 0.5), hair).add(Shape().box((0, 0, 0), (0.5, 0.16, 0.18), hair), (0.02, 0.56, 0.2), (-25, 0, 6))
    save("hair_chris", s.box((0, 0.36, -0.24), (0.54, 0.3, 0.06), hair))
    save("hat_chef", Shape().lathe([(0.42, 0.29), (0.66, 0.3), (0.72, 0.38), (0.9, 0.4), (1.02, 0.25), (1.04, 0.001)], 12, hair, hair))


t.paint_all(TEXTURES, OLD / "TotalDramaIslandPoster.png")
camp(); kitchen(); people()
for name, count in sorted(total.items(), key=lambda v: -v[1]): print(f"{count:5} {name}")
print(len(total), "models,", sum(total.values()), "triangles")
