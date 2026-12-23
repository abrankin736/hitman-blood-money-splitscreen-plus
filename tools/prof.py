"""prof.py <run> [doing] [rows]: table from cam_prof.bin of a run made with prof=1. doing: all, turn, other, 1..4 (a view). "in" = share of the notes with this function anywhere on the stack, "at" = being in it right now."""
import sys, os, struct, bisect, re, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import Img
W = r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out'
run, doing, rows = sys.argv[1], (sys.argv[2:] + ['all'])[0], int((sys.argv[3:] + ['45'])[0])
m = Img(W + r'\dump\image_running.bin'); d = open(W + r'\runs\%s\cam_prof.bin' % run, 'rb').read(); base = struct.unpack('<I', d[:4])[0]; d = d[4:]; N = 62
sy = []
for l in open(W + r'\build\dinput8.map', errors='replace'):
    q = re.match(r'\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8}) f', l)
    if q: sy.append((int(q[2], 16) - 0x10000000 + base, q[1]))
sy.sort(); sa = [x[0] for x in sy]
dll = open(W + r'\build\dinput8.dll', 'rb').read(); pe = struct.unpack_from('<I', dll, 60)[0]; sec = pe + 24 + struct.unpack_from('<H', dll, pe + 20)[0]
tv, tn, tr = struct.unpack_from('<III', dll, sec + 12)      # .text: address, size, place in the file
def modcall(a):      # the same for the mod's own code (only right with the build the run was made with)
    o = a - base - tv + tr; b = dll[o-7:o]; return len(b) == 7 and (b[2:3] == b'\xe8' or b[5:6] == b'\xff' or b[4:5] == b'\xff' or b[1:2] == b'\xff' or b[0:1] == b'\xff')
def call(a):      # is there a call just before this place?
    o = a - 0x400000; b = m.d[o-7:o]
    return b[2:3] == b'\xe8' or b[5:6] == b'\xff' or b[4:5] == b'\xff' or b[1:2] == b'\xff' or b[0:1] == b'\xff'
def name(a, ret=True):
    if 0x401000 <= a < 0x750000: return '%x' % m.starts[bisect.bisect_right(m.starts, a) - 1] if not ret or call(a) else None
    if sa and base <= a < sa[-1] + 0x4000:
        if ret and not modcall(a): return None
        k = bisect.bisect_right(sa, a) - 1; return 'MOD ' + re.sub(r'^\?|@@.*', '', sy[k][1]) if k >= 0 else None
    return None if ret else 'system'
want = {'all': None, 'turn': 1, 'other': 0}.get(doing, int(doing) + 1 if doing.isdigit() else None)
inn, at, own, n, tot = collections.Counter(), collections.Counter(), collections.Counter(), 0, collections.Counter()
for i in range(0, len(d) - N * 4 + 1, N * 4):
    v = struct.unpack_from('<%dI' % N, d, i); tot[v[0]] += 1
    if want is not None and v[0] != want: continue
    n += 1; e = name(v[1], False); at[e] += 1
    own[next((x for x in ([e] if e != 'system' else []) + [name(a) for a in v[2:] if a] if x), 'system')] += 1
    for x in {name(a) for a in v[2:] if a} | {e}:
        if x: inn[x] += 1
print('notes by doing (0 other, 1 turns, 2.. views):', dict(sorted(tot.items())), '| used here', n)
for k, c in inn.most_common(rows): print('%5.1f%% in %5.1f%% at  %s' % (100 * c / n, 100 * at[k] / n, k))
print('--- innermost function of game or mod (Windows and the driver count for whoever called them)')
for k, c in own.most_common(rows): print('%5.1f%%  %s' % (100 * c / n, k))
