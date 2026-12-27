# The skull on "Mission performance", drawn new after the small one of the game (23 dots high there; places measured in it, on a
# square of 128). python art/skull.py [preview] [the original, cut out]
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

N, UP = 128, 8


def smooth(points, steps=14):  # a closed curve through all points
    p = np.array(points, float)
    out = []
    for i in range(len(p)):
        a, b, c, d = p[i - 1], p[i], p[(i + 1) % len(p)], p[(i + 2) % len(p)]
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t**2 + (3 * (b - c) + d - a) * t**3))
    return [tuple(q * UP) for q in out]


def mirror(points):  # the left half from the top to the bottom -> both
    return points + [(130 - x, y) for x, y in reversed(points) if x != 65]


def layer(draw):
    m = Image.new("L", (N * UP, N * UP), 0)
    draw(ImageDraw.Draw(m))
    return np.asarray(m.filter(ImageFilter.GaussianBlur(0.7 * UP)), float) / 255


def shape(points):
    return layer(lambda d: d.polygon(smooth(points), fill=255))


def main():
    head = shape(mirror([(65, 14), (53, 15.5), (43.5, 22), (39, 34), (37.5, 49), (33, 62), (29.5, 71), (32, 79), (40, 83.5), (47.5, 84), (49.5, 88), (52, 91), (65, 92.5)]))
    jaw = shape(mirror([(65, 103), (54, 101), (47.5, 95), (45, 86), (41, 86.5), (42.5, 98), (49.5, 109), (57.5, 115.3), (65, 116.5)]))
    mouth = shape(mirror([(65, 90), (52, 88), (46.5, 86), (46, 93), (53, 103), (65, 107)]))
    eyes = np.maximum(shape([(43, 66), (47, 60), (54, 59.5), (59.5, 64), (58, 70), (51, 72), (45, 71)]),
                      shape([(87, 66), (83, 60), (76, 59.5), (70.5, 64), (72, 70), (79, 72), (85, 71)]))
    nose = shape([(65, 70), (69.5, 77.5), (68, 81), (65, 79.3), (62, 81), (60.5, 77.5)])

    # single teeth, larger in the middle, in two rows that follow the curve of the jaw
    up = lambda x: ((x - 65) / 17) ** 2 * 5.5
    teeth = np.zeros_like(head)
    x = 65.0
    for k, (w, high) in enumerate(((5.7, 9.9), (4.8, 9.2), (4.4, 9.0), (3.3, 7.4))):
        for side in (-1, 1):
            c = 65 + side * (x - 65 + w / 2)
            top, r = 87.5 - up(c), w / 2 - 0.02
            lean = side * k * 0.35
            teeth = np.maximum(teeth, shape([(c - r * 0.8 + lean, top), (c - r, top + high * 0.55), (c - r * 0.82, top + high * 0.94),
                                             (c, top + high), (c + r * 0.82, top + high * 0.94), (c + r, top + high * 0.55),
                                             (c + r * 0.8 + lean, top)]))
        x += w
    x = 65.0
    for k, (w, high) in enumerate(((4.1, 7.8), (4.1, 7.6), (3.9, 7.2), (3.2, 6.4))):
        for side in (-1, 1):
            c = 65 + side * (x - 65 + w / 2)
            top, r = 97.6 - up(c) * 1.15, w / 2 - 0.05
            teeth = np.maximum(teeth, shape([(c - r * 0.85, top + 0.3), (c, top), (c + r * 0.85, top + 0.3), (c + r, top + high * 0.4),
                                             (c + r * 0.6, top + high), (c - r * 0.6, top + high), (c - r, top + high * 0.4)]))
        x += w

    bones = np.zeros_like(head)
    for end, a, b in (((37, 46), (11, 36), (25, 23)), ((37.5, 95), (15, 107), (29.5, 121)), ((93, 46), (119, 36), (105, 23)),
                      ((92.5, 95), (115, 107), (100.5, 121))):
        mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        neck = (mid[0] + (end[0] - mid[0]) * 0.3, mid[1] + (end[1] - mid[1]) * 0.3)

        def bone(d):
            d.line([v * UP for v in end + neck], fill=255, width=int(8.5 * UP))
            for x, y in (a, b):
                x, y = x + (neck[0] - x) * 0.18, y + (neck[1] - y) * 0.18
                d.line([x * UP, y * UP, neck[0] * UP, neck[1] * UP], fill=255, width=int(10 * UP))
                d.ellipse([(x - 6.2) * UP, (y - 6.2) * UP, (x + 6.2) * UP, (y + 6.2) * UP], fill=255)

        bones = np.maximum(bones, layer(bone))
    # dark all round the head and the jaw, so that the bones lie behind them
    solid = Image.fromarray((np.maximum(head, jaw) * 255).astype("uint8")).filter(ImageFilter.MaxFilter(5))
    solid = np.asarray(solid.filter(ImageFilter.GaussianBlur(2.2 * UP)), float) / 255
    hard = lambda v: np.clip((v - 0.5) * 5 + 0.5, 0, 1)
    bone_ = np.maximum(hard(head), hard(jaw))
    whole = np.maximum(bone_, hard(mouth))  # with the mouth, which is dark between the teeth
    t = hard(teeth)
    skull = np.maximum(np.where(hard(mouth) > 0.5, np.minimum(bone_, 1 - hard(mouth)), bone_), t)
    cover = np.maximum(skull * (1 - hard(eyes)) * (1 - hard(nose)), hard(bones) * (1 - np.clip(solid * 3.2, 0, 1)) * (1 - whole))
    # light: a paler edge as in the original, a little darker towards the cheeks and the chin
    y = np.linspace(0, 1, N * UP)[:, None]
    soft = lambda v, r: np.asarray(Image.fromarray((v * 255).astype("uint8")).filter(ImageFilter.GaussianBlur(r * UP)), float) / 255
    inner = np.clip(soft(np.maximum(skull * (1 - hard(eyes)), hard(bones)), 4) * 2 - 1, 0, 1)
    light = np.clip(1.06 - 0.10 * inner - 0.10 * y, 0, 1.0)
    near = np.clip(soft(hard(eyes), 3) * 1.2, 0, 1) * 0.22 + hard(jaw) * 0.04
    near += np.clip(soft(hard(mouth), 2.2), 0, 1) * (1 - t) * 0.25  # the bone round the teeth lies a little back
    shade = t * (1 - np.clip(soft(t, 1.1) * 1.5 - 0.35, 0, 1)) * 0.30  # each tooth is round
    light = light * (1 - near) * (1 - shade)
    rgb = np.stack([light * c for c in (246, 244, 230)] + [cover * 255], -1)
    big = Image.fromarray(np.clip(rgb, 0, 255).astype("uint8"), "RGBA")
    # premultiplied, so that no dark seam comes in
    im = big.convert("RGBa").resize((N, N), Image.LANCZOS).convert("RGBA")
    a = np.asarray(im).copy()
    a[a[..., 3] == 0, :3] = (232, 230, 214)
    im = Image.fromarray(a)
    im.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "signs", "skull.png"), optimize=True)
    if len(sys.argv) > 1:
        o = Image.new("RGB", (1240, 470), (10, 12, 14))
        if len(sys.argv) > 2:
            was = Image.open(sys.argv[2]).convert("RGB")
            o.paste(was.resize((440, 440), Image.LANCZOS), (10, 15))
            o.paste(was, (1000, 40))
        for s, x, y in ((440, 470, 15), (23, 1060, 43), (32, 1100, 38), (60, 1000, 120), (100, 1090, 120)):
            q = im.resize((s, s), Image.LANCZOS)
            o.paste(q, (x, y), q)
        o.save(sys.argv[1])


main()
