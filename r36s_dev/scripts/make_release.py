"""Arma el zip de la release: release/pvz-r36s-<version>.zip
Contenido (se descomprime dentro de ports/):
    Plants Vs Zombies.sh
    pvz/re-plants-vs-zombies   (bajado de la consola: <PORTS>/pvz, compilado ahi)
    pvz/README.txt
NO incluye main.pak, properties/ ni partidas (datos del juego original con copyright).
Uso: make_release.py <version>   (p.ej. v1.0)"""
import sys, os, zipfile, hashlib
from console import connect, PORTS

VER = sys.argv[1] if len(sys.argv) > 1 else 'v1.0'
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'release'); os.makedirs(OUT, exist_ok=True)
EXE = os.path.join(OUT, 're-plants-vs-zombies')

s = connect(timeout=30)
s.open_sftp().get(f'{PORTS}/pvz/re-plants-vs-zombies', EXE)
s.close()
data = open(EXE, 'rb').read()
assert data[:4] == b'\x7fELF', 'el ejecutable bajado no es ELF'
print('ejecutable', len(data), 'bytes, md5', hashlib.md5(data).hexdigest())

def add(zf, src, arc, mode):
    zi = zipfile.ZipInfo.from_file(src, arc)
    zi.external_attr = (0o100000 | mode) << 16  # permisos Unix (el .sh y el juego ejecutables)
    zi.create_system = 3  # "hecho en Unix": si no, unzip ignora los permisos
    zi.compress_type = zipfile.ZIP_DEFLATED
    with open(src, 'rb') as f:
        zf.writestr(zi, f.read())

assert b'\r' not in open(os.path.join(ROOT, 'ports', 'Plants Vs Zombies.sh'), 'rb').read(), 'el .sh tiene CRLF: bash en la consola falla'
ZIP = os.path.join(OUT, f'pvz-r36s-{VER}.zip')
with zipfile.ZipFile(ZIP, 'w') as zf:
    add(zf, os.path.join(ROOT, 'ports', 'Plants Vs Zombies.sh'), 'Plants Vs Zombies.sh', 0o755)
    add(zf, EXE, 'pvz/re-plants-vs-zombies', 0o755)
    add(zf, os.path.join(ROOT, 'ports', 'pvz', 'README.txt'), 'pvz/README.txt', 0o644)
os.remove(EXE)
for zi in zipfile.ZipFile(ZIP).infolist():
    print(f'{zi.file_size:>10} {oct(zi.external_attr >> 16)} {zi.filename}')
print('listo:', ZIP, os.path.getsize(ZIP), 'bytes')
