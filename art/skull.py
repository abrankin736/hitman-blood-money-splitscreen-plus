# The skull on "Mission performance", drawn new after the small one of the game (17 dots high there). python art/skull.py [preview]
import os
import sys

from PIL import Image, ImageDraw, ImageFilter

N, UP = 128, 8
BONE = (232, 228, 214)


def main():
    m = Image.new("L", (N * UP, N * UP), 0)
    d = ImageDraw.Draw(m)

    def dot(x, y, rx, ry, c=255):
        d.ellipse([(x - rx) * UP, (y - ry) * UP, (x + rx) * UP, (y + ry) * UP], fill=c)

    def poly(p, c=255):
        d.polygon([(x * UP, y * UP) for x, y in p], fill=c)

    for x0, y0, x1, y1 in ((20, 34, 106, 112), (108, 34, 22, 112)):  # two crossed bones with double ends
        d.line([x0 * UP, y0 * UP, x1 * UP, y1 * UP], fill=255, width=9 * UP)
    for x, y, sx, sy in ((20, 34, -1, -1), (108, 34, 1, -1), (22, 112, -1, 1), (106, 112, 1, 1)):
        dot(x + 6 * sx, y - 3 * sy, 8, 7)
        dot(x - 3 * sx, y + 7 * sy, 8, 7)
    dot(64, 50, 38, 37, 0)  # dark all round the head, so that the bones lie behind it
    dot(64, 92, 31, 24, 0)
    dot(64, 46, 31, 31)
    poly([(33, 48), (95, 48), (99, 72), (92, 81), (80, 85), (80, 95), (48, 95), (48, 85), (36, 81), (29, 72)])
    poly([(40, 88), (45, 88), (48, 101), (80, 101), (83, 88), (88, 88), (85, 104), (76, 114), (52, 114), (43, 104)])
    dot(64, 107, 17, 10)
    for x in (56, 64, 72):  # teeth, above and below the line of the mouth
        d.line([x * UP, 87 * UP, x * UP, 103 * UP], fill=0, width=int(2.4 * UP))
    d.line([49 * UP, 95.5 * UP, 79 * UP, 95.5 * UP], fill=0, width=int(2.8 * UP))
    dot(48, 66, 10.5, 9, 0)
    dot(80, 66, 10.5, 9, 0)
    poly([(64, 74), (70, 85), (64, 82.5), (58, 85)], 0)
    m = m.filter(ImageFilter.GaussianBlur(0.8 * UP)).point(lambda v: max(0, min(255, int((v - 128) * 3 + 128))))
    m = m.resize((N, N), Image.LANCZOS)
    im = Image.new("RGBA", (N, N), BONE + (0,))
    im.putalpha(m)
    im.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "signs", "skull.png"), optimize=True)
    if len(sys.argv) > 1:
        o = Image.new("RGB", (560, 400), (8, 8, 10))
        for k, s in enumerate((380, 60, 26)):
            q = im.resize((s, s), Image.LANCZOS)
            o.paste(q, (10 + (0, 400, 480)[k], 10), q)
        o.save(sys.argv[1])


main()
