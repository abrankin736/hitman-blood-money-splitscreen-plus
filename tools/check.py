"""usage: check.py <run name> : what went wrong in a run, what the bot did, and whether the owner's saves are untouched. Exit code 1 if a check fails."""
import sys, os, re, filecmp
HERE = os.path.dirname(os.path.abspath(__file__)); DOC = os.path.expanduser('~') + r'\Documents'
log = os.path.join(DOC, r'Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\runs', sys.argv[1], 'splitscreen.log'); bad = 0
L = open(log, errors='replace').read().splitlines()
for what in ('exception', 'GAME ENDED BY ITSELF', 'engine check failed', 'HEAP ', 'WRONG TARGET', 'NOT THERE', 'STRETCHED', 'BONE DRAWN OUT', 'BONE TABLE CHANGED', 'TEMPLATE CHANGED', 'GONE', 'STUCK', 'WRONG', 'not found', 'differs', 'spawn failed'):
    h = [l for l in L if what in l and not (what == 'WRONG' and 'WRONG TARGET' in l)]
    if what == 'WRONG TARGET': h = [l for l in h if 'WRONG TARGET: ' in l or re.search(r'state (?!19 )\d+ cam [-\d]+ away mode [-\d]+ upd \d+ WRONG TARGET', l)]      # the camera of somebody who is dead (state 19) floats where it likes (rq1)
    if what == 'GONE':      # the mission is over: its last scene hides everybody
        end = [i for i, l in enumerate(L) if 'way out: player' in l and l.rstrip().endswith('missing: 0')]; h = [l for l in h if not end or L.index(l) < end[0]]
    if h: bad += 1; print('FAIL %-20s %d times, first: %s' % (what, len(h), h[0][:170]))
up = {}      # a dead player's body that climbs (rest.h; run fs5: 1,360 a second)
for l in L:
    for m in re.finditer(r'\bp(\d) -?\d+ (-?\d+) -?\d+ state (\d+)', l): up.setdefault(m.group(1), []).append((int(m.group(3)), int(m.group(2))))
for p, r in up.items():
    n = sum(a[0] == b[0] == c[0] == 19 and b[1] - a[1] > 300 and c[1] - b[1] > 300 for a, b, c in zip(r, r[1:], r[2:]))
    if n: bad += 1; print('FAIL the body of player %s climbs (%d times in a row)' % (p, n))
t = [int(m.group(1)) for l in L for m in [re.match(r'\[ *(\d+) f', l)] if m]; s = [int(re.match(r'\[ *(\d+)', l).group(1)) for l in L if '] started' in l]
fps = [float(m.group(1)) for l in L for m in [re.search(r'fps ([\d.]+), frames with \w+ views ([1-9]\d+)', l)] if m]
one = any(' 1 players wanted' in l for l in L); gone = [i for i, l in enumerate(L) if re.search(r'letting go of [2-4] players', l)]; back_ = [i for i, l in enumerate(L) if re.search(r'(\d) of \1 players in the level', l)]
if gone and (not back_ or back_[-1] < gone[-1]): bad += 1; print('FAIL the players did not come back after the last level change')
elif gone: print('all players came back after %d level change(s)' % len(gone))
if one: print('one player only; fps average %s' % re.findall(r'fps ([\d.]+)', '\n'.join(L))[-1:])
elif not s: bad += 1; print('FAIL the extra players never appeared')
else: print('extra players after %.0f s, then %.0f s of play; fps lowest %s, average %s' % (s[0] / 1000, (t[-1] - s[-1]) / 1000, min(fps, default='-'), '%.0f' % (sum(fps) / len(fps)) if fps else '-'))
# characters' turns (turnlog=1, on in t.sh): the first seconds after the level has started do not count
w = [(int(m.group(1)), int(m.group(2))) for l in L for m in [re.match(r'\[ *(\d+) f.*turns: .*longest wait (\d+) ms', l)] if m]; stop = [(int(m.group(1)), m.group(2) == 'paused: one view') for l in L for m in [re.match(r'\[ *(\d+) f.*(paused: one view|running: all views)', l)] if m]; quiet = [(q - 100, next((z for z, on in stop[k:] if not on), 1 << 40) + 2500) for k, (q, on) in enumerate(stop) if on] + [(q - 100, q + 2500) for q, on in stop]; w = [x[1] for x in w if x[0] > (s[-1] if s else 0) + 6000 and not any(q <= x[0] < z for q, z in quiet)]      # nobody moves while the game is paused: that is not waiting
if w: slow = max(w) > 4000 or sorted(w)[len(w) // 2] > 1000; bad += slow; print('%scharacters wait for their turn: longest %d ms, usually %d ms (one player on the original turn time, M03 with shooting: longest 1625, usually 297; with the old fault 20156 and 4891)' % ('FAIL ' if slow else '', max(w), sorted(w)[len(w) // 2]))
fall = sorted(int(m.group(1)) for l in L for m in [re.search(r'is dead (\d+) ms after the last hit', l)] if m)
if fall: print('%d people shot; from the last hit to the fall: middle %d ms, longest %d ms (a long one can also be somebody who lived on and died of something else)' % (len(fall), fall[len(fall) // 2], fall[-1]))
for l in L:
    if '] bot p' in l or '] mash p' in l: print('  ', l.split('] ', 1)[1][:150])
live, back = DOC + r'\Hitman Blood Money\Profiles', os.path.join(HERE, r'..\local\save-backup-2026-12-27\Documents\Profiles')
def files(r): return {os.path.relpath(os.path.join(d, f), r) for d, _, n in os.walk(r) for f in n}
a, b = files(live), files(back); dif = sorted((a ^ b) | {f for f in a & b if not filecmp.cmp(os.path.join(live, f), os.path.join(back, f), False)})
if dif: bad += 1; print('FAIL saves differ from the backup:', dif[:6])
else: print('saves: same as the backup (%d files)' % len(b))
if any('==== FROZEN' in l for l in L): bad += 1; print('FAIL the game froze')
print('RESULT', 'FAILED (%d)' % bad if bad else 'ok'); sys.exit(bad > 0)
