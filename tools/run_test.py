"""Run the TEST COPY with the mod for a fixed time, collect log + screenshots into a run folder, stop only our process.
usage: python -I run_test.py <run name> <seconds> [scene=...] [key=value for splitscreen.ini ...]"""
import io, sys, os, time, glob, shutil, subprocess, ctypes as C
from ctypes import wintypes as W
R = r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen'; game = R + r'\game'; STEAM = r'C:\Program Files (x86)\Steam'
name, secs = sys.argv[1], float(sys.argv[2]); kv = dict(a.split('=', 1) for a in sys.argv[3:]); scene = kv.pop('scene', 'HitmanBloodMoney.gms'); res = kv.pop('res', '1024x768'); intro = kv.pop('intro', '1') != '0'; full = kv.pop('full', '0') == '1'; extra = [k for k in ('DisableAudio', 'EnableCheats') if kv.pop(k, '0') == '1'] + ['Antialias ' + v for v in [kv.pop('aa', '')] if v] + [v.replace('+', ' ') for v in kv.pop('gameini', '').split('|') if v]      # lines for the game's own ini
# While a test game is open, Steam counts the owner as playing it. So the owner comes first: no test starts while another game of Steam is open.
def other_game():      # 6860 is Blood Money itself: Steam still names it for some seconds after a test
    import winreg
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r'Software\Valve\Steam') as k: return winreg.QueryValueEx(k, 'RunningAppID')[0] not in (0, 6860)
    except OSError: return False
if name != 'manual' and other_game(): print('FAIL: not started, a game of Steam is open'); sys.exit(3)
# BLIND=1 in the environment, or blind=1: nothing is drawn (src/test/blind.h), for runs of which only the log is read. Then there is nothing to photograph either.
if os.environ.get('BLIND') and name != 'manual': kv.setdefault('blind', '1')
if kv.get('blind') == '1': kv['shotMs'] = '0'
out = os.path.join(R, 'out', 'runs', name); os.makedirs(out, exist_ok=True)
for f in glob.glob(out + r'\shot_*.png') + glob.glob(out + r'\sheet.jpg'): os.remove(f)      # a repeated run starts clean
for f in glob.glob(game + r'\shot_*.*') + glob.glob(game + r'\cam_*.bin') + glob.glob(game + r'\splitscreen.log'): os.remove(f)
open(game + r'\HitmanBloodMoney.ini', 'w', newline='').write(('' if full else 'Window\r\n') + 'Resolution %s\r\nStartUpperPos 0,0\r\nDefaultScene=%s\r\n' % (res, scene) + ''.join(k + '\r\n' for k in extra))
open(game + r'\splitscreen.ini', 'w').write('[test]\n' + ''.join('%s=%s\n' % i for i in kv.items()))
film = game + r'\Movies\Intro_bi.bik'          # intro=0: the logo video is set aside while the test copy runs (saves about 20 s), and put back at the end
if os.path.exists(film + '.off') and not os.path.exists(film): os.rename(film + '.off', film)
if not intro: os.rename(film, film + '.off')
home = R + (r'\home' if name == 'manual' else r'\home_test'); saves = home + r'\Documents\Hitman Blood Money\Profiles'      # the test copy has its own user folder, so it can never write to the real saves (Steam copies those to its cloud)
if name != 'manual' and kv.pop('fresh', '1') == '1' and os.path.isdir(saves): shutil.rmtree(saves)      # every test starts from the same profile
if not os.path.isdir(saves):
    os.makedirs(os.path.dirname(saves), exist_ok=True); src = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'local', 'save-backup-2026-12-22', 'Documents', 'Profiles')
    if os.path.isdir(src): shutil.copytree(src, saves)
    else: os.makedirs(saves)
u = C.WinDLL('user32'); env = dict(os.environ, SteamAppId='6860', SteamGameId='6860', USERPROFILE=home); env['PATH'] = STEAM + ';' + env['PATH']
# A test game runs on a Windows desktop of its own that nobody sees: it cannot take the screen, keyboard or mouse from whoever uses the PC (the owner,
# 27 December). show=1 puts it on the ordinary desktop as before (needed only to look at it, or for a real mouse and keyboard).
class Apart:
    def __init__(self):
        k = self.k = C.WinDLL('kernel32', use_last_error=True); k.OpenProcess.restype = W.HANDLE; u.CreateDesktopW.restype = W.HANDLE; u.SetThreadDesktop.argtypes = [W.HANDLE]
        self.desk = u.CreateDesktopW('hbm_tests', None, None, 0, 0x10000000, None)
        if not self.desk or not u.SetThreadDesktop(self.desk): raise OSError('no desktop for the test game')      # all window questions below are now about that desktop
        class SI(C.Structure): _fields_ = [('cb', W.DWORD), ('r', W.LPWSTR), ('desk', W.LPWSTR), ('title', W.LPWSTR)] + [(n, W.DWORD) for n in 'x y w h cx cy fill flags'.split()] + [('show', W.WORD), ('cb2', W.WORD), ('r2', C.c_void_p), ('i', W.HANDLE), ('o', W.HANDLE), ('e', W.HANDLE)]
        class PI(C.Structure): _fields_ = [('p', W.HANDLE), ('t', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]
        si, pi = SI(), PI(); si.cb = C.sizeof(si); si.desk = 'hbm_tests'
        block = C.create_unicode_buffer(''.join('%s=%s\0' % i for i in sorted(env.items(), key=lambda i: i[0].upper())) + '\0')
        if not k.CreateProcessW(game + r'\HitmanBloodMoney.exe', None, None, None, False, 0x400, block, game, C.byref(si), C.byref(pi)): raise C.WinError(C.get_last_error())
        self.h, self.pid = W.HANDLE(pi.p), pi.pid
    def poll(self):
        if self.k.WaitForSingleObject(self.h, 0): return None
        code = W.DWORD(); self.k.GetExitCodeProcess(self.h, C.byref(code)); return code.value
    def terminate(self): self.k.TerminateProcess(self.h, 1)
    def wait(self, secs):
        if self.k.WaitForSingleObject(self.h, int(secs * 1000)): raise subprocess.TimeoutExpired('game', secs)
show = kv.pop('show', '1' if name == 'manual' else '0') == '1'
p = subprocess.Popen([game + r'\HitmanBloodMoney.exe'], cwd=game, env=env) if show else Apart(); t0 = time.time(); seen = None; front = None
def wins():
    r = []
    @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(w, _):
        q = W.DWORD(); u.GetWindowThreadProcessId(w, C.byref(q))
        if q.value == p.pid and u.IsWindowVisible(w):
            t = C.create_unicode_buffer(200); u.GetWindowTextW(w, t, 200); c = C.create_unicode_buffer(80); u.GetClassNameW(w, c, 80); x = C.create_unicode_buffer(500)
            s = u.FindWindowExW(w, None, 'Static', None); s2 = u.FindWindowExW(w, s, 'Static', None) if s else None
            if s2 or s: u.GetWindowTextW(s2 or s, x, 500)
            r.append((c.value, t.value, x.value))
        return True
    u.EnumWindows(cb, 0); return r
def front_now():
    @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(w, _):
        q = W.DWORD(); u.GetWindowThreadProcessId(w, C.byref(q))
        if q.value == p.pid and u.IsWindowVisible(w):
            if show: u.keybd_event(0x12, 0, 0, 0); u.keybd_event(0x12, 0, 2, 0)      # without a key Windows does not let another program do this; on its own desktop it is not needed
            u.SetForegroundWindow(w); return False
        return True
    u.EnumWindows(cb, 0)
loaded = None
try:
    late = None      # the seconds are meant for a start of about 30 s; when the PC is busy the game needs a minute, and the run gets that much longer
    while p.poll() is None and time.time() - t0 < secs + (90 if late is None else late):
        w = wins()
        q = W.DWORD(); u.GetWindowThreadProcessId(u.GetForegroundWindow(), C.byref(q)); fr = q.value == p.pid
        if fr != front: print('%.1fs game window %s' % (time.time() - t0, 'in front' if fr else 'NOT in front')); front = fr
        if w != seen: print('%.1fs' % (time.time() - t0), w); seen = w
        if any(x[0] == '#32770' for x in w): print('dialog, stopping'); break
        try:
            log = open(game + r'\splitscreen.log', errors='replace').read()
            if late is None and 'level change: loaded' in log: late = max(0, time.time() - t0 - 32)
            # a game that loses the front while it loads never draws its first picture until it has it again (runs foc_old, foc_new; the mod before these changes does the same), and only from then on it runs in the background too: so it is brought to the front once it waits for that
            if 'level change: loaded' in log and 'first swap chain present' not in log and not fr:
                loaded = loaded or time.time()
                if time.time() - loaded > 6: print('%.1fs waits for its window: brought to the front' % (time.time() - t0)); front_now(); late = max(late, time.time() - t0 - 24); loaded = time.time()
            if 'DONE' in log: time.sleep(.5); print('got all shots at %.1fs' % (time.time() - t0)); break
        except OSError: pass
        time.sleep(.2)
    print('exit code', p.poll(), 'after %.1fs' % (time.time() - t0))
finally:
    quit_ = p.poll()      # not None: the game ended before we stopped it, so it crashed or left by itself. check.py must not call that ok
    if p.poll() is None:
        p.terminate()
        try: p.wait(40)      # a big level lets go slowly; 10 s were too few and the whole run was lost (flow1, flow2)
        except subprocess.TimeoutExpired: print("FAIL: the game does not end")
    if quit_ is not None:
        with open(game + r'\splitscreen.log', 'a') as l: l.write('\nGAME ENDED BY ITSELF, code %s, after %.1f s\n' % (hex(quit_ & 0xFFFFFFFF), time.time() - t0))
    if not intro: os.rename(film + '.off', film)
def png(f):      # the mod saves bmp because that is quick; they are kept as png
    try:
        with open(f, 'rb') as h: im = Image.open(io.BytesIO(h.read()))      # read whole first: a broken picture would otherwise stay open and could not be removed (runs suit3, suit4)
        im.load(); im.convert('RGB').save(os.path.join(out, os.path.basename(f)[:-3] + 'png'), compress_level=1)
    except Exception as e: print('unfinished picture', os.path.basename(f), e)
    try: os.remove(f)
    except OSError as e: print('left behind', os.path.basename(f), e)
from PIL import Image; from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(4) as ex: list(ex.map(png, glob.glob(game + r'\shot_*.bmp')))
for f in glob.glob(game + r'\cam_*.bin') + glob.glob(game + r'\splitscreen.log'):
    for left in range(20, -1, -1):      # just after the end the file can still be held for a moment
        try: shutil.move(f, os.path.join(out, os.path.basename(f))); break
        except OSError as e:
            if not left: print('FAIL: could not take', os.path.basename(f), e)
            time.sleep(.25)
print(sorted(os.listdir(out))[:40])
