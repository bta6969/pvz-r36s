"""Prueba end-to-end del launcher de Ports real (gptokeyb + juego) usando el clon del gamepad.
Uso: run_launcher_test.py <tag> <segundos> <dump_ms> "<cmd pad 1>" "<cmd pad 2>" ...   (cmds: sleep N | press a | hold right 1500)"""
import paramiko, sys, io, os, gzip, shlex
from console import connect
from PIL import Image
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
TAG, SECS, DMS = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
PAD = ' '.join(shlex.quote(a) for a in sys.argv[4:])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'frames', TAG); os.makedirs(OUT, exist_ok=True)
s = connect(timeout=30)
def run(c, t=900):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
run('sudo systemctl stop emulationstation; sleep 2; rm -f /tmp/pvz_frame_* /tmp/pvz_pad.log')
print(run(
    f'(sudo /home/ark/padclone {PAD} > /tmp/pvz_pad.log 2>&1 &); '
    f'(sleep {SECS}; pkill -x re-plants-vs-zo) & '
    f'START=$(date +%s); PVZ_DUMP_MS={DMS} bash "/roms2/ports/Plants Vs Zombies.sh"; echo LAUNCHER_DONE after $(( $(date +%s) - START ))s; '
    'grep -E "First Draw|PVZ_NO_GAMEPAD|SDL_GAMECONTROLLERCONFIG|Segmentation|MY_CODE_GL:" /roms2/ports/pvz/last_run.log | head; '
    'echo underruns=$(grep -c underrun /roms2/ports/pvz/last_run.log); pgrep -a gptokeyb; cat /tmp/pvz_pad.log; '
    'gzip -f /tmp/pvz_frame_*.ppm; gzip -c /roms2/ports/pvz/last_run.log > /tmp/pvz_run.log.gz', SECS + 300))
run('sudo systemctl start emulationstation')
sf = s.open_sftp()
for f in sorted(sf.listdir('/tmp')):
    if f.startswith('pvz_frame_') and f.endswith('.ppm.gz'):
        loc = os.path.join(OUT, f); sf.get('/tmp/' + f, loc)
        im = Image.open(io.BytesIO(gzip.open(loc).read())); im.save(loc.replace('.ppm.gz', '.png')); os.remove(loc)
sf.get('/tmp/pvz_run.log.gz', os.path.join(OUT, 'run.log.gz'))
print('frames:', len([x for x in os.listdir(OUT) if x.endswith('.png')]))
s.close()
