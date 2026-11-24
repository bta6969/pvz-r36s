"""Lista los archivos de un main.pak (PopCap: XOR 0xF7, header 0xBAC04AC0 v0).
Uso: paklist.py <main.pak> [filtro]"""
import sys, struct
def entries(path):
    raw = open(path, 'rb').read(4_000_000)
    d = bytes(b ^ 0xF7 for b in raw)
    i = 8  # magic + version
    out = []
    while True:
        flag = d[i]; i += 1
        if flag & 0x80:
            break
        n = d[i]; i += 1
        name = d[i:i + n].decode('latin1'); i += n
        size = struct.unpack('<I', d[i:i + 4])[0]; i += 4 + 8  # size + filetime
        out.append((name, size))
    return out
if __name__ == '__main__':
    flt = sys.argv[2].lower() if len(sys.argv) > 2 else ''
    e = entries(sys.argv[1])
    print(len(e), 'archivos')
    for n, s in e:
        if flt in n.lower():
            print(s, n)

def extract(path, want):
    """Devuelve el contenido de un archivo del pak (nombre con \ como en el pak)."""
    raw = open(path, 'rb').read()
    d = bytes(b ^ 0xF7 for b in raw[:4_000_000])
    i = 8; pos = None; files = []
    while True:
        flag = d[i]; i += 1
        if flag & 0x80: break
        n = d[i]; i += 1; name = d[i:i + n].decode('latin1'); i += n
        size = struct.unpack('<I', d[i:i + 4])[0]; i += 12
        files.append((name, size))
    off = i
    for name, size in files:
        if name.lower() == want.lower():
            return bytes(b ^ 0xF7 for b in raw[off:off + size])
        off += size
