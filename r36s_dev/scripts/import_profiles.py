"""Importa perfiles de una partida de PC (users.dat + userN.dat) a la consola sin pisar los existentes.
Uso: import_profiles.py <carpeta userdata PC> [Nombre ...]
Hace backup en /home/ark/pvz_save_backup_<fecha>_preimport.tgz. Las partidas en curso (gameN_M.dat)
no se copian: son volcados binarios atados a la compilacion y el juego las rechaza."""
import paramiko, struct, sys, io, time
from console import connect

SRC = sys.argv[1]
WANT = sys.argv[2:]
BUILD = '/home/ark/Plants Vs Zombies/build'
UD = BUILD + '/savedata/userdata'


def parse_users(b):
    ver, = struct.unpack_from('<i', b, 0)
    assert ver == 14, ver
    n, = struct.unpack_from('<h', b, 4)
    off, out = 6, []
    for _ in range(n):
        l, = struct.unpack_from('<h', b, off); off += 2
        name = b[off:off + l].decode('latin-1'); off += l
        seq, pid = struct.unpack_from('<II', b, off); off += 8
        out.append([name, seq, pid])
    return out


def build_users(profiles):
    b = struct.pack('<ih', 14, len(profiles))
    for name, seq, pid in profiles:
        nb = name.encode('latin-1')
        b += struct.pack('<h', len(nb)) + nb + struct.pack('<II', seq, pid)
    return b


src = parse_users(open(SRC + '/users.dat', 'rb').read())
s = connect(timeout=30)
def run(c):
    _, o, _ = s.exec_command(c + ' 2>&1'); return o.read().decode()
stamp = time.strftime('%Y%m%d_%H%M%S')
print(run(f'cd "{BUILD}" && tar czf /home/ark/pvz_save_backup_{stamp}_preimport.tgz registry.regemu savedata && echo backup /home/ark/pvz_save_backup_{stamp}_preimport.tgz'))
sf = s.open_sftp()
dst = parse_users(sf.open(UD + '/users.dat').read())
names = {p[0].lower() for p in dst}
next_id = max(p[2] for p in dst) + 1
next_seq = max(p[1] for p in dst) + 1
for name, seq, pid in src:
    if WANT and name not in WANT:
        continue
    if name.lower() in names:
        print('ya existe, salteo:', name); continue
    data = open(f'{SRC}/user{pid}.dat', 'rb').read()
    with sf.open(f'{UD}/user{next_id}.dat', 'wb') as f:
        f.write(data)
    print(f'{name}: user{pid}.dat -> user{next_id}.dat')
    dst.append([name, next_seq, next_id]); next_id += 1; next_seq += 1
with sf.open(UD + '/users.dat', 'wb') as f:
    f.write(build_users(dst))
print('perfiles:', dst)
s.close()
