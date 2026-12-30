# shader.py: turns src/picture.hlsl into src/picture.inc with the compiler that is part of Windows. Only needed after a change there.
import ctypes as C, os, re
src = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")
text = open(os.path.join(src, "picture.hlsl"), "rb").read()
dll = C.WinDLL("D3DCompiler_47.dll")
code, err = C.c_void_p(), C.c_void_p()
hr = dll.D3DCompile(C.c_char_p(text), C.c_size_t(len(text)), None, None, None, C.c_char_p(b"main"), C.c_char_p(b"ps_2_0"),
                    C.c_uint(1 << 15), C.c_uint(0), C.byref(code), C.byref(err))
def data(b):
    vt = C.cast(C.cast(b, C.POINTER(C.c_void_p))[0], C.POINTER(C.c_void_p))
    p = C.WINFUNCTYPE(C.c_void_p, C.c_void_p)(vt[3])(b)
    n = C.WINFUNCTYPE(C.c_size_t, C.c_void_p)(vt[4])(b)
    return C.string_at(p, n)
if hr:
    raise SystemExit(data(err).decode() if err else hex(hr & 0xFFFFFFFF))
b = data(code)
w = [int.from_bytes(b[i:i + 4], "little") for i in range(0, len(b), 4)]
# without the comments the compiler puts in (0xLLLLFFFE)
out, i = [w[0]], 1
while i < len(w):
    if w[i] & 0xFFFF == 0xFFFE and w[i] != 0xFFFF:
        i += 1 + (w[i] >> 16 & 0x7FFF)
        continue
    out.append(w[i])
    i += 1
with open(os.path.join(src, "picture.inc"), "w", newline="\n") as f:
    f.write("// made by tools/shader.py from picture.hlsl\n")
    for k in range(0, len(out), 8):
        f.write(" ".join("0x%08X," % x for x in out[k:k + 8]) + "\n")
print(len(out), "words")
