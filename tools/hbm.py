"""Small static-analysis helpers over the unpacked image (offset + 0x400000 = address)."""
import re, struct, bisect, os, json
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
B = 0x400000; CODE_END = 0x750000
class Img:
    def __init__(s, path):
        s.d = open(path, 'rb').read(); s.md = Cs(CS_ARCH_X86, CS_MODE_32); s.names = {}; c = path + '.index.json'
        if os.path.exists(c) and os.path.getmtime(c) > os.path.getmtime(path):
            j = json.load(open(c)); s.names = {int(k): v for k, v in j['names'].items()}; s.starts = j['starts']; s.calls = set(s.starts); return
        for m in re.finditer(rb'\.\?AV([\w@?$]+?)@@\0', s.d):
            for r in s.refs(m.start()+B-8):
                if s.u(r-12) == 0 and s.u(r-8) < 0x10000:
                    for x in s.refs(r-12): s.names[x+4] = m.group(1).decode() + ('+%d' % s.u(r-8) if s.u(r-8) else '')
        t = set()
        for m in re.finditer(rb'\xe8', s.d[:CODE_END-B]):
            a = m.start()+B; v = (a+5+struct.unpack_from('<i', s.d, a+1-B)[0]) & 0xffffffff
            if 0x401000 <= v < CODE_END: t.add(v)
        s.calls = t; s.starts = sorted(t)
        json.dump({'names': s.names, 'starts': s.starts}, open(c, 'w'))
    def u(s, a): return struct.unpack_from('<I', s.d, a-B)[0] if B <= a < B+len(s.d)-4 else 0
    def refs(s, v):
        p = struct.pack('<I', v); o = s.d.find(p); r = []
        while o >= 0: r.append(o+B); o = s.d.find(p, o+1)
        return r
    def callers(s, f):
        r = []
        for m in re.finditer(rb'[\xe8\xe9]', s.d[:CODE_END-B]):
            a = m.start()+B
            if (a+5+struct.unpack_from('<i', s.d, a+1-B)[0]) & 0xffffffff == f: r.append(a)
        return r
    def cstr(s, a):
        if not 0x750000 < a < B+len(s.d): return None
        e = s.d.find(b'\0', a-B); t = s.d[a-B:e]
        return t.decode() if 3 < len(t) < 80 and all(32 <= c < 127 for c in t) else None
    def vt(s, a, n=400):
        r = []
        while len(r) < n and 0x401000 <= s.u(a) < CODE_END and (not r or a not in s.names): r.append(s.u(a)); a += 4
        return r
    def dis(s, a, n=0x400, stop=True):
        r = []; far = a
        for i in s.md.disasm(s.d[a-B:a-B+n], a):
            t = i.op_str
            for h in re.findall(r'0x[0-9a-f]+', t):
                v = int(h, 16)
                if v in s.names: t += '  ; vt ' + s.names[v]
                elif s.cstr(v): t += '  ; "%s"' % s.cstr(v)
            r.append('%x %s %s' % (i.address, i.mnemonic, t))
            if i.mnemonic[0] == 'j' and i.op_str.startswith('0x'): far = max(far, int(i.op_str, 16))
            if stop and i.mnemonic in ('ret', 'int3') and i.address >= far: break
        return r
