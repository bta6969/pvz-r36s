"""Edita el registro emulado y users.dat en la consola (con backup). Uso: edit_profile.py <nuevo_nombre> [Valor=entero ...]"""
import paramiko, sys, io
from console import connect
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
NEW = sys.argv[1]
REMOTE = r'''
import struct, shutil, sys
B = "/home/ark/Plants Vs Zombies/build/"
NEW = sys.argv[1].encode()
SETS = {a.split("=")[0].encode(): int(a.split("=")[1]) for a in sys.argv[2:]}
# --- registry.regemu: "REGEMU" ver(2) nkeys(4) { keylen(4) key\0 nvals(4) { namelen(4) name\0 type(4) len(4) data } }
p = B + "registry.regemu"; shutil.copy(p, p + ".bak")
d = open(p, "rb").read(); o = 8
nkeys = struct.unpack_from("<i", d, o)[0]; o += 4
out = bytearray(d[:12]); 
for _ in range(nkeys):
    kl = struct.unpack_from("<i", d, o)[0]; key = d[o+4:o+4+kl]; o += 4 + kl
    nv = struct.unpack_from("<i", d, o)[0]; o += 4
    out += struct.pack("<i", kl) + key + struct.pack("<i", nv)
    for _ in range(nv):
        nl = struct.unpack_from("<i", d, o)[0]; name = d[o+4:o+4+nl]; o += 4 + nl
        t, ln = struct.unpack_from("<ii", d, o); o += 8
        data = d[o:o+ln]; o += ln
        n = name.rstrip(b"\0")
        if n == b"CurUser": data = NEW
        if n == b"MouseAccel": data = struct.pack("<i", 1)
        if n in SETS and t == 4: data = struct.pack("<i", SETS[n])
        out += struct.pack("<i", nl) + name + struct.pack("<ii", t, len(data)) + data
        print(n.decode(), t, data if t == 1 else struct.unpack("<i", data)[0] if len(data) == 4 else data.hex())
assert o == len(d), (o, len(d))
open(p, "wb").write(out)
# --- users.dat: ver(4) count(2) { len(2) name useSeq(4) id(4) }
u = B + "savedata/userdata/users.dat"; shutil.copy(u, u + ".bak")
d = open(u, "rb").read(); o = 4; cnt = struct.unpack_from("<h", d, o)[0]; o += 2
out = bytearray(d[:6])
for _ in range(cnt):
    ln = struct.unpack_from("<h", d, o)[0]; name = d[o+2:o+2+ln]; o += 2 + ln
    rest = d[o:o+8]; o += 8
    if name == b"Player": name = NEW
    out += struct.pack("<h", len(name)) + name + rest
    print("user", name.decode())
assert o == len(d)
open(u, "wb").write(out)
'''
EXTRA = ' '.join(sys.argv[2:])
s = connect(timeout=30)
sf = s.open_sftp(); f = sf.open('/tmp/edit_profile_remote.py', 'w'); f.write(REMOTE); f.close()
_, o, _ = s.exec_command(f'pidof re-plants-vs-zombies && echo JUEGO_CORRIENDO || python3 /tmp/edit_profile_remote.py "{NEW}" {EXTRA} 2>&1')
print(o.read().decode('utf-8', 'replace'))
s.close()
