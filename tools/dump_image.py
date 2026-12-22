"""Launch the TEST COPY of Blood Money, wait for PECompact to unpack it, dump the exe image, screenshot, stop it.
usage: python -I dump_image.py <game dir> <out dir> [seconds to run]"""
import sys, os, time, subprocess, ctypes as C
from ctypes import wintypes as W
game, out = map(os.path.abspath, sys.argv[1:3]); secs = float(sys.argv[3]) if len(sys.argv) > 3 else 20
assert 'steamapps' not in game.lower(), 'refusing to run the real install'
k = C.WinDLL('kernel32', use_last_error=True); u = C.WinDLL('user32'); u.SetProcessDPIAware()
k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
BASE, SIZE, BUILD = 0x400000, 0x5C8000, 0x754D4A
p = subprocess.Popen([os.path.join(game, 'HitmanBloodMoney.exe')], cwd=game, env=dict(os.environ, SteamAppId='6860', SteamGameId='6860')); print('pid', p.pid)
h = k.OpenProcess(0x410, False, p.pid)
def rd(a, n):
    b = C.create_string_buffer(n); g = C.c_size_t()
    return b.raw if k.ReadProcessMemory(h, a, b, n, C.byref(g)) and g.value == n else None
def windows():
    r = []
    @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(w, _):
        q = W.DWORD(); u.GetWindowThreadProcessId(w, C.byref(q))
        if q.value == p.pid and u.IsWindowVisible(w):
            t = C.create_unicode_buffer(200); u.GetWindowTextW(w, t, 200); c = C.create_unicode_buffer(100); u.GetClassNameW(w, c, 100)
            R = W.RECT(); u.GetWindowRect(w, C.byref(R)); r.append((w, t.value, c.value, (R.left, R.top, R.right, R.bottom)))
        return True
    u.EnumWindows(cb, 0); return r
t0 = time.time(); last = None; build = None
try:
    while time.time() - t0 < secs and p.poll() is None:
        b = rd(BUILD, 64)
        if b and b != last: last = b; print('%.1fs' % (time.time() - t0), 'build string:', b.split(b'\0')[0])
        time.sleep(.25)
    print('exit code', p.poll(), 'windows', windows())
    if p.poll() is None:
        img = bytearray(); bad = 0
        for a in range(BASE, BASE + SIZE, 4096):
            b = rd(a, 4096); bad += b is None; img += b or bytes(4096)
        open(os.path.join(out, 'image_running.bin'), 'wb').write(img); print('dumped', len(img), 'unreadable pages', bad)
        for w, t, c, r in windows():
            if r[2] - r[0] > 200:
                from PIL import ImageGrab
                u.SetForegroundWindow(w); time.sleep(.5); ImageGrab.grab(r, all_screens=True).save(os.path.join(out, 'launch.png')); break
finally:
    if p.poll() is None: p.terminate(); p.wait(10); print('stopped', p.pid)
