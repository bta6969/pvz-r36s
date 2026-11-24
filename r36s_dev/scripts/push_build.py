"""Sube archivos (rutas relativas al proyecto) a la consola y compila. Uso: push_build.py <archivo> ..."""
import paramiko, sys, os, io
from console import connect
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
s = connect(timeout=60)
sf = s.open_sftp()
for f in sys.argv[1:]:
    sf.put(os.path.join(ROOT, f), '/home/ark/Plants Vs Zombies/' + f.replace(chr(92), '/')); print('up', f)
_, o, _ = s.exec_command('cd "/home/ark/Plants Vs Zombies/build" && make -j2 2>&1 | grep -E "error|Error|Built target" | tail -20; [ -x re-plants-vs-zombies ] && cp re-plants-vs-zombies /roms2/ports/pvz/ && echo "copiado a /roms2/ports/pvz"', timeout=1800)
print(o.read().decode('utf-8', 'replace'))
