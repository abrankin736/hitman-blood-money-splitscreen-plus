"""usage: scriptnames.py <image> [word ...]   PC address of every function the level scripts can call (guide: list in engine/ScriptInterfaces/scriptinterfaces.h, same order as the PC table at 0x7F1D20)"""
import re,struct,sys
G=r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\guide\open-blood-money\src\engine\ScriptInterfaces\scriptinterfaces.h'
def load(image):
    d=open(image,'rb').read(); names=re.findall(r'^\s*\(void \*\)(\w+),',open(G,encoding='utf-8',errors='replace').read(),re.M)
    return [(struct.unpack_from('<I',d,0x3F1D20+4*i)[0],n) for i,n in enumerate(names)]
if __name__=='__main__':
    L=load(sys.argv[1]); print(len(L),'names')
    for a,n in L:
        if any(w.lower() in n.lower() for w in sys.argv[2:]): print(hex(a),n)
