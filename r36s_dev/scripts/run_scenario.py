"""Escenario automatizado en la R36S: juego + inyector uinput + volcados por tiempo.
Uso: run_scenario.py <tag> <segundos> <dump_ms> "<env extra>" "<cmd inyector 1>" "<cmd 2>" ...
Ej:  run_scenario.py cur 90 5000 "PVZ_SOFT_CURSOR=1 PVZ_NO_GAMEPAD=1" "sleep 25" "move 300 200" "click" "sleep 10" "key esc"
"""
import paramiko, sys, io, os, gzip, shlex
from console import connect
from PIL import Image
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
TAG, SECS, DMS, ENV = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
INJ = ' '.join(shlex.quote(a) for a in sys.argv[5:])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'frames', TAG); os.makedirs(OUT, exist_ok=True)
s = connect(timeout=30)
def run(c, t=900):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
run('pkill -9 -f ./re-plants-vs-zombies; sudo systemctl stop emulationstation; sleep 2; rm -f /tmp/pvz_frame_* /tmp/pvz_inject.log')
cmd = (f'cd "/home/ark/Plants Vs Zombies/build"; '
       + (f'(sudo /home/ark/inject {INJ} > /tmp/pvz_inject.log 2>&1 &); ' if INJ else '')
       + f'START=$(date +%s); {ENV} PVZ_DUMP_MS={DMS} SDL_VIDEODRIVER=KMSDRM SDL_AUDIODRIVER=alsa timeout -k 5 {SECS} ./re-plants-vs-zombies > /tmp/pvz_run.log 2>&1; '
       'echo EXIT=$? after $(( $(date +%s) - START ))s; '
       'grep -E "First Draw|Avg FPS|Segmentation|Shader error|MY_CODE_GL:|PVZ_NO_GAMEPAD|mapping" /tmp/pvz_run.log | head; '
       'echo underruns=$(grep -c underrun /tmp/pvz_run.log); cat /tmp/pvz_inject.log; gzip -f /tmp/pvz_frame_*.ppm; gzip -kf /tmp/pvz_run.log')
print(run(cmd, SECS + 300))
run('sudo systemctl start emulationstation')
sf = s.open_sftp()
for f in sorted(sf.listdir('/tmp')):
    if f.startswith('pvz_frame_') and f.endswith('.ppm.gz'):
        loc = os.path.join(OUT, f); sf.get('/tmp/' + f, loc)
        im = Image.open(io.BytesIO(gzip.open(loc).read())); im.save(loc.replace('.ppm.gz', '.png')); os.remove(loc)
        print('frame', f.replace('.ppm.gz', '.png'))
sf.get('/tmp/pvz_run.log.gz', os.path.join(OUT, 'run.log.gz'))
s.close()
