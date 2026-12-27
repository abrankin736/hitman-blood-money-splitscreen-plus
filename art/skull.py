# The skull on "Mission performance", drawn new after the small one of the game (23 dots high there): the same place and pose,
# plain white as there. A square of 128. python art/skull.py [preview] [the original, cut out]
import os
import sys

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt
from scipy.ndimage import gaussian_filter as blur

N, UP, C = 128, 8, 64
Y, X = np.mgrid[0 : N * UP, 0 : N * UP] / UP


def shape(points, both=False):  # a closed soft curve through all points; both: and its mirror picture
    p = np.array(points, float)
    out = []
    for i in range(len(p)):
        a, b, c, d = p[i - 1], p[i], p[(i + 1) % len(p)], p[(i + 2) % len(p)]
        for t in np.linspace(0, 1, 14, endpoint=False):
            out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t**2 + (3 * (b - c) + d - a) * t**3))
    m = Image.new("L", (N * UP, N * UP), 0)
    ImageDraw.Draw(m).polygon([tuple(q * UP) for q in out], fill=255)
    m = np.asarray(m) > 0
    return m | m[:, ::-1] if both else m


def half(points):  # the left half from the top to the bottom -> both
    return shape(points + [(2 * C - x, y) for x, y in reversed(points) if x != C])


def main():
    # places read off the original, one of its dots is 5.82 here: a flat top, sides that widen all the way down to low cheeks, a short
    # upper jaw, and below it a jaw of its own that does not reach the cheeks
    head = half([(C, 14), (54, 14.8), (46, 17.2), (41, 22), (38.2, 29), (36.6, 38), (35.6, 47), (33.8, 56), (31, 63.5), (29.2, 70), (30.4, 76.2),
                 (36, 80), (43.5, 80.2), (48, 82.5), (49.6, 87), (C, 88)])
    jaw = half([(C, 101), (54, 99), (49, 94.5), (47.3, 89), (44.8, 87.2), (42.6, 89.5), (43, 97), (46.5, 104.5), (53, 111), (C, 114)])
    eyes = shape([(40.2, 64), (43, 58.6), (49.5, 56.2), (56, 57.6), (58.6, 62.6), (56.6, 68), (50, 70.8), (43, 69.4)], True)
    nose = shape([(63.2, 68), (61, 72), (59.4, 76.2), (60.4, 78.8), (62.6, 78.2), (63.4, 76)], True)

    up, low = [], []
    for row, widths, high, top, bend in ((up, (4.6, 3.9, 3.5, 2.9), (8.6, 8.0, 7.8, 6.6), 84.2, 2.6),
                                         (low, (3.5, 3.6, 3.6, 2.9), (7.2, 7.0, 6.6, 5.6), 93.4, 3.4)):
        x = 0.0
        for k, (w, h) in enumerate(zip(widths, high)):
            c, r = C - x - w / 2, w / 2 - 0.42
            t = top - ((x + w / 2) / 14.5) ** 2 * bend
            edge, neck = (t + h, t) if row is up else (t, t + h)
            s = 1 if row is up else -1
            row.append(shape([(c - r * 0.72, neck), (c + r * 0.72, neck), (c + r, edge - s * h * 0.45), (c + r * 0.9, edge - s * 0.7),
                              (c, edge), (c - r * 0.9, edge - s * 0.7), (c - r, edge - s * h * 0.45)], True))
            x += w
    teeth = np.any(up + low, axis=0)
    # the dark of the mouth: between the rows and towards the cheeks
    mouth = half([(C, 88), (54, 87), (49.2, 82.5), (46.8, 82), (46.8, 88), (49.5, 95), (55, 99), (C, 100.5)])

    bones = np.zeros_like(X)
    ends = np.zeros_like(head)
    for end, a, b in (((43, 50), (10.8, 34.5), (22.5, 22.5)), ((36.5, 95.5), (13, 106.5), (27.5, 119.8))):
        end, a, b = np.array(end), np.array(a), np.array(b)
        mid = (a + b) / 2
        way = (end - mid) / np.hypot(*(end - mid))
        side = np.array((-way[1], way[0]))
        far = np.hypot(*(end - mid))
        out = []
        for along, wide in ((-3.6, 3.2), (-5.6, 9.0), (0.5, 13.2), (6.2, 9.8), (9.5, 5.4), (far * 0.62, 4.0), (far + 1.5, 4.8)):
            out.append(mid + way * along + side * wide)
        for along, wide in ((far + 1.5, 4.8), (far * 0.62, 4.0), (9.5, 5.4), (6.2, 9.8), (0.5, 13.2), (-5.6, 9.0), (-3.6, 3.2)):
            out.append(mid + way * along - side * wide)
        ends |= shape(out, True)
    solid = head | jaw | mouth
    ends &= edt(~solid) / UP > 2.3  # dark all round the head: the bones lie behind it

    # plain; a thin dark line where the head lies over the jaw, and between the teeth
    line = edt(~head) / UP < 1.3
    cover = (head | jaw & ~line) & ~mouth & ~eyes & ~nose | ends
    roots = edt(~teeth) / UP < 0.85  # and round each tooth, where it stands in the bone
    cover = cover & ~(roots & ~teeth) | teeth
    alpha = np.clip((blur(cover.astype(float), 0.32 * UP) - 0.5) * 2.2 + 0.5, 0, 1) * 255
    rgb = np.zeros(cover.shape + (3,)) + (250, 249, 242)
    big = Image.fromarray(np.dstack([rgb, alpha]).clip(0, 255).astype("uint8"), "RGBA")
    im = big.convert("RGBa").resize((N, N), Image.LANCZOS).convert("RGBA")
    a = np.asarray(im).copy()
    a[..., :3] = (250, 249, 242)  # also where nothing is, so that no dark seam comes in
    im = Image.fromarray(a)
    im.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "signs", "skull.png"), optimize=True)

    if len(sys.argv) > 1:  # beside the original, and in its box at the sizes it has on the screen
        o = Image.new("RGB", (1300, 560), (14, 16, 18))
        if len(sys.argv) > 2:
            o.paste(Image.open(sys.argv[2]).convert("RGB").crop((0, 0, 22, 22)).resize((520, 520), Image.LANCZOS), (20, 20))
        q = im.resize((520, 520), Image.LANCZOS)
        o.paste(q, (560, 20), q)
        d = ImageDraw.Draw(o)
        for x, y, s in ((1120, 30, 28), (1120, 90, 56), (1120, 190, 110)):
            e = max(1, s // 13)
            d.rectangle([x, y, x + s, y + s], fill=(220, 220, 220))
            d.rectangle([x + e, y + e, x + s - e, y + s - e], fill=(10, 12, 14))
            q = im.resize((s - 2 * e, s - 2 * e), Image.LANCZOS)
            o.paste(q, (x + e, y + e), q)
        # and both with as few dots as the original has
        small = Image.new("RGBA", (N, N), (0, 0, 0, 255))
        small.alpha_composite(im)
        small = small.convert("RGB").transform((N, N), Image.AFFINE, (1, 0, 2, 0, 1, 0), Image.BICUBIC).resize((22, 22), Image.BOX)
        o.paste(small.resize((160, 160), Image.LANCZOS), (1110, 340))
        if len(sys.argv) > 2:
            was = np.asarray(Image.open(sys.argv[2]).convert("L").crop((0, 0, 22, 22)), float)
            print("mean difference of a dot:", round(np.abs(was - np.asarray(small.convert("L"), float)).mean(), 1))
        o.save(sys.argv[1])


main()
