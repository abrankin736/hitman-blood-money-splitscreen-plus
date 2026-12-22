"""Read-only: while the Steam message box is open, list Steam-related names the start-up wrapper uses. Does not alter the process."""
import sys, os, re, time, subprocess, ctypes as C
from ctypes import wintypes as W
game = os.path.abspath(sys.argv[1]); assert 'steamapps' not in game.lower()
k = C.WinDLL('kernel32'); k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
class MBI(C.Structure): _fields_ = [('Base', C.c_void_p), ('ABase', C.c_void_p), ('AProt', W.DWORD), ('Part', W.DWORD), ('Size', C.c_size_t), ('State', W.DWORD), ('Prot', W.DWORD), ('Type', W.DWORD)]
k.VirtualQueryEx.argtypes = [W.HANDLE, C.c_void_p, C.POINTER(MBI), C.c_size_t]
p = subprocess.Popen([os.path.join(game, 'HitmanBloodMoney.exe')], cwd=game); h = k.OpenProcess(0x410, False, p.pid)
try:
    time.sleep(2.5); a = 0; m = MBI(); pat = re.compile(rb'(?i)[\x20-\x7e]*(?:steam|valve|sharedmem)[\x20-\x7e]*'); seen = set()
    while a < 0x7FFF0000 and k.VirtualQueryEx(h, a, C.byref(m), C.sizeof(m)):
        if m.State == 0x1000 and not m.Prot & 0x101 and m.Type in (0x20000, 0x1000000) and m.Size < 64 << 20:
            b = C.create_string_buffer(m.Size); g = C.c_size_t()
            if k.ReadProcessMemory(h, a, b, m.Size, C.byref(g)):
                for buf, tag in ((b.raw, 'A'), (b.raw[::2], 'W'), (b.raw[1::2], 'W')):
                    for s in pat.finditer(buf):
                        t = s.group().decode()[:150]
                        if t not in seen and 'PATH' not in t.upper()[:6]: seen.add(t); print(hex(a), 'private' if m.Type == 0x20000 else 'image', tag, t)
        a += m.Size
finally: p.terminate(); p.wait(10); print('stopped')
