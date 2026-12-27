"""Paint every texture of the game as a 24-bit BMP. Used by make_art.py."""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
random = np.random.default_rng(7)


def noise(size, cells):
    """Smooth random picture between 0 and 1 that repeats without a visible seam."""
    grid = np.pad(random.random((cells, cells)), 2, mode="wrap")
    step = size // cells
    big = Image.fromarray((grid * 255).astype(np.uint8)).resize(((cells + 4) * step,) * 2, Image.BICUBIC)
    return np.asarray(big, float)[2 * step:2 * step + size, 2 * step:2 * step + size] / 255


def cloudy(size, color, strength=0.3, cells=(4, 8, 16, 32)):
    n = sum(noise(size, c) for c in cells) / len(cells)
    grain = random.random((size, size)) - 0.5
    light = 1 + strength * (n - 0.5) * 2 + strength * 0.25 * grain
    return Image.fromarray(np.clip(np.array(color)[None, None] * light[..., None], 0, 255).astype(np.uint8))


def streaks(size, color, strength=0.35, vertical=True):
    """Wood grain: noise stretched in one direction."""
    small = (noise(size, 32) + noise(size, 16)) / 2
    long = np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((size, size * 8), Image.BICUBIC), float)[:size] / 255
    light = 1 + strength * (long - 0.5) * 2
    if not vertical: light = light.T
    return Image.fromarray(np.clip(np.array(color)[None, None] * light[..., None], 0, 255).astype(np.uint8))


def shade(color, k): return tuple(int(max(0, min(255, c * k))) for c in color)


def planks(size, color, boards=4, vertical=False):
    im = Image.new("RGB", (size, size))
    b = size // boards
    for i in range(boards):
        part = streaks(size, shade(color, 0.86 + 0.28 * random.random()), 0.22, vertical).crop((0, 0, b, size) if vertical else (0, 0, size, b))
        im.paste(part, (i * b, 0) if vertical else (0, i * b))
    d = ImageDraw.Draw(im)
    for i in range(boards):
        line = max(1, size // 64)
        if vertical: d.rectangle((i * b, 0, i * b + line, size), fill=shade(color, 0.45))
        else: d.rectangle((0, i * b, size, i * b + line), fill=shade(color, 0.45))
        for q in (0.08, 0.92):
            x, y = (i * b + b / 2, size * q) if vertical else (size * q, i * b + b / 2)
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=shade(color, 0.4))
    return im


def leaves(size, color):
    im = cloudy(size, shade(color, 0.8), 0.25)
    d = ImageDraw.Draw(im)
    for _ in range(size * 5):
        x, y, l = random.random() * size, random.random() * size, size / 18
        d.line((x, y, x + (random.random() - 0.5) * l, y + l), fill=shade(color, 0.7 + 0.7 * random.random()), width=2)
    return im


def shingles(size, color, rows=6):
    im = Image.new("RGB", (size, size))
    d, h = ImageDraw.Draw(im), size / rows
    for r in range(rows):
        for c in range(-1, 5):
            x = (c + (r % 2) / 2) * size / 4
            d.rectangle((x, r * h, x + size / 4 - 2, (r + 1) * h), fill=shade(color, 0.8 + 0.35 * random.random()))
        d.rectangle((0, (r + 1) * h - 3, size, (r + 1) * h), fill=shade(color, 0.5))
    return im


def rings(size, color):
    im = Image.new("RGB", (size, size), shade(color, 0.6))
    d = ImageDraw.Draw(im)
    for i in range(9, 0, -1):
        r = size / 2 * i / 9
        d.ellipse((size / 2 - r, size / 2 - r, size / 2 + r, size / 2 + r), fill=shade(color, 0.8 + 0.3 * (i % 2)))
    return im


def window(size):
    im = planks(size, (150, 95, 50), 4)
    d, m = ImageDraw.Draw(im), size // 8
    d.rectangle((m, m, size - m, size - m), fill=(120, 190, 220))
    d.polygon([(m, size * 0.6), (size * 0.6, m), (size * 0.8, m), (m, size * 0.8)], fill=(175, 222, 240))
    d.rectangle((size / 2 - 4, m, size / 2 + 4, size - m), fill=(110, 68, 35))
    d.rectangle((m, size / 2 - 4, size - m, size / 2 + 4), fill=(110, 68, 35))
    return im


def door(size, color):
    im = planks(size, color, 5, True)
    d = ImageDraw.Draw(im)
    for y in (0.2, 0.75): d.rectangle((0, size * y, size, size * y + size / 14), fill=shade(color, 0.55))
    d.ellipse((size * 0.8, size * 0.48, size * 0.9, size * 0.58), fill=(235, 190, 60))
    return im


def sheet(tiles, size=128):
    """Put up to 16 pictures into one 4 x 4 sheet."""
    im = Image.new("RGB", (size * 4, size * 4))
    for i, t in enumerate(tiles): im.paste(t.resize((size, size)), ((i % 4) * size, (i // 4) * size))
    return im


def text(im, words, box, color, size):
    d = ImageDraw.Draw(im)
    font = ImageFont.truetype(FONT, size)
    x0, y0, x1, y1 = d.textbbox((0, 0), words, font=font)
    d.text(((box[0] + box[2] - x1 - x0) / 2, (box[1] + box[3] - y1 - y0) / 2), words, fill=color, font=font)


# ---------------------------------------------------------------- characters

S = 2          # pixels per unit of the 256 x 256 skin plan
FACE, HEAD_SIDE, HEAD_BACK, HEAD_TOP = (0, 0, 64, 64), (64, 0, 64, 64), (128, 0, 64, 64), (192, 0, 64, 64)
CHEST, BACK, FLANK, HAIR = (0, 64, 64, 80), (64, 64, 64, 80), (128, 64, 32, 80), (192, 64, 64, 64)
ARM, LEG, PLAIN_SKIN, EXTRA = (0, 144, 32, 96), (32, 144, 32, 96), (64, 144, 64, 64), (128, 144, 64, 64)


def skin_part(area):
    """Skin plan rectangle (x, y from the top, w, h) to texture coordinates."""
    x, y, w, h = area
    return (x + 1) / 256, 1 - (y + h - 1) / 256, (x + w - 1) / 256, 1 - (y + 1) / 256


class Skin:
    def __init__(self, skin, hair):
        self.im = Image.new("RGB", (256 * S * 4, 256 * S * 4), skin)
        self.d, self.skin, self.hair = ImageDraw.Draw(self.im), skin, hair

    def rect(self, area, x0, y0, x1, y1, color):
        """x and y go from 0 to 1 inside the area, y down."""
        x, y, w, h = (v * S * 4 for v in area)
        self.d.rectangle((x + x0 * w, y + y0 * h, x + x1 * w, y + y1 * h), fill=color)

    def oval(self, area, cx, cy, rx, ry, color):
        x, y, w, h = (v * S * 4 for v in area)
        self.d.ellipse((x + (cx - rx) * w, y + (cy - ry) * h, x + (cx + rx) * w, y + (cy + ry) * h), fill=color)

    def shape(self, area, points, color):
        x, y, w, h = (v * S * 4 for v in area)
        self.d.polygon([(x + px * w, y + py * h) for px, py in points], fill=color)

    def eyes(self, iris, lid, y=0.5, r=0.12):
        for cx in (0.31, 0.69):
            self.oval(FACE, cx, y, r + 0.02, r + 0.02, lid)
            self.oval(FACE, cx, y + 0.01, r, r * 0.95, (250, 250, 250))
            self.oval(FACE, cx + (0.5 - cx) * 0.15, y + 0.02, r * 0.45, r * 0.5, iris)
            self.oval(FACE, cx + (0.5 - cx) * 0.15, y + 0.02, r * 0.2, r * 0.25, (10, 10, 12))

    def hair_around(self, fringe=0.2):
        for area in (HEAD_BACK, HEAD_TOP, HAIR): self.rect(area, 0, 0, 1, 1, self.hair)
        self.rect(HEAD_SIDE, 0, 0, 1, 0.55, self.hair)
        self.rect(FACE, 0, 0, 1, fringe, self.hair)

    def save(self, path):
        im = self.im.resize((256 * S, 256 * S), Image.LANCZOS)
        a = np.asarray(im, float) * (1 + 0.05 * (random.random((256 * S, 256 * S)) - 0.5))[..., None]
        Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(path)


def limbs(s, sleeve, sleeve_end, trousers, trousers_end, shoes):
    s.rect(ARM, 0, 0, 1, sleeve_end, sleeve)
    s.rect(LEG, 0, 0, 1, trousers_end, trousers)
    s.rect(LEG, 0, 0.82, 1, 1, shoes)


def torso(s, color, belt=None):
    for area in (CHEST, BACK, FLANK):
        s.rect(area, 0, 0, 1, 1, color)
        if belt: s.rect(area, 0, 0.84, 1, 1, belt)


def gwen(path):
    s = Skin((236, 212, 200), (28, 34, 42))
    teal, purple, black = (38, 150, 150), (140, 51, 191), (30, 28, 38)
    s.hair_around(0.14)
    for x in (0.1, 0.55, 0.85): s.rect(HAIR, x, 0, x + 0.12, 1, teal)
    for x in (0.15, 0.7): s.rect(HEAD_BACK, x, 0, x + 0.12, 1, teal); s.rect(HEAD_TOP, x, 0, x + 0.12, 1, teal)
    s.shape(FACE, [(0, 0.1), (0.62, 0.1), (0.1, 0.42), (0, 0.5)], s.hair)
    s.shape(FACE, [(0.62, 0.1), (1, 0.1), (1, 0.45), (0.92, 0.38)], teal)
    s.eyes((40, 60, 70), black)
    s.rect(FACE, 0.38, 0.79, 0.62, 0.84, (30, 90, 100))
    torso(s, black, purple)
    s.shape(CHEST, [(0.3, 0), (0.7, 0), (0.5, 0.22)], s.skin)
    s.rect(CHEST, 0.46, 0.22, 0.54, 0.84, purple)
    limbs(s, purple, 0.55, purple, 0.3, black)
    s.rect(ARM, 0, 0.45, 1, 0.55, teal)
    s.rect(LEG, 0, 0.3, 1, 0.82, teal)
    s.save(path)


def duncan(path):
    s = Skin((226, 178, 145), (30, 28, 28))
    green, black = (60, 190, 85), (34, 32, 36)
    s.hair_around(0.1)
    s.rect(HAIR, 0, 0, 1, 1, green)
    s.rect(HEAD_TOP, 0.3, 0, 0.7, 1, green)
    s.eyes((70, 120, 170), (120, 85, 65))
    s.shape(FACE, [(0.12, 0.27), (0.88, 0.27), (0.86, 0.35), (0.5, 0.41), (0.14, 0.35)], black)
    s.rect(FACE, 0.34, 0.79, 0.72, 0.83, (120, 60, 50))
    s.oval(FACE, 0.5, 0.92, 0.06, 0.05, s.hair)
    s.oval(FACE, 0.74, 0.25, 0.025, 0.025, (220, 220, 225))
    torso(s, black, (90, 84, 60))
    s.rect(CHEST, 0, 0, 1, 0.06, (150, 150, 155))
    s.oval(CHEST, 0.5, 0.4, 0.24, 0.18, (235, 235, 235))
    s.rect(CHEST, 0.38, 0.5, 0.62, 0.64, (235, 235, 235))
    for x in (0.4, 0.6): s.oval(CHEST, x, 0.41, 0.07, 0.06, black)
    for x in (0.44, 0.5, 0.56): s.rect(CHEST, x - 0.008, 0.55, x + 0.008, 0.64, black)
    limbs(s, black, 0.32, (92, 110, 82), 0.6, (190, 40, 40))
    s.rect(ARM, 0, 0.32, 1, 0.6, (225, 205, 120))
    s.rect(ARM, 0, 0.78, 1, 0.84, black)
    s.save(path)


def chef(path):
    s = Skin((122, 82, 58), (28, 22, 20))
    white = (245, 243, 236)
    s.rect(HAIR, 0, 0, 1, 1, white)
    s.eyes((40, 25, 20), (80, 50, 36), 0.46, 0.1)
    s.shape(FACE, [(0.1, 0.2), (0.5, 0.36), (0.9, 0.2), (0.9, 0.29), (0.5, 0.45), (0.1, 0.29)], s.hair)
    s.oval(FACE, 0.5, 0.62, 0.1, 0.08, (104, 68, 48))
    s.rect(FACE, 0.28, 0.77, 0.72, 0.82, (60, 30, 26))
    s.oval(FACE, 0.5, 0.93, 0.09, 0.07, s.hair)
    torso(s, (74, 92, 120))
    s.rect(CHEST, 0.1, 0.12, 0.9, 1, white)
    s.rect(CHEST, 0.28, 0, 0.36, 0.12, white); s.rect(CHEST, 0.64, 0, 0.72, 0.12, white)
    s.oval(CHEST, 0.3, 0.7, 0.1, 0.06, (190, 70, 50)); s.oval(CHEST, 0.68, 0.45, 0.06, 0.04, (150, 110, 60))
    limbs(s, (74, 92, 120), 0.35, (62, 66, 78), 0.82, (36, 32, 32))
    s.save(path)


def chris(path):
    s = Skin((228, 184, 146), (26, 22, 24))
    blue, white = (52, 128, 158), (240, 240, 236)
    s.hair_around(0.18)
    s.eyes((40, 40, 40), (150, 110, 85))
    for x in (0.18, 0.56): s.rect(FACE, x, 0.29, x + 0.26, 0.34, s.hair)
    s.shape(FACE, [(0.24, 0.72), (0.76, 0.72), (0.66, 0.87), (0.34, 0.87)], white)
    s.rect(FACE, 0.24, 0.7, 0.76, 0.73, (130, 70, 55))
    for i in range(14): s.oval(FACE, 0.16 + 0.05 * i, 0.94, 0.008, 0.012, (150, 116, 92))
    torso(s, blue)
    s.rect(CHEST, 0.32, 0, 0.68, 1, white)
    s.shape(CHEST, [(0.36, 0), (0.64, 0), (0.5, 0.16)], s.skin)
    limbs(s, blue, 0.4, (190, 170, 128), 0.55, (88, 62, 44))
    s.save(path)


# ---------------------------------------------------------------- flags, signs, poster

def flag(path, color, emblem):
    im = cloudy(256, color, 0.08).resize((1024, 1024))
    d, light = ImageDraw.Draw(im), (255, 250, 235)
    d.ellipse((232, 212, 792, 812), fill=shade(color, 0.72))
    if emblem == "bass":
        d.ellipse((330, 420, 640, 610), fill=light)
        d.polygon([(610, 515), (740, 410), (740, 620)], fill=light)
        d.polygon([(430, 430), (560, 330), (580, 450)], fill=light)
        d.ellipse((390, 470, 425, 505), fill=color)
        d.polygon([(330, 500), (420, 545), (340, 560)], fill=shade(color, 0.72))
    if emblem == "gopher":
        d.ellipse((380, 380, 644, 700), fill=light)
        for x in (360, 580): d.ellipse((x, 300, x + 90, 400), fill=light)
        for x in (440, 545): d.ellipse((x, 450, x + 45, 505), fill=color)
        d.ellipse((490, 530, 534, 565), fill=color)
        d.rectangle((485, 590, 539, 670), fill=(255, 255, 255), outline=color, width=6)
    if emblem == "star":
        d.polygon([(512 + r * math.sin(a), 512 - r * math.cos(a)) for i in range(10) for a, r in [(math.pi * i / 5, 250 if i % 2 == 0 else 105)]], fill=light)
    im.resize((256, 256), Image.LANCZOS).save(path)


def sign(path):
    """Four boards with text, one under the other."""
    im = Image.new("RGB", (512, 512))
    for i, words in enumerate(("BARREL ALLEY", "LAGOON", "MOUNTAIN", "CHEF'S CABIN")):
        im.paste(planks(512, (196, 142, 80), 4).crop((0, 0, 512, 128)), (0, i * 128))
        text(im, words, (0, i * 128, 512, i * 128 + 128), (70, 36, 16), 50)
    im.save(path)


def totem(path):
    """Three faces, one under the other. The right half is the plain side."""
    im = Image.new("RGB", (512, 768))
    d = ImageDraw.Draw(im)
    for i, (base, eye) in enumerate((((196, 62, 44), (250, 210, 70)), ((52, 140, 150), (250, 240, 220)), ((224, 160, 50), (60, 40, 30)))):
        y = i * 256
        im.paste(streaks(512, base, 0.2).crop((0, 0, 512, 256)), (0, y))
        d.rectangle((0, y, 512, y + 14), fill=shade(base, 0.5))
        for x in (44, 148):
            d.ellipse((x, y + 60, x + 64, y + 124), fill=(245, 240, 225)); d.ellipse((x + 18, y + 80, x + 46, y + 108), fill=(30, 24, 24))
            d.polygon([(x - 8, y + 46), (x + 72, y + 46), (x + 72 if x < 100 else x - 8, y + 70)], fill=shade(base, 0.4))
        d.rectangle((60, y + 172, 196, y + 222), fill=(70, 26, 22))
        for k in range(5): d.rectangle((66 + k * 26, y + 172, 86 + k * 26, y + 196), fill=(248, 244, 230))
        for k in range(4): d.polygon([(270 + k * 60, y + 200), (300 + k * 60, y + 80), (330 + k * 60, y + 200)], fill=shade(eye, 0.9))
    im.resize((512, 512), Image.LANCZOS).save(path)


def blackboard(path):
    im = cloudy(512, (44, 66, 54), 0.12)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 511, 511), outline=(130, 84, 44), width=26)
    text(im, "CHEF'S KITCHEN", (0, 50, 512, 120), (235, 235, 225), 44)
    for i, words in enumerate(("NO RUNNING", "NO WHINING", "NO SECOND", "HELPINGS!")): text(im, words, (0, 150 + i * 75, 512, 220 + i * 75), (245, 214, 120), 44)
    im.save(path)


def walls(path):
    """Kitchen wall: white tiles below, warm plaster above."""
    im = cloudy(512, (222, 186, 120), 0.08)
    d = ImageDraw.Draw(im)
    for r in range(4):
        for c in range(9):
            x = c * 64 - (r % 2) * 32
            d.rectangle((x + 2, 320 + r * 48 + 2, x + 62, 320 + r * 48 + 46), fill=shade((236, 236, 228), 0.93 + 0.1 * random.random()))
    d.rectangle((0, 304, 512, 320), fill=(196, 92, 52))
    im.save(path)


def floor(path):
    im = Image.new("RGB", (512, 512), (120, 110, 100))
    for r in range(4):
        for c in range(4):
            color = (232, 222, 200) if (r + c) % 2 == 0 else (176, 88, 60)
            im.paste(cloudy(128, shade(color, 0.95 + 0.1 * random.random()), 0.1, (4, 8, 16)).crop((0, 0, 124, 124)), (c * 128 + 2, r * 128 + 2))
    im.save(path)


def grass(path):
    im = cloudy(512, (96, 146, 62), 0.3, (4, 8, 16, 64))
    d = ImageDraw.Draw(im)
    for _ in range(5200):
        x, y = random.random() * 512, random.random() * 512
        d.line((x, y, x + random.random() * 8 - 4, y - 5 - random.random() * 7), fill=shade((112, 164, 66), 0.65 + 0.6 * random.random()))
    im.save(path)


def sand(path):
    a = np.asarray(cloudy(512, (237, 204, 132), 0.16, (4, 8, 32, 64)), float)
    y = np.arange(512)[:, None]
    ripple = np.sin(2 * math.pi * (y / 512 * 14 + 0.9 * noise(512, 4) * 2)) * 0.025
    Image.fromarray(np.clip(a * (1 + ripple[..., None]), 0, 255).astype(np.uint8)).save(path)


def paint_all(folder, poster):
    p = lambda name: f"{folder}/{name}.bmp"
    brown, dark, orange, grey = (150, 104, 62), (92, 60, 38), (226, 112, 40), (140, 138, 134)
    sheet([streaks(128, dark), planks(128, (186, 130, 74)), planks(128, (128, 82, 46)), rings(128, (206, 158, 98)),
           leaves(128, (44, 112, 66)), leaves(128, (84, 148, 62)), cloudy(128, grey, 0.35), cloudy(128, (98, 98, 102), 0.35),
           shingles(128, orange), window(128), door(128, (150, 84, 44)), cloudy(128, (92, 92, 98), 0.2),
           cloudy(128, (246, 196, 52), 0.18), cloudy(128, (244, 240, 230), 0.06), cloudy(128, (206, 46, 40), 0.15), cloudy(128, (22, 18, 18), 0.2)]).save(p("camp"))
    cheese = cloudy(128, (250, 204, 74), 0.08); d = ImageDraw.Draw(cheese)
    for x, y, r in ((30, 40, 12), (80, 28, 9), (96, 84, 14), (48, 92, 10)): d.ellipse((x - r, y - r, x + r, y + r), fill=(218, 160, 40))
    oven = cloudy(128, (70, 74, 82), 0.1); d = ImageDraw.Draw(oven)
    d.rectangle((14, 40, 114, 112), fill=(26, 24, 28)); d.rectangle((22, 48, 106, 104), fill=(150, 66, 24)); d.rectangle((14, 22, 114, 30), fill=(210, 210, 214))
    burner = cloudy(128, (52, 54, 60), 0.1); d = ImageDraw.Draw(burner)
    for x in (34, 94):
        for y in (34, 94): d.ellipse((x - 22, y - 22, x + 22, y + 22), fill=(24, 24, 26)); d.ellipse((x - 14, y - 14, x + 14, y + 14), outline=(236, 96, 30), width=4)
    cabinet = cloudy(128, (88, 150, 140), 0.08); d = ImageDraw.Draw(cabinet)
    d.rectangle((8, 8, 120, 120), outline=(52, 104, 98), width=5); d.ellipse((98, 56, 110, 68), fill=(236, 200, 90))
    fridge = cloudy(128, (206, 224, 226), 0.05); d = ImageDraw.Draw(fridge)
    d.rectangle((0, 44, 128, 48), fill=(130, 150, 154)); d.rectangle((104, 14, 111, 38), fill=(110, 120, 126)); d.rectangle((104, 56, 111, 92), fill=(110, 120, 126))
    d.rectangle((24, 62, 58, 92), fill=(250, 232, 140)); d.line((30, 72, 52, 72), fill=(90, 90, 90), width=2); d.line((30, 80, 48, 80), fill=(90, 90, 90), width=2)
    fish = cloudy(128, (120, 160, 186), 0.1); d = ImageDraw.Draw(fish)
    for r in range(8):
        for c in range(9): d.arc((c * 16 - (r % 2) * 8, r * 16, c * 16 + 16 - (r % 2) * 8, r * 16 + 16), 0, 180, fill=(78, 112, 142), width=2)
    sheet([cabinet, cloudy(128, (226, 214, 196), 0.2), cloudy(128, (176, 182, 190), 0.12), oven, burner, planks(128, (190, 132, 76)), fridge, cloudy(128, (150, 200, 214), 0.1),
           cloudy(128, (222, 52, 38), 0.12), cheese, fish, cloudy(128, (246, 236, 218), 0.05), cloudy(128, (240, 126, 36), 0.14), leaves(128, (74, 156, 58)),
           cloudy(128, (58, 60, 68), 0.2), cloudy(128, (255, 244, 208), 0.03)]).save(p("kitchen"))
    gwen(p("gwen")); duncan(p("duncan")); chef(p("chef")); chris(p("chris"))
    flag(p("flag_red"), (224, 41, 41), "bass"); flag(p("flag_blue"), (41, 97, 224), "gopher"); flag(p("flag_gold"), (250, 194, 26), "star")
    sign(p("sign")); totem(p("totem")); blackboard(p("blackboard"))
    walls(p("kitchen_wall")); floor(p("kitchen_floor")); planks(512, (170, 118, 70), 8).save(p("kitchen_ceiling"))
    grass(p("grass")); sand(p("sand"))
    Image.open(poster).convert("RGB").resize((768, 1152), Image.LANCZOS).save(p("poster"))
