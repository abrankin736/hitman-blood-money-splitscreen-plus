# The skull on "Mission performance", drawn new after the small one of the game (23 dots high there): the same place and pose,
# with the bone modelled as a relief and lit from above. A square of 128. python art/skull.py [preview] [the original, cut out]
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


def round_(mask, r, high=1.0):  # a mask as a body with a round edge, r wide
    d = np.minimum(edt(mask) / UP / r, 1)
    return np.sqrt(1 - (1 - d) ** 2) * r * high


def bump(x, y, sx, sy, h):  # a soft rise on both sides
    return h * (np.exp(-(((X - x) / sx) ** 2) - ((Y - y) / sy) ** 2) + np.exp(-(((X - 2 * C + x) / sx) ** 2) - ((Y - y) / sy) ** 2))


def lit(h, soft, depth):  # light from above, a little from the left
    gy, gx = np.gradient(blur(h, soft * UP), 1 / UP)
    gx, gy = gx * depth, gy * depth
    n = np.sqrt(gx**2 + gy**2 + 1)
    return np.clip((0.22 * gx + 0.60 * gy + 0.77) / n, 0, 1)


def main():
    head = half([(C, 11.5), (51, 13), (41, 18.5), (35, 28), (33.2, 39), (34.8, 49), (35.8, 55), (33.6, 59.5), (31.5, 66), (32, 72.5),
                 (36, 78), (42, 80.5), (46, 83), (47.3, 88), (49, 93), (C, 95)])
    jaw = half([(C, 98), (52, 97), (47.5, 94), (44, 88), (41.8, 81), (38, 77), (35.4, 79), (36.2, 90), (39.5, 101), (46, 109.5),
                (52, 115), (58, 117), (C, 116.4)])
    eyes = shape([(39.6, 62), (43, 58.2), (50, 57.4), (56.5, 60.2), (58.6, 65), (56.5, 70.8), (50.5, 73.6), (43.6, 72), (40, 67.5)], True)
    nose = shape([(63.2, 69.5), (60.6, 74), (58.8, 79.2), (60, 82), (62.4, 81.6), (63.4, 79)], True)

    up, low = [], []
    for row, widths, high, top, bend in ((up, (5.3, 4.5, 4.3, 3.6), (9.4, 8.8, 8.8, 7.6), 87.6, 3.2), (low, (3.9, 4.1, 4.2, 3.6), (8.2, 8.0, 7.6, 6.6), 97.6, 3.6)):
        x = 0.0
        for k, (w, h) in enumerate(zip(widths, high)):
            c, r = C - x - w / 2, w / 2 - 0.12
            t = top - ((x + w / 2) / 17) ** 2 * bend
            edge, neck = (t + h, t) if row is up else (t, t + h)
            s = 1 if row is up else -1
            row.append(shape([(c - r * 0.72, neck), (c + r * 0.72, neck), (c + r, edge - s * h * 0.45), (c + r * 0.9, edge - s * 0.7),
                              (c, edge), (c - r * 0.9, edge - s * 0.7), (c - r, edge - s * h * 0.45)], True))
            x += w
    teeth = np.any(up + low, axis=0)
    # the dark of the mouth: between the rows and towards the cheeks
    mouth = half([(C, 92), (54, 91), (47.5, 86), (43.8, 83.5), (44.2, 90), (47.5, 97.5), (54, 101.5), (C, 103)])

    bones = np.zeros_like(X)
    ends = np.zeros_like(head)
    for end, a, b in (((38, 45), (11.5, 35.5), (24.5, 22.5)), ((40, 93), (13.5, 106.5), (27.5, 120.5))):
        end, a, b = np.array(end), np.array(a), np.array(b)
        mid = (a + b) / 2
        way = (end - mid) / np.hypot(*(end - mid))
        side = np.array((-way[1], way[0]))
        far = np.hypot(*(end - mid))
        out = []
        for along, wide in ((-3.6, 3.2), (-5.6, 9.0), (0.5, 13.2), (6.2, 9.8), (9.5, 5.4), (far * 0.62, 4.0), (far + 6, 4.6)):
            out.append(mid + way * along + side * wide)
        for along, wide in ((far + 6, 4.6), (far * 0.62, 4.0), (9.5, 5.4), (6.2, 9.8), (0.5, 13.2), (-5.6, 9.0), (-3.6, 3.2)):
            out.append(mid + way * along - side * wide)
        ends |= shape(out, True)
    solid = head | jaw | mouth
    ends &= edt(~solid) / UP > 2.3  # dark all round the head: the bones lie behind it

    # the relief
    h = round_(head, 13, 1.0)
    h += bump(47, 55.5, 9, 3.0, 1.7) + bump(37, 73.5, 5.5, 4.5, 1.6) + bump(C, 62, 3.5, 7, 0.9)  # brow, cheekbones, bridge of the nose
    h -= bump(34.5, 48, 4.5, 8, 2.0) + bump(44, 83, 5, 4, 1.6)  # temples, below the cheekbones
    hj = round_(jaw, 7, 0.9) + bump(57, 112.5, 5, 3.5, 0.8)
    ht = np.max([round_(t, 1.9, 0.85) for t in up + low], axis=0)
    light = np.where(jaw & ~head, lit(hj, 0.8, 0.75), lit(h, 1.1, 0.62))
    light = np.where(teeth, 0.10 + 0.93 * lit(ht, 0.35, 0.55), light)
    light = np.where(ends & ~solid, lit(round_(ends, 5.5), 0.8, 0.8), light)
    light = np.clip((light - 0.30) / 0.52, 0, 1)
    # shadow: round the sockets and below the head, on the jaw and at the roots of the teeth
    for hole, r, much in ((eyes, 2.0, 0.55), (nose, 1.3, 0.5), (mouth & ~teeth, 1.2, 0.45)):
        light = light * (1 - much * np.clip(blur(hole.astype(float), r * UP) * 1.6, 0, 1))
    under = np.clip(blur((head & ~teeth).astype(float), 3 * UP) * 1.4, 0, 1)
    light = np.where(jaw & ~head & ~teeth, light * (1 - 0.45 * under), light)

    cover = ((head | jaw) & ~mouth | teeth) & ~eyes & ~nose | ends
    dark, pale = np.array((104, 95, 78.0)), np.array((250, 247, 233.0))
    tone = (light**0.8)[..., None]
    rgb = dark + (pale - dark) * tone
    alpha = np.clip((blur(cover.astype(float), 0.32 * UP) - 0.5) * 2.2 + 0.5, 0, 1) * 255
    # colour also outside the edge, so that no dark seam comes in
    near = edt(~cover, return_distances=False, return_indices=True)
    rgb = rgb[near[0], near[1]]
    big = Image.fromarray(np.dstack([rgb, alpha]).clip(0, 255).astype("uint8"), "RGBA")
    im = big.convert("RGBa").resize((N, N), Image.LANCZOS).convert("RGBA")
    a = np.asarray(im).copy()
    a[a[..., 3] == 0, :3] = (232, 228, 214)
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
        o.save(sys.argv[1])


main()
