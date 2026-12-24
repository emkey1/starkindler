# Draws the picture behind the icons in the Mac disk image, mac/dmg/background.png and background@2x.png. Needs cairocffi, Pillow
# and fontTools:  python3 tools/make_dmg_art.py Oxanium-SemiBold.woff ChakraPetch-Medium.woff
import cairocffi as C, io, math, pathlib, sys
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont
W, H, S = 640, 400, 4; surf = C.ImageSurface(C.FORMAT_RGB24, W * S, H * S); c = C.Context(surf); c.scale(S, S)
g = C.LinearGradient(0, 0, 0, H); [g.add_color_stop_rgb(p, *k) for p, k in ((0, (.99, .95, .88)), (.55, (.99, .90, .78)), (1, (.96, .80, .68)))]; c.set_source(g); c.paint() # pale, because Finder writes the names in black
def star(x, y, r, a):
    c.new_path(); [c.line_to(x + math.sin(k * math.pi / 4) * (r if k % 4 == 0 or k % 4 == 2 and 0 else r * .30 if k % 2 else r), y - math.cos(k * math.pi / 4) * (r * .30 if k % 2 else r)) for k in range(8)]; c.close_path(); c.set_source_rgba(1, 1, 1, a); c.fill()
g = C.RadialGradient(320, 190, 0, 320, 190, 230); g.add_color_stop_rgba(0, 1, 1, .96, .85); g.add_color_stop_rgba(1, 1, 1, .96, 0); c.set_source(g); c.paint()
for x, y, r, a in ((60, 60, 7, .9), (110, 118, 4, .8), (585, 70, 8, .9), (540, 128, 4, .8), (28, 170, 4, .7), (612, 190, 4, .7)): star(x, y, r, a)
for base, col, k in ((318, (.80, .62, .70), 0), (344, (.58, .42, .60), 2.1), (372, (.30, .20, .42), 4.0)): # hills, as on the title screen
    c.new_path(); c.move_to(0, H); [c.line_to(x, base - 13 * math.sin(x * .011 + k) - 6 * math.sin(x * .029 + k * 2)) for x in range(0, W + 4, 4)]; c.line_to(W, H); c.close_path(); c.set_source_rgb(*col); c.fill()
c.set_source_rgb(.93, .53, .16); c.set_line_width(7); c.set_line_cap(C.LINE_CAP_ROUND); c.move_to(262, 190); c.line_to(360, 190); c.stroke(); c.move_to(384, 190); c.line_to(358, 173); c.line_to(358, 207); c.close_path(); c.fill()
im = Image.frombuffer("RGBA", (W * S, H * S), bytes(surf.get_data()), "raw", "BGRA", 0, 1).convert("RGB"); d = ImageDraw.Draw(im)
def text(font, size, y, t, col):
    f = TTFont(font); f.flavor = None; b = io.BytesIO(); f.save(b); b.seek(0); q = ImageFont.truetype(b, size * S); d.text((W * S / 2, y * S), t, font=q, fill=col, anchor="mm")
text(sys.argv[1], 27, 54, "Drag Starkindler to Applications", (44, 26, 72)); text(sys.argv[2], 14, 381, "Then open it from there. It keeps itself up to date.", (255, 236, 214))
out = pathlib.Path(__file__).resolve().parent.parent / "mac/dmg"; out.mkdir(exist_ok=True)
for k, n in ((1, "background.png"), (2, "background@2x.png")): im.resize((W * k, H * k), Image.LANCZOS).save(out / n, dpi=(72 * k, 72 * k), optimize=True)
