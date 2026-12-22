"""usage: sheet.py <run dir> : brightness of every screenshot, and a contact sheet of them"""
import sys, glob, os; from PIL import Image, ImageStat, ImageDraw
fs = sorted(glob.glob(os.path.join(sys.argv[1], 'shot_*.png'))); T = []
for p in fs:
    try: i = Image.open(p).convert('RGB')
    except OSError: print(os.path.basename(p), 'unreadable (cut off when the game closed)'); continue
    m = sum(ImageStat.Stat(i).mean)/3; print(os.path.basename(p), i.size, 'mean %.1f' % m)
    if m > 1: t = i.resize((512, 512*i.height//i.width)); ImageDraw.Draw(t).text((5, 5), os.path.basename(p), fill=(255, 255, 0)); T.append(t)
T = T[-9:]
if T:
    h = max(t.height for t in T); S = Image.new('RGB', (512*min(3, len(T)), h*((len(T)+2)//3)))
    for k, t in enumerate(T): S.paste(t, (512*(k % 3), h*(k//3)))
    S.save(os.path.join(sys.argv[1], 'sheet.jpg'), quality=88)
