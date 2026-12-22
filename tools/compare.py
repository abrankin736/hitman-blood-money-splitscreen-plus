"""usage: compare.py <run> : view 1 of the split picture against the same moment drawn the ordinary way (run with compare=1). Prints the difference, makes a sheet of the worst."""
import sys, os, glob
from PIL import Image, ImageChops, ImageStat, ImageFilter
D = os.path.expanduser('~') + r'\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\runs\\' + sys.argv[1]; T = []
for f in sorted(glob.glob(D + r'\shot_*_plain.png')):
    g = f.replace('plain', 'view1')
    if not os.path.exists(g): continue
    a, b = (Image.open(x).convert('RGB').resize((480, 270)).filter(ImageFilter.GaussianBlur(4)) for x in (g, f)); d = ImageChops.difference(a, b).convert('L')
    big = sum(d.point(lambda v: 255 if v > 45 else 0).histogram()[255:]) / (480 * 270); sky = lambda im: im.convert('L').point(lambda v: 255 if v > 235 else 0)
    hole = ImageChops.subtract(sky(a), sky(b).filter(ImageFilter.MaxFilter(31))).histogram()[255] / (480 * 270); T.append((hole, os.path.basename(f)[:7], g, f)); print('%s different area %.1f%%, sky only in the split picture %.1f%%' % (T[-1][1], big * 100, hole * 100))
T.sort(reverse=True); S = Image.new('RGB', (1280, 360 * min(3, len(T))))
for i, t in enumerate(T[:3]):
    for k in (0, 1): S.paste(Image.open(t[2 + k]).convert('RGB').resize((640, 360)), (k * 640, i * 360))
S.save(D + r'\compare.png'); print('worst:', [t[1] for t in T[:3]], '(left: split, right: ordinary)')
