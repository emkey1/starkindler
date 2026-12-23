# Draws the app icon: a round voxel world, a Spire kindling a star, and your ship. Needs cairocffi and Pillow.
import cairocffi as C, math, random, sys
from PIL import Image
S = 1024; surf = C.ImageSurface(C.FORMAT_ARGB32, S, S); c = C.Context(surf); random.seed(11)
def rr(x, y, w, h, r):
    c.new_sub_path(); c.arc(x + w - r, y + r, r, -math.pi / 2, 0); c.arc(x + w - r, y + h - r, r, 0, math.pi / 2); c.arc(x + r, y + h - r, r, math.pi / 2, math.pi); c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi); c.close_path()
def glow(x, y, r, col, a, inner=0):
    g = C.RadialGradient(x, y, inner, x, y, r); g.add_color_stop_rgba(0, *col, a); g.add_color_stop_rgba(.35, *col, a * .38); g.add_color_stop_rgba(1, *col, 0); c.set_source(g); c.rectangle(x - r, y - r, 2 * r, 2 * r); c.fill()
mix = lambda a, b, t: tuple(p + (q - p) * t for p, q in zip(a, b))
rr(100, 100, 824, 824, 186); c.clip()
g = C.LinearGradient(0, 100, 0, 924); g.add_color_stop_rgb(0, .07, .05, .20); g.add_color_stop_rgb(.5, .13, .08, .30); g.add_color_stop_rgb(1, .05, .06, .17); c.set_source(g); c.paint()
glow(250, 300, 420, (.55, .18, .62), .42); glow(850, 640, 430, (.10, .42, .70), .40)
for i in range(150):
    x, y = random.uniform(110, 914), random.uniform(110, 914); c.arc(x, y, random.choice([1.3, 1.8, 2.6, 3.6]), 0, 7); c.set_source_rgba(1, .95, .88, random.uniform(.25, .95)); c.fill()
SX, SY = 512, 226                                             # the star being kindled
glow(SX, SY, 520, (1, .62, .25), .85)
# ---- voxels: isometric, seen from +x +y +z
def draw(vox, U, ox, oy, shade):
    a, b = U * .8660254, U * .5
    def poly(p, col):
        c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.close_path(); c.set_source_rgb(*[max(0, min(1, v)) for v in col]); c.fill_preserve(); c.set_line_width(.9); c.stroke()
    for (x, y, z) in sorted(vox, key=lambda p: (p[0] + p[1] + p[2], p[1])):
        X = ox + (x - z) * a; Y = oy + (x + z) * b - y * U; col, em = vox[(x, y, z)]
        for n, pts in (((0, 1, 0), [(X, Y - U), (X + a, Y - U + b), (X, Y), (X - a, Y - U + b)]), ((0, 0, 1), [(X - a, Y - U + b), (X, Y), (X, Y + U), (X - a, Y + b)]), ((1, 0, 0), [(X + a, Y - U + b), (X, Y), (X, Y + U), (X + a, Y + b)])):
            if (x + n[0], y + n[1], z + n[2]) in vox: continue
            occ = 0
            if n[1]: occ = sum((x + i, y + 1, z + j) in vox for i in (-1, 0, 1) for j in (-1, 0, 1))
            poly(pts, col if em else shade((x, y, z), n, col, occ))
def noise(x, y, z): return math.sin(x * .47 + 1.3) * math.cos(z * .41 + .4) + .6 * math.sin(y * .52 + x * .23 + 2.1) * math.cos(z * .33 - y * .19) + .35 * math.sin(x * .93 - z * .81 + 4)
R = 9.6; world = {}; N = 13
for x in range(-N, N + 1):
    for y in range(-N, N + 1):
        for z in range(-N, N + 1):
            d = math.sqrt(x * x + y * y + z * z)
            if d < R - 3 or d > R + 2.6: continue
            k = R / max(d, .01); h = noise(x * k, y * k, z * k); top = max(0, 1 - math.hypot(x, z) / 4) if y > 0 else 0; h = max(h, .55 * top + h * (1 - top)); land = h > .02; surf_r = R + (.0 if not land else .55 + (1.2 if h > .85 else 0))
            if d > surf_r: continue
            depth = surf_r - d; j = random.uniform(.93, 1.07)
            if not land: col = (.13, .47, .80)
            elif h < .16: col = (.93, .80, .50)
            elif h > .95: col = (.95, .96, 1)
            elif depth > 1.05: col = (.47, .31, .24)
            else: col = (.27, .72, .35) if h < .6 else (.19, .58, .33)
            world[(x, y, z)] = (tuple(v * j for v in col), False)
for (tx, tz, leaf) in ((-5, 4, (.93, .36, .66)), (4, 5, (.93, .36, .66)), (6, -1, (.20, .66, .36)), (-1, 7, (.20, .66, .36)), (-7, -1, (.93, .36, .66)), (2, -6, (.2, .66, .36)), (7, 4, (.93, .36, .66))): # trees
    ty = max((y for (x, y, z) in world if x == tx and z == tz), default=None)
    if ty is None or ty < 1: continue
    for k in (1, 2): world[(tx, ty + k, tz)] = ((.42, .27, .20), False)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            for k in (3, 4):
                if k == 3 or (i == 0 or j == 0): world.setdefault((tx + i, ty + k, tz + j), (leaf, False))
gy = max(y for (x, y, z) in world if x == 0 and z == 0)       # the Spire: stepped white tower with a burning tip
for i in (-1, 0, 1):
    for j in (-1, 0, 1): world[(i, gy + 1, j)] = ((.62, .66, .76), False)
for k in range(2, 6): world[(0, gy + k, 0)] = ((.93, .94, 1), False)
for i, j in ((1, 0), (0, 1), (-1, 0), (0, -1)): world[(i, gy + 2, j)] = ((.98, .60, .18), False)
world[(0, gy + 6, 0)] = ((1, .92, .62), True)
OX, OY, U = 512, 742, 24.0
L = (.38, .90, .22)
def shade(p, n, col, occ):
    d = math.sqrt(sum(v * v for v in p)) or 1; s = tuple(v / d for v in p); round_ = max(0, .5 + .62 * sum(a * b for a, b in zip(s, L))); face = {(0, 1, 0): 1.12, (0, 0, 1): .80, (1, 0, 0): .62}[n]; k = round_ * face * (1 - .07 * occ); near = max(0, 1 - math.hypot(p[0], p[1] - R, p[2]) / 7.5) if p[1] > 0 else 0
    lit = tuple(v * k for v in col); lit = tuple(a + b * near * .30 * (1 if n[1] else .55) for a, b in zip(lit, (1, .62, .22))); return mix(lit, (.10, .07, .26), max(0, .50 - round_ * .55))
glow(OX, OY - 10, 345, (.40, .66, 1), .55, 215)                # air
draw(world, U, OX, OY, shade)
# ---- beam and star
tipY = OY - (gy + 6) * U - U
for w, a in ((74, .26), (34, .55), (15, 1)):
    g = C.LinearGradient(SX - w / 2, 0, SX + w / 2, 0)
    for p, q in ((0, 0), (.5, a), (1, 0)): g.add_color_stop_rgba(p, 1, .86 if w < 40 else .66, .55 if w < 40 else .28, q)
    c.set_source(g); c.rectangle(SX - w / 2, SY, w, tipY - SY + 6); c.fill()
glow(SX, tipY + 8, 70, (1, .82, .45), .95); glow(SX, SY, 215, (1, .90, .62), 1)
for i in range(16):
    a = i * math.pi / 8; r = (112 if i % 8 == 0 else 138) if i % 4 == 0 else 74 if i % 4 == 2 else 35; (c.line_to if i else c.move_to)(SX + math.sin(a) * r, SY - math.cos(a) * r)
c.close_path(); c.set_source_rgb(1, .97, .86); c.fill()
# ---- the ship, climbing away on the right
ship = {}; W_, O_, B_, D_ = (.95, .95, .98), (1, .60, .16), (.25, .74, 1), (.27, .29, .38)
for z in range(-6, 5):
    for x in (-1, 0, 1):
        for y in (0, 1):
            if z < -4 and (x or y): continue
            ship[(x, y, z)] = ((O_ if z in (-1, 0) else W_), False)
for z in (-3, -2): ship[(0, 2, z)] = (B_, False)
for z in range(0, 5):
    for x in range(2, 7):
        if x - 1 <= z + 2: ship[(x, 0, z)] = ((O_ if x == 6 or z == 4 else W_), False); ship[(-x, 0, z)] = ((O_ if x == 6 or z == 4 else W_), False)
for x in (-1, 1): ship[(x, 2, 4)] = (O_, False); ship[(x, 3, 4)] = (O_, False)
for x in (-1, 0, 1): ship[(x, 0, 5)] = (D_, False); ship[(x, 1, 5)] = (D_, False)
u = 13.2; hx, hy = 762, 396
def tail(w, a, col, l):
    ex, ey = hx - 5.5 * u * .866, hy + 5.5 * u * .5; g = C.LinearGradient(ex, ey, ex - l * .866, ey + l * .5); g.add_color_stop_rgba(0, *col, a); g.add_color_stop_rgba(1, *col, 0); c.set_source(g); c.move_to(ex - w * .5, ey - w * .866); c.line_to(ex + w * .5, ey + w * .866); c.line_to(ex - l * .866, ey + l * .5); c.close_path(); c.fill()
tail(24, .55, (.35, .75, 1), 250); tail(13, .95, (.85, .96, 1), 170)
draw(ship, u, hx, hy, lambda p, n, col, occ: tuple(v * {(0, 1, 0): 1.08, (0, 0, 1): .84, (1, 0, 0): .60}[n] * (1 - .03 * occ) for v in col))
# ---- a soft inner edge keeps the shape crisp on dark docks
c.reset_clip(); rr(101.5, 101.5, 821, 821, 185); c.set_line_width(3); g = C.LinearGradient(0, 100, 0, 924); g.add_color_stop_rgba(0, 1, 1, 1, .34); g.add_color_stop_rgba(1, 1, 1, 1, .06); c.set_source(g); c.stroke()
surf.write_to_png(sys.argv[1] + '.png'); im = Image.open(sys.argv[1] + '.png').convert('RGBA'); im.save(sys.argv[1] + '.icns', sizes=[(16, 16), (32, 32), (64, 64), (128, 128), (256, 256), (512, 512), (1024, 1024)])
