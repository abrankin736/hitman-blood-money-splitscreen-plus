# Things that are packed but that nothing asks for: films, help topics, kinds of weapon upgrade, items without a level, texts
# marked by the makers. Only prints; run it in a folder outside the repository.
# usage: left.py <game folder> <unpacked program>
import glob, os, re, sys, zipfile

GAME, EXE = sys.argv[1:3]
SCENES = GAME + '/Scenes/'
exe = open(EXE, 'rb').read()
clean = lambda b: re.sub(rb'[^ -~]+', b' ~ ', b).decode()


def parts(name, kinds):
    z = zipfile.ZipFile(SCENES + name)
    return b''.join(z.read(n) for n in z.namelist() if n.rsplit('.', 1)[-1].upper() in kinds)


def films():
    objects = b''.join(parts(os.path.relpath(f, SCENES), ('PRP', 'BUF')).lower() for f in glob.glob(SCENES + '**/*.ZIP', recursive=True))
    for f in glob.glob(GAME + '/Movies/**/*.bik', recursive=True):
        name = os.path.basename(f)[:-4].lower().encode()
        if not re.search(rb'(?<![a-z0-9_])' + re.escape(name) + rb'(?![a-z0-9_])', objects + exe.lower()): print('film nobody starts:', f)


def help_topics():
    texts = parts('M00/M00_main.ZIP', ('LOC',))
    asks = parts('M00/M00_main.ZIP', ('PRP', 'BUF', 'GMS')) + open(GAME + '/Scriptcs/_gamerelease/M00.dll', 'rb').read() + exe
    topics = {re.sub(rb'_(PC|PS2|XBOX|XENON)$', b'', i) for i in re.findall(rb'\0(\d\d_[A-Za-z0-9_]{3,40})\0', texts)}
    print('help topics nobody asks for:', sorted(t.decode() for t in topics if t not in asks))


def upgrades():
    texts, objects = parts('hideout/hideout_main.ZIP', ('LOC',)), parts('hideout/hideout_main.ZIP', ('PRP', 'BUF'))
    for k in ('AmmoACP Ammo127mm DualActionAuto BiPod ScopeType3 NightVision ClipX4 CarbonBarrel ShortBarrel BoltAction').split():
        print('upgrade %-16s program %d, hideout %d, text %d' % (k, exe.count(k.encode()), objects.count(k.encode()), texts.count(k.encode())))


def items():
    names = set(re.findall(rb'(?<![A-Za-z0-9_])((?:Gun|CC|Equip|Item|Food|Scope|Container)_[A-Za-z0-9_]{3,40})\0', exe))
    levels = b''.join(parts(os.path.relpath(f, SCENES), ('PRP', 'BUF')) for f in glob.glob(SCENES + '*/*_main.ZIP'))
    there = set(re.findall(rb'[A-Za-z0-9_]{6,60}', levels))
    print('items in no main level:', sorted(n.decode() for n in names if n not in there))


def marked():
    texts = parts('hideout/hideout_main.ZIP', ('LOC',)) + parts('M00/M00_main.ZIP', ('LOC',))
    print('marked "not in use":', sorted({clean(texts[max(0, m.start() - 40):m.end()]) for m in re.finditer(rb'(?i)not in use', texts)}))


if __name__ == '__main__':
    films(), help_topics(), upgrades(), items(), marked()
