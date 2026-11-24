"""Corre el juego N veces bajo gdb (sin entrada) para cazar crashes de carga. Uso: run_gdb_loop.py <veces> <segundos> "<env>" """
import paramiko, sys, io
from console import connect
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
N, SECS, ENV = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else ''
s = connect(timeout=30)
def run(c, t=900):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
run('sudo systemctl stop emulationstation; sleep 2')
for i in range(N):
    out = run(f'cd "/home/ark/Plants Vs Zombies/build"; {ENV} SDL_VIDEODRIVER=KMSDRM SDL_AUDIODRIVER=alsa timeout -s INT {SECS} '
              'gdb -q -batch -ex "handle SIGINT stop" -ex run -ex "bt 25" -ex "thread apply all bt 12" --args ./re-plants-vs-zombies > /tmp/pvz_gdb.log 2>&1; '
              'grep -n -A60 "SIGSEGV\|SIGABRT\|SIGBUS" /tmp/pvz_gdb.log | head -120', SECS + 60)
    print(f'--- run {i}:', 'CRASH' if 'SIG' in out else 'ok')
    if 'SIG' in out:
        print(out)
run('sudo systemctl start emulationstation')
s.close()
