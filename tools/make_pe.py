"""Turn the memory dump into a PE whose file layout equals its memory layout, for static analysis only.
usage: python -I make_pe.py <image_running.bin> <out.exe>"""
import sys, struct
d = bytearray(open(sys.argv[1], 'rb').read()); e = struct.unpack_from('<I', d, 60)[0]
n = struct.unpack_from('<H', d, e+6)[0]; so = struct.unpack_from('<H', d, e+20)[0]; o = e+24+so
struct.pack_into('<I', d, e+24+36, 0x1000)                       # file alignment = page
for i in range(n):
    s = o+40*i; vs, va, rs, rp = struct.unpack_from('<4I', d, s+8); vs = (vs+0xfff) & ~0xfff
    struct.pack_into('<4I', d, s+8, vs, va, min(vs, len(d)-va), va); print(d[s:s+8], hex(va), hex(vs))
struct.pack_into('<I', d, s+36, 0x40000040); struct.pack_into('<I', d, o+36, 0xE0000060)
struct.pack_into('<II', d, e+24+104, 0, 0)                       # packed import table is not valid any more
open(sys.argv[2], 'wb').write(d)
