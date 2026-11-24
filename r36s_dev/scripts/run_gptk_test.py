"""E2E: gptokeyb + juego (env del launcher) + clon del gamepad. El control fisico se oculta con
chmod 600 durante la prueba (gptokeyb y juego corren como ark) y luego se restauran permisos.
Uso: run_gptk_test.py <tag> <segundos> <dump_ms> "<cmd pad>" ..."""
import paramiko, sys, io, os, gzip, shlex
from console import connect
from PIL import Image
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
TAG, SECS, DMS = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
import os as _os
EXTRA = _os.environ.get('PVZ_EXTRA_ENV', '')
# PVZ_GDB=1: correr bajo gdb y volcar el backtrace si se cae
WRAP = 'gdb -q -batch -ex run -ex bt --args ' if _os.environ.get('PVZ_GDB') else ''
if _os.environ.get('PVZ_CORE'): EXTRA = 'ulimit -c unlimited; rm -f core*; ' + EXTRA
PAD = ' '.join(shlex.quote(a) for a in sys.argv[4:])
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'frames', TAG); os.makedirs(OUT, exist_ok=True)
s = connect(timeout=30)
def run(c, t=900):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
G = '"/home/ark/Plants Vs Zombies/build"'
try:
    run('pkill -9 -f ./re-plants-vs-zombies; sudo systemctl stop emulationstation; sleep 2; rm -f /tmp/pvz_frame_*; sudo chmod 600 /dev/input/event2 /dev/input/js0')
    print(run(
        'export SDL_GAMECONTROLLERCONFIG="$(grep 190000004b4800000011000000010000 /opt/system/Tools/PortMaster/gamecontrollerdb.txt)"; '
        f'(sudo /home/ark/padclone {PAD} > /tmp/pvz_pad.log 2>&1 &); sleep 2; '
        f'cd {G}; (/opt/system/Tools/PortMaster/gptokeyb re-plants-vs-zombies -c {G}/pvz.gptk > /tmp/gptk.log 2>&1 &); sleep 1; '
        f'{EXTRA} PVZ_NO_GAMEPAD=1 PVZ_SOFT_CURSOR=1 PVZ_DUMP_MS={DMS} SDL_VIDEODRIVER=KMSDRM SDL_AUDIODRIVER=alsa timeout -k 5 {SECS} {WRAP}./re-plants-vs-zombies > /tmp/pvz_run.log 2>&1; echo EXIT=$?; grep -A25 -E "received signal|^#0" /tmp/pvz_run.log | head -40; ls -la core* 2>/dev/null; '
        'pkill gptokeyb; grep -E "First Draw|PVZ_NO_GAMEPAD|Segmentation|Avg FPS" /tmp/pvz_run.log; echo underruns=$(grep -c underrun /tmp/pvz_run.log); '
        'gzip -f /tmp/pvz_frame_*.ppm; gzip -kf /tmp/pvz_run.log', SECS + 120))
finally:
    print(run('sudo chmod 660 /dev/input/event2; sudo chmod 664 /dev/input/js0; ls -l /dev/input/event2 /dev/input/js0; sudo systemctl start emulationstation'))
sf = s.open_sftp()
for f in sorted(sf.listdir('/tmp')):
    if f.startswith('pvz_frame_') and f.endswith('.ppm.gz'):
        loc = os.path.join(OUT, f); sf.get('/tmp/' + f, loc)
        im = Image.open(io.BytesIO(gzip.open(loc).read())); im.save(loc.replace('.ppm.gz', '.png')); os.remove(loc)
sf.get('/tmp/pvz_run.log.gz', os.path.join(OUT, 'run.log.gz'))
print('frames:', len([x for x in os.listdir(OUT) if x.endswith('.png')]))
s.close()
