"""Which of our small pictures (art/signs.py) stands for which of the game's: writes src/signs.inc and the lines of src/pics.rc.

signtable.py <sums.txt> <folder of signs.py's result>
sums.txt: "number width height format sum name" of every small picture of a level "premission", the sum as the mod works it out
(brief.h, PictureSum). The game cuts a sign of 96x64 into 64 and 32, the name Kruger & Schmidt of 560 into 512, 32 and 16."""
import shutil, sys, os
SIGN = {  # name: pictures of the game with (number, from where, how wide)
    'arrow-right': 449, 'arrow-left': 458, 'more-down': 462, 'more-up': 463, 'arrow-down': 491, 'next': 573, 'before': 574,
    'equipment': 559, 'knob': 590, 'bar-grey': 587, 'bar-green': 588, 'eye': 557, 'eye-focus': 558,
    'careful-red': (600, 601), 'key-red': (604, 605), 'snake-red': (608,), 'phones-red': (620, 621), 'target-red': (624, 625),
    'blast-red': (628, 629), 'bullet-red': (632, 633), 'careful-yellow': (609, 610), 'snake-yellow': (617,), 'key-yellow': (618,),
    'blast-yellow': (641, 642), 'bullet-yellow': (645,), 'phones-yellow': (661, 662), 'target-yellow': (665, 666),
    'careful-grey': (613, 614), 'snake-grey': (615, 616), 'key-grey': (619,), 'blast-grey': (643, 644), 'bullet-grey': (646, 647),
    'phones-grey': (663, 664), 'target-grey': (667, 668), 'careful-small': 597, 'snake-small': 598, 'key-small': 599,
    'blast-small': 677, 'bullet-small': 678, 'target-small': 679, 'phones-small': 680,
    'stages-5': 656, 'stages-3': 657, 'stages-4': 658, 'stages-2': 659, 'stages-1': 660,
    'name-silver': (575, 576, 577), 'name-steel': (578, 579, 580), 'name-gold': (581, 582, 583), 'name-blue': (584, 585, 586),
    'gun-m4': [543, 561], 'gun-smg': [544, 562], 'gun-pistol': [545, 566], 'gun-sniper': [546, 560], 'gun-shotgun': [547, 563]}
rows = {int(l.split()[0]): (int(l.split()[1]), int(l.split()[2]), l.split()[4]) for l in open(sys.argv[1])}
os.makedirs('art/signs', exist_ok=True); table, rc, used = [], [], set()
for k, (name, to) in enumerate(SIGN.items()):
    shutil.copy(f'{sys.argv[2]}/{name}.png', f'art/signs/{name}.png'); rc.append(f'{301 + k} RCDATA "../art/signs/{name}.png"'); x = 0
    for n in to if isinstance(to, (tuple, list)) else (to,):
        w, h, s = rows[n]
        if s not in used: table.append(f'    {{ 0x{s}, {301 + k}, {0 if isinstance(to, list) else x}, {w}, {h} }},  // {n}'); used.add(s)
        x += w
open('src/signs.inc', 'w', newline='\n').write('// written by art/signtable.py\n' + '\n'.join(table) + '\n')
s = open('src/pics.rc', newline='').read(); a = '// the small pictures'; s = s[:s.index(a)] if a in s else s
open('src/pics.rc', 'w', newline='\n').write(s + a + ' of the pages for weapons (art/signs.py, art/signtable.py)\n' + '\n'.join(rc) + '\n')
print(len(table), 'pictures of the game,', len(rc), 'of ours')
