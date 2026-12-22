"""Find out why the TEST COPY exits: try ini/env variants, freeze soon after unpacking and dump the image.
usage: python -I launch_probe.py <game dir> <out dir>"""
import sys, os, time, subprocess, ctypes as C
from ctypes import wintypes as W
game, out = map(os.path.abspath, sys.argv[1:3]); assert 'steamapps' not in game.lower()
k = C.WinDLL('kernel32'); nt = C.WinDLL('ntdll'); k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
nt.NtSuspendProcess.argtypes = nt.NtResumeProcess.argtypes = [W.HANDLE]
ini = os.path.join(game, 'HitmanBloodMoney.ini'); orig = open(ini + '.orig', 'rb').read()
def run(tag, body, env, dump=False, secs=9):
    open(ini, 'wb').write(body); e = dict(os.environ, **env); before = set(os.listdir(game)); t0 = time.time()
    p = subprocess.Popen([os.path.join(game, 'HitmanBloodMoney.exe')], cwd=game, env=e); h = k.OpenProcess(0x1F0FFF, False, p.pid)
    def rd(a, n):
        b = C.create_string_buffer(n); g = C.c_size_t(); return b.raw if k.ReadProcessMemory(h, a, b, n, C.byref(g)) else None
    try:
        if dump:
            packed = rd(0x500000, 4096); 
            while p.poll() is None and rd(0x500000, 4096) == packed and time.time() - t0 < 5: time.sleep(.002)
            time.sleep(.06); nt.NtSuspendProcess(h); bad = 0; img = bytearray()
            for a in range(0x400000, 0x9C8000, 4096):
                b = rd(a, 4096); bad += b is None; img += b or bytes(4096)
            nt.NtResumeProcess(h); open(os.path.join(out, 'image_00400000.bin'), 'wb').write(img)
            print(tag, 'dumped at %.2fs' % (time.time() - t0), 'unreadable', bad, 'zero pages', sum(not any(img[i:i+4096]) for i in range(0, len(img), 4096)), 'of', len(img)//4096)
        while p.poll() is None and time.time() - t0 < secs: time.sleep(.05)
        print(tag, 'exit', p.poll(), 'after %.2fs' % (time.time() - t0), 'new files', set(os.listdir(game)) - before)
        return p.poll() is None
    finally:
        if p.poll() is None: p.terminate(); p.wait(10)
steam = {'SteamAppId': '6860', 'SteamGameId': '6860'}
try:
    run('A original ini', orig, {}, dump=True)
    run('B original ini + steam env', orig, steam)
    run('C window + steam env', b'Window\r\n' + orig, steam)
finally: open(ini, 'wb').write(orig)
