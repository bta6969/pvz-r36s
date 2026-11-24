"""Compara fuentes local vs R36S ignorando CRLF/espacios finales. Uso: compare_src.py [--push]"""
import paramiko, hashlib, os, sys, io, difflib
from console import connect
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
LOCAL = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
REMOTE = '/home/ark/Plants Vs Zombies'
DIRS = ['SexyAppFramework', 'Lawn', 'Sexy.TodLib', '.']
EXT = ('.cpp', '.h', '.c', '.hpp', 'CMakeLists.txt')
SKIP = ('SDL-Mixer-X', 'gl4es-master', 'build', 'r36s_dev', 'graphify-out', '3ds', 'switch')
norm = lambda b: b'\n'.join(l.rstrip() for l in b.replace(b'\r\n', b'\n').split(b'\n'))
files = []
for d in DIRS:
    for root, ds, fs in os.walk(os.path.join(LOCAL, d)):
        ds[:] = [x for x in ds if x not in SKIP] if d != '.' else []
        files += [os.path.relpath(os.path.join(root, f), LOCAL).replace(os.sep, '/') for f in fs if f.endswith(EXT)]
files = sorted(set(files))
s = connect(timeout=30)
sf = s.open_sftp()
diffs = []
for f in files:
    loc = open(os.path.join(LOCAL, f), 'rb').read()
    try:
        rem = sf.open(f'{REMOTE}/{f}').read()
    except IOError:
        diffs.append((f, 'MISSING_ON_DEVICE', 0, 0)); continue
    if norm(loc) != norm(rem):
        a = norm(rem).decode('latin1').split('\n'); b = norm(loc).decode('latin1').split('\n')
        d = list(difflib.unified_diff(a, b, lineterm='', n=0))
        add = sum(1 for l in d if l.startswith('+') and not l.startswith('+++'))
        rm = sum(1 for l in d if l.startswith('-') and not l.startswith('---'))
        diffs.append((f, 'DIFF', add, rm))
for f, k, a, r in diffs:
    print(f'{k:18} +{a:<4} -{r:<4} {f}')
print(len(files), 'archivos comparados,', len(diffs), 'distintos')
if '--push' in sys.argv:
    for f, k, a, r in diffs:
        sf.put(os.path.join(LOCAL, f), f'{REMOTE}/{f}'); print('subido', f)
s.close()
