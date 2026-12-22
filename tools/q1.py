import sys, os, re; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import *
I = Img(sys.argv[1])
inv = {}
for a, n in I.names.items(): inv.setdefault(n, []).append(a)
for n in ('ZRenderEntryCamera', 'ZRenderEntryCameraD3D', 'ZRenderWintelD3D', 'ZCAMERA'):
    for a in inv.get(n, []): v = I.vt(a, 160); print(n, hex(a), len(v), ' '.join('%d:%x' % (i, f) for i, f in enumerate(v)))
# device vtable calls: SetViewport +0xBC, Present +0x44, BeginScene +0xA4, EndScene +0xA8, SetRenderTarget +0x94, Clear +0xAC
for nm, off in (('Present', 0x44), ('SetViewport', 0xBC), ('BeginScene', 0xA4), ('EndScene', 0xA8), ('SetRenderTarget', 0x94), ('Clear', 0xAC), ('StretchRect', 0x88)):
    hits = []
    pats = [rb'\xff[\x90-\x97]' + struct.pack('<I', off)] + ([rb'\xff[\x50-\x57]' + bytes([off])] if off < 0x80 else [])
    pats += [rb'\x8b[\x80-\xbf]' + struct.pack('<I', off)] if off >= 0x80 else []
    for p in pats: hits += [m.start()+B for m in re.finditer(p, I.d[0x80000:0xC0000])]
    print(nm, [hex(h+0x80000) for h in sorted(hits)][:40])
