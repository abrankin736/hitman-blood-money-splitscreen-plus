"""The backgrounds of the pages for weapons, for any width, laid out like the original's 640x480 pages (all places are its units)
and drawn new from exact shapes: python load.py <select|frame|upgrade> <width> <height> <picture>
The name Kruger & Schmidt, icons and words are not in them, the game draws those itself."""
import sys
import numpy as np
import cv2

KIND, PW, PH, OUT = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
S = PH / 480
O = (PW / S - 640) / 2  # so much is new on each side
T = min(O, 170)  # the weapon page itself does not get wider than this
X, Y = np.meshgrid(((np.arange(PW) + .5) / S - O).astype(np.float32), ((np.arange(PH) + .5) / S).astype(np.float32))
img = np.zeros((PH, PW, 3), np.float32)
hole = np.zeros((PH, PW), np.float32)
rng = np.random.default_rng(47)


def box(x0, y0, x1, y1, r=0):  # distance to the edge of a box with round corners, negative inside
    dx, dy = np.abs(X - (x0 + x1) / 2) - (x1 - x0) / 2 + r, np.abs(Y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
    return np.minimum(np.maximum(dx, dy), 0) + np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) - r


def cover(d):
    return np.clip(.5 - d * S, 0, 1)


def put(d, colour, a=1.0):
    k = (cover(d) * a)[..., None]
    img[:] = img * (1 - k) + (colour if isinstance(colour, np.ndarray) and colour.ndim == 3 else np.array(colour, np.float32)) * k


def grey(v):
    return np.repeat(np.asarray(v, np.float32)[..., None], 3, 2)


def shade(d, wide, a):  # a soft shadow outside of a shape
    k = (np.clip(1 - d / wide, 0, 1) ** 2 * a)[..., None]
    img[:] = img * (1 - k)


def noise(sx, sy):
    n = rng.standard_normal((PH // 2, PW // 2)).astype(np.float32)
    n = cv2.GaussianBlur(n, (0, 0), sigmaX=max(.3, sx * S / 2), sigmaY=max(.3, sy * S / 2))
    return cv2.resize(n / n.std(), (PW, PH), interpolation=cv2.INTER_LINEAR)


def brushed():
    return noise(.22, 16) * 1.5 + noise(10, 12) * 2.0


# How light the metal is, measured on the original: down the sides every 6 units, along the bars every 16
LEFT = [124, 111, 100, 97, 98, 99, 98, 92, 82, 74, 70, 67, 65, 63, 62, 61, 60, 62, 62, 58, 55, 55, 54, 53, 51, 50, 49, 49, 48, 47, 47, 47, 47, 47, 47, 47, 46, 46, 45, 45, 46, 46, 45, 46, 47, 48, 49, 50, 53, 56, 63, 82, 103, 105, 90, 71, 65, 69, 76, 81, 89, 115, 150, 167, 153, 121, 106, 100, 100, 101, 99, 99, 103, 106, 107, 110, 108, 101, 90, 81]
RIGHT = [99, 94, 98, 103, 97, 87, 83, 86, 90, 94, 111, 140, 135, 105, 83, 70, 65, 59, 54, 50, 47, 45, 43, 42, 41, 40, 39, 39, 40, 39, 38, 39, 39, 38, 39, 40, 39, 39, 38, 40, 40, 41, 40, 40, 40, 40, 42, 45, 45, 44, 43, 42, 42, 43, 45, 49, 52, 59, 80, 102, 102, 81, 70, 65, 64, 64, 65, 65, 67, 70, 72, 74, 79, 86, 95, 104, 116, 133, 150, 166]
TOP = [118, 108, 102, 104, 103, 106, 107, 110, 114, 122, 128, 134, 140, 148, 156, 161, 168, 175, 178, 182, 185, 188, 190, 194, 194, 194, 192, 190, 185, 181, 175, 170, 161, 155, 148, 139, 130, 119, 109, 99]
FOOT = [94, 77, 65, 60, 61, 61, 60, 61, 61, 61, 63, 61, 61, 61, 60, 59, 60, 61, 61, 65, 68, 70, 74, 76, 80, 81, 84, 88, 92, 96, 100, 106, 113, 123, 130, 140, 147, 154, 157, 157]
RAIL = [65, 52, 60, 60, 59, 60, 61, 61, 63, 61, 61, 61, 60, 59, 61, 60, 61, 64, 68, 70, 73, 76, 80, 80, 83, 88, 92, 97, 102, 107, 110, 112, 112, 112, 112, 111, 108, 100, 86]
ALONG = (X + O) / (640 + 2 * O)  # 0 at the left edge of the screen, 1 at the right one


def across(v, first=8):  # values measured from left to right, spread over the whole width
    x = (first + 16 * np.arange(len(v))) / 640
    return np.interp(ALONG, x, v)


def rim_light():
    a = np.where(X < 320, np.interp(Y, 6 * np.arange(80), LEFT), np.interp(Y, 6 * np.arange(80), RIGHT))
    u = np.where(Y < 240, across(TOP, 0), across(FOOT, 0))
    side, up = np.minimum(X + O, 640 + O - X), np.minimum(Y, 480 - Y)
    k = np.clip((side - up) / 14 + .5, 0, 1)  # they run into each other at the corners
    return a * (1 - k) + u * k


def studs(light):  # small pyramids; the four sides' shares of the light are the original's
    px, py = 9.38, 9.39
    u, v = ((X - 7.45) / px) % 1 - .5, ((Y - 8.75) / py) % 1 - .5
    e = (np.abs(v) - np.abs(u)) * 9.4 * S
    k = np.clip(e + .5, 0, 1)
    t = np.where(v < 0, 1.68, .36) * k + np.where(u < 0, 1.22, .74) * (1 - k)
    gap = np.clip((np.maximum(np.abs(u), np.abs(v)) - .47) / .03, 0, 1)
    v = t * (1 - .5 * gap) * light
    return np.stack([v * .94, v, v * 1.05], 2)


def stud_light(rows, values):
    x = np.array([24, 35, 69, 129, 209, 289, 369, 449, 529, 574, 607, 616]) / 640
    return np.interp(ALONG, x, [.13, .16, .27, .45, .73, .92, 1, .98, .86, .75, .74, .74]) * np.interp(Y, rows, values)


def rail(y0, y1, light, line=170):  # a bar of metal across, with a light upper edge
    x0, x1 = 22 - O, 617 + O
    side = np.minimum(X - x0, x1 - X)
    light = light * np.where(X < 320, np.interp(side, [0, 4, 9, 16], [.45, .62, .88, 1]), 1)  # the frame's shadow
    put(box(x0, y0, x1, y1), grey(light + METAL * .5))
    put(box(x0, y0, x1, y0 + 1), grey(np.full_like(X, line)))
    put(box(x0, y0 + 1, x1, y0 + 2), grey(light + 6))


BEVEL = [1.28, 1.17, 1.0, .77]  # a light rim is lit from above and from the left


def bevel(v):  # v: units from its upper or left side, 0 to 4
    return np.interp(v, [.5, 1.5, 2.5, 3.5], BEVEL)


def tube(x0, y0, x1, y1, light, corner=32, w=4, r=5):  # the light rim round a panel, thicker at its corners
    def ring(g, inside, radius):  # above it is one unit thinner
        return np.maximum(box(x0 - g, y0 - g, x1 + g, y1 + g, radius), -box(x0 - g + inside, y0 - g + inside - 1, x1 + g - inside, y1 + g - inside, 2))
    side, up = np.minimum(X - x0, x1 - X), np.minimum(Y - y0, y1 - Y)
    v = np.where(side < up, np.where(X < 320, X - x0, X - x1 + w), np.where(Y < (y0 + y1) / 2, Y - y0, Y - y1 + w))
    c = grey(light * bevel(np.clip(v, 0, 4)))
    put(ring(0, w, r), c)
    ends = np.maximum(np.maximum(-(corner - side), side - corner), up - corner)  # only near the corners
    put(np.maximum(ring(1, w + 2, r + 1), ends), grey(light * np.interp(v, [-.8, .3, 1.2, 3.8, 4.8], [1.3, 1.2, 1.0, .99, .75])))


def outline(x0, y0, x1, y1):  # the four steps of the thin rims on the weapon page
    d = box(x0, y0, x1, y1)
    v = np.where(np.minimum(X - x0, x1 - X) < np.minimum(Y - y0, y1 - Y), np.where(X < (x0 + x1) / 2, X - x0, X - x1 + 4), np.where(Y < (y0 + y1) / 2, Y - y0, Y - y1 + 4))
    steps(np.maximum(d, -(d + 4)), v)


def steps(d, v):
    k = lambda c: np.interp(v, [.5, 1.5, 2.5, 3.5], c)
    put(d, np.stack([k([64, 160, 97, 58]), k([72, 164, 104, 66]), k([74, 165, 106, 68])], 2))


def tick(x, y, w, c):
    put(box(x, y, x + w, y + w), c)


if KIND == 'select':
    base, bar = (32, 36, 36), (63, 71, 74)
    l, r, cut = 42 - T, 598 + T, 401 + T * .25
    p0, p1 = cut + 5, 582 + T
    put(box(l, 57, r, 450.6), base)
    put(box(l, 57, r, 74), bar)
    put(box(l, 74, r, 78), (31, 35, 35))
    tick(220 - T * .6, 62, 8, (255, 255, 255))
    # the list: a light edge above and at its right side
    steps(box(l, 78, cut, 81), Y - 77)
    steps(box(cut - 4, 79, cut, 450.6), X - cut + 4)
    # what is chosen, with a hard shadow to the lower right
    gone = np.maximum(X - p1, Y - 304)
    put(np.maximum(box(p0 + 6, 84, p1 + 9, 313), -box(p0, 78, p1, 304)), grey(np.interp(gone, [0, 8.5], [11, 35])))
    put(box(p0, 77, p1, 304), (29, 33, 33))
    outline(p0, 77, p1, 304)
    put(box(p0 + 5, 84, p1 - 6, 101), (61, 69, 72))
    tick(p0 + 10, 89, 8, (196, 206, 206))
    x0, x1 = p0 + 5, p1 - 6
    q = box(x0, 104, x1, 298)
    put(q, (36, 45, 46))
    u, v = np.abs(((X - 3.46 - (x0 - 411)) / 4.17) % 1 - 0), np.abs(((Y - .48) / 4.22) % 1 - 0)
    u, v = np.minimum(u, 1 - u), np.minimum(v, 1 - v)
    dot = np.clip((.375 - np.maximum(u, v)) / .12, 0, 1)
    k = (cover(q + 1) * dot)[..., None]
    img[:] = img * (1 - k) + np.array((82, 94, 95), np.float32) * k
    put(np.maximum(q, -(q + 1)), (143, 167, 167))
    for i in range(9):
        y = 123.5 + 19.05 * i
        put(np.maximum(np.abs(Y - y) - (1.6 - (X - x0) * .24), np.maximum(x0 - X, X - x0 - 6.5)), (143, 167, 167))
    # the four corners round everything
    a, b = l - 9, r + 9
    for y, light, body in ((28, (193, 196, 196), (138, 143, 143)), (455, (212, 214, 214), (171, 176, 176))):
        put(box(a + 9, y, b - 9, y + 3), body)
        put(box(a + 9, y, b - 9, y + 1), light)
    d = box(a, 27, b, 459, 5)
    side, up = np.minimum(X - a, b - X), np.minimum(Y - 27, 459 - Y)
    near = np.maximum(np.maximum(side - 21, up - 19), -(d + 5))  # 21 along, 19 down, 5 thick
    v = np.where(side < up, np.where(X < 320, X - a, X - b + 5), np.where(Y < 240, Y - 27, Y - 459 + 5))
    top = Y < 240
    c = np.interp(v, [0, 1.5, 2.3, 5], [205, 199, 145, 143]) * top + np.interp(v, [0, 1.5, 2.3, 5], [214, 209, 176, 173]) * ~top
    put(np.maximum(d, near), np.stack([c - 5, c, c], 2))
else:
    METAL = brushed()
    light = rim_light()
    img[:] = grey(light + METAL)
    # the opening of the frame, with its small steps
    inner = np.minimum(box(25 - O, 16, 615 + O, 457, 9), np.minimum(box(82 - O, 13, 557 + O, 460), box(22 - O, 65, 617 + O, 409)))
    glint = np.clip((X - 320) / 100, 0, 1) * (np.abs(X - 616 - O) < 3)  # the right side of the frame has a lit edge
    put(np.maximum(inner - 1, -inner), grey(light + 22 * glint - 10 * (1 - glint)), .8)
    put(inner, studs(stud_light([13, 19, 30, 43, 70, 98, 120, 160, 200, 260, 330, 400, 409, 450, 460], [8, 15, 21, 25, 27, 27, 33, 40, 53, 49, 48, 47, 51, 40, 25])))
    k = np.clip(1 + inner / 4, 0, 1) * (inner < 0) * .55  # shadow of the frame
    img *= (1 - k)[..., None]
    if KIND == 'frame':
        put(box(22 - O, 95, 617 + O, 417), (0, 0, 0))
    bar = across(RAIL, 24)
    rail(72, 96, bar)
    rail(417, 444, bar)
    put(box(81, 76, 560, 92, 4), (0, 0, 0))
    tick(93, 80, 8, (255, 255, 255))
    if KIND == 'upgrade':
        tick(326, 80, 8, (255, 255, 255))
        l = np.where(X < 320, np.interp(X, [22 - O, 28 - O, 36 - O, 46, 83], [40, 66, 80, 82, 60]), np.interp(X, [558, 566, 585, 600 + O, 610 + O, 617 + O], [88, 100, 94, 128, 127, 118]))
        rail(163, 184, l, 95 + 45 * (ALONG > .5))
        for x, c, e in ((51, 78, 135), (567, 119, 169)):  # the two buttons beside the row
            b = box(x, 163, x + 23, 183, 4)
            shade(box(x + 2, 164, x + 26, 185, 4), 3.5, .55)
            put(b, (c, c, c))
            put(np.maximum(b, np.minimum(X - x - 1, Y - 164)), (e, e, e), np.where(X - x < 1, 1, .55))
        for x0, y0, x1, y1 in ((83, 106, 558, 240), (45, 253, 596, 398)):
            shade(box(x0, y0 + 1, x1 + 2, y1 + 2, 6), 8, .72)
            put(box(x0, y0, x1, y1, 5), (0, 0, 0))
        tube(83, 106, 558, 240, 103)
        tube(45, 253, 596, 398, 166)
        put(box(60, 281, 581, 282), (129, 129, 129))
        # the icons lie behind this page: it is open where they, their numbers and their stages are
        hole = np.maximum(hole, cover(box(88, 135, 554, 200)))
        for i in range(5):
            hole = np.maximum(hole, cover(box(122 + 92 * i, 116.5, 148 + 92 * i, 131, 1)))
            hole = np.maximum(hole, cover(box(110 + 92 * i, 204, 160 + 92 * i, 214, 1)))

img += rng.uniform(-.5, .5, img.shape[:2])[..., None]  # against steps in soft shades
out = np.clip(img + .5, 0, 255).astype(np.uint8)[..., ::-1]
if KIND == 'upgrade':
    out = np.dstack([out, np.clip((1 - hole) * 255 + .5, 0, 255).astype(np.uint8)])
cv2.imwrite(OUT, out)
print(KIND, PW, PH)
