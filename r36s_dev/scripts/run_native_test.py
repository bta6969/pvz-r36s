"""E2E del lanzador real SIN gptokeyb ni PortMaster (control nativo del juego) con el clon del gamepad.
El control fisico se oculta con chmod 600 durante la prueba y despues se restauran permisos.
Uso: run_native_test.py <tag> <segundos> <dump_ms> "<cmd pad>" ...
cmds de padclone: sleep N | press a | hold right 1500 | axis x 20000 800 | down select | up select
Env opcional: PVZ_EXTRA_ENV="VAR=1 ..." (se exporta antes del lanzador)."""
import paramiko, sys, io, os, gzip, shlex
from console import connect
from PIL import Image
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
TAG, SECS, DMS = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
EXTRA = os.environ.get('PVZ_EXTRA_ENV', '')
PAD = ' '.join(shlex.quote(a) for a in sys.argv[4:])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'frames', TAG); os.makedirs(OUT, exist_ok=True)
L = '/roms2/ports/Plants Vs Zombies.sh'
s = connect(timeout=30)
def run(c, t=900):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
try:
    run('pkill -9 -x re-plants-vs-zo; pkill gptokeyb; sudo systemctl stop emulationstation; sleep 2; '
        'rm -f /tmp/pvz_frame_* /tmp/pvz_pad.log; sudo chmod 600 /dev/input/event2 /dev/input/js0')
    print(run(
        f'(sudo /home/ark/padclone {PAD} > /tmp/pvz_pad.log 2>&1 &); sleep 2; '
        f'(sleep {SECS}; pkill -x re-plants-vs-zo; sleep 5; pkill -9 -x re-plants-vs-zo) & '
        f'S=$(date +%s); export {EXTRA} PVZ_DUMP_MS={DMS}; bash "{L}"; echo "LAUNCHER exit after $(( $(date +%s)-S ))s"; '
        'grep -a -E "NATIVE_PAD|built-in|Opened game controller|Select\\+Start|Segmentation|MY_CODE_TEST" /roms2/ports/pvz/last_run.log | head -20; '
        'pgrep -a gptokeyb || echo "sin gptokeyb"; '
        'gzip -f /tmp/pvz_frame_*.ppm; gzip -c /roms2/ports/pvz/last_run.log > /tmp/pvz_run.log.gz', SECS + 120))
finally:
    print(run('sudo chmod 660 /dev/input/event2; sudo chmod 664 /dev/input/js0; sudo systemctl start emulationstation'))
sf = s.open_sftp()
for f in sorted(sf.listdir('/tmp')):
    if f.startswith('pvz_frame_') and f.endswith('.ppm.gz'):
        loc = os.path.join(OUT, f); sf.get('/tmp/' + f, loc)
        im = Image.open(io.BytesIO(gzip.open(loc).read())); im.save(loc.replace('.ppm.gz', '.png')); os.remove(loc)
sf.get('/tmp/pvz_run.log.gz', os.path.join(OUT, 'run.log.gz'))
print('frames:', len([x for x in os.listdir(OUT) if x.endswith('.png')]))
s.close()
