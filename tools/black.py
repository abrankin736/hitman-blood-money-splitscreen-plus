"""black.py <run> ... : how much of each view is pure black, per picture (black walls in the last mission)."""
import sys,glob
from PIL import Image
D=r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\runs'
for r in sys.argv[1:]:
    rows=[]; hit=0
    for f in sorted(glob.glob(D+'\\'+r+r'\shot_*_target.png')):
        im=Image.open(f).convert('RGB').resize((320,180),Image.NEAREST); v=[]
        for q in range(4):
            c=im.crop((q%2*160,q//2*90,q%2*160+160,q//2*90+90)); p=list(c.get_flattened_data()); v.append(100*sum(1 for x in p if max(x)<4)//len(p))
        rows.append('/'.join(map(str,v))); hit+=sum(x>=6 for x in v)
    print(r,'views with black:',hit,'of',4*len(rows),' '.join(rows))
