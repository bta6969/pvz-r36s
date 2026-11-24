"""Sube archivos fuente (rutas relativas a la raiz del proyecto) a la consola y corre make.
Uso: push_make.py <archivo> [archivo ...]"""
import paramiko, sys, os
from console import connect
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
R = '/home/ark/Plants Vs Zombies/'
s = connect(timeout=60, banner_timeout=90)
sf = s.open_sftp()
for f in sys.argv[1:]:
    sf.put(os.path.join(ROOT, f), R + f.replace(chr(92), '/')); print('subido', f)
_, o, _ = s.exec_command(f'cd "{R}build" && make -j2 2>&1 | grep -E "error|Error|warning: unused|Linking|Built target" | tail -20; [ -x re-plants-vs-zombies ] && cp re-plants-vs-zombies /roms2/ports/pvz/ && echo "copiado a /roms2/ports/pvz"', timeout=1800)
print(o.read().decode('utf-8', 'replace'))
s.close()
