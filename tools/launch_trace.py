"""Trace the TEST COPY's start: windows + dialog text, modules, exit time; dump once memory is stable.
usage: python -I launch_trace.py <game dir> <out dir> <seconds> [NAME=VALUE ...]"""
import sys, os, time, subprocess, hashlib, ctypes as C
from ctypes import wintypes as W
game, out = map(os.path.abspath, sys.argv[1:3]); secs = float(sys.argv[3]); env = dict(a.split('=', 1) for a in sys.argv[4:])
assert 'steamapps' not in game.lower()
k = C.WinDLL('kernel32'); u = C.WinDLL('user32'); ps = C.WinDLL('psapi'); u.SetProcessDPIAware(); k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
E = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
e = {a: b for a, b in os.environ.items() if not a.upper().startswith('STEAM')}; e.update(env)
STEAM = r'C:\Program Files (x86)\Steam'  # as Steam itself does: its genuine steam.dll must be findable
e['PATH'] = STEAM + ';' + e['PATH']
t0 = time.time(); p = subprocess.Popen([os.path.join(game, 'HitmanBloodMoney.exe')], cwd=game, env=e); h = k.OpenProcess(0x410, False, p.pid)
def rd(a, n):
    b = C.create_string_buffer(n); g = C.c_size_t(); return b.raw if k.ReadProcessMemory(h, a, b, n, C.byref(g)) else bytes(n)
def txt(w):
    b = C.create_unicode_buffer(400); u.GetWindowTextW(w, b, 400); c = C.create_unicode_buffer(80); u.GetClassNameW(w, c, 80); return c.value, b.value
def wins():
    r = []
    def cb(w, _):
        q = W.DWORD(); u.GetWindowThreadProcessId(w, C.byref(q))
        if q.value == p.pid and u.IsWindowVisible(w):
            kids = []; f = E(lambda c, _: (kids.append(txt(c)), True)[1]); u.EnumChildWindows(w, f, 0)
            R = W.RECT(); u.GetWindowRect(w, C.byref(R)); r.append((w, txt(w), tuple(kids), (R.left, R.top, R.right, R.bottom)))
        return True
    u.EnumWindows(E(cb), 0); return r
def mods():
    a = (W.HMODULE * 512)(); n = W.DWORD(); ps.EnumProcessModulesEx(W.HANDLE(h), a, C.sizeof(a), C.byref(n), 3); r = []
    for m in a[:n.value // C.sizeof(W.HMODULE)]:
        b = C.create_unicode_buffer(300); ps.GetModuleBaseNameW(W.HANDLE(h), W.HMODULE(m), b, 300); r.append(b.value)
    return r
seen = None; M = set(); dig = None; n = 0
try:
    while p.poll() is None and time.time() - t0 < secs:
        t = '%.2fs' % (time.time() - t0); w = wins()
        if w != seen: print(t, 'windows', [x[1:] for x in w]); seen = w
        if any(x[1][0] == '#32770' for x in w): print('dialog: stopping'); break
        m = set(mods()) - M
        if m: M |= m; print(t, 'modules +', len(m), sorted(x for x in m if 'steam' in x.lower() or 'd3d' in x.lower()))
        img = rd(0x400000, 0x5C8000); g = hashlib.sha1(img[0x1000:0x340000]).digest()
        if any(img) and g != dig: dig = g; n += 1; print(t, 'code changed, .?AV count', img.count(b'.?AV'), 'build', img[img.find(b'blood-build'):][:30] if b'blood-build' in img else None, hex(0x400000 + max(img.find(b'blood-build'), 0)))
        last = img if any(img) else globals().get('last', b''); time.sleep(.1)
    print('exit', p.poll(), 'at %.2fs' % (time.time() - t0)); open(os.path.join(out, 'image_running.bin'), 'wb').write(last)
    if p.poll() is None and seen:
        from PIL import ImageGrab
        u.SetForegroundWindow(seen[-1][0]); time.sleep(.4); ImageGrab.grab(seen[-1][3], all_screens=True).save(os.path.join(out, 'launch.png')); print('screenshot of', seen[-1][1])
finally:
    if p.poll() is None: p.terminate(); p.wait(10); print('stopped')
