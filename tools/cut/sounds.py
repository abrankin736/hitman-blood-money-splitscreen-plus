# Recordings nobody uses, and conversations nobody calls. Only prints; run it in a folder outside the repository.
# usage: sounds.py <game folder> <unpacked program>
# The big file pc_eng.str has a table (its place at +16, how many at +20, 72 bytes each: id, place, size, ..., name). A level's .WHD
# names its sounds and where they are in the big file. A recording is unused when no level has its place nor its name.
# Conversations: the subtitle texts (.LOC) in groups; unused when neither scripts, objects, film scenes nor the program name the
# group or its code. Lines placed as objects of the sound files (.SND, .SGP) are not told apart: look before you believe.
import glob, os, re, struct, sys, zipfile

GAME, EXE = sys.argv[1:3]
SCENES = GAME + '/Scenes/'


def recordings():
    with open(GAME + '/pc_eng.str', 'rb') as f:
        head = f.read(64)
        table, count = struct.unpack_from('<2I', head, 16)
        f.seek(table)
        t = f.read(72 * count)
        out = []
        for k in range(count):
            v = struct.unpack_from('<QQQQI4sQQIIQ', t, 72 * k)
            f.seek(v[7])
            out.append((f.read(v[6]).split(b'\0')[0].decode('latin1'), v[1], v[2]))
    return out


def unused(all_of_them):
    lists = [open(f, 'rb').read() for f in glob.glob(SCENES + '**/*.WHD', recursive=True)]
    places = set()
    for d in lists:
        places.update(struct.unpack('<%dI' % (len(d) // 4), d[:len(d) // 4 * 4]))
    bare = lambda n: n.split('/')[-1].rsplit('.wav', 1)[0].encode()
    return [(n, z) for n, o, z in all_of_them if o not in places and not any(bare(n) in d for d in lists)]


def conversations(all_of_them):
    exe = open(EXE, 'rb').read().lower()
    have = {n.split('/')[-1].rsplit('.wav', 1)[0].lower() for n, _, _ in all_of_them}
    for level in 'M00 M01 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13'.split():
        hay = exe + open(GAME + '/Scriptcs/_gamerelease/' + level + '.dll', 'rb').read().lower()
        texts = b''
        for name in glob.glob(SCENES + level + '/*.ZIP'):
            z = zipfile.ZipFile(name)
            for n in z.namelist():
                kind = n.upper()[-3:]
                if kind in ('PRP', 'BUF'): hay += z.read(n).lower()
                if kind == 'LOC' and name.lower().endswith('_main.zip'): texts = z.read(n)
        found = {}
        for m in re.finditer((r'([A-Za-z0-9_]{4,60})\0[^A-Za-z]{0,40}' + level + r'_([A-Za-z0-9]{2,9})_(\d\d)([A-Za-z]*)\0').encode(), texts, re.S):
            if not m[1].startswith(level.encode()): found.setdefault(m[1].decode(), (m[2].decode(), m.start()))
        for group, (code, at) in found.items():
            if group.lower().encode() in hay or (level + '_' + code + '_').lower().encode() in hay: continue
            lines = set(re.findall((level + '_' + code + r'_\d\d[A-Za-z]*').encode(), texts[at:at + 6000]))
            print(level, group, len(lines), 'lines,', sum(x.decode().lower() in have for x in lines), 'recorded')


if __name__ == '__main__':
    everything = recordings()
    left = unused(everything)
    print(len(left), 'of', len(everything), 'recordings belong to no level:')
    for n, z in sorted(left): print('%6d KB  %s' % (z >> 10, n))
    conversations(everything)
