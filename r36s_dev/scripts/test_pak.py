"""Prueba una version de main.pak en la consola, como una instalacion nueva (solo main.pak + properties/).
Carpeta aparte /home/ark/pvz_paktest: el ejecutable del build (enlace), copia de partidas/registro, sin
carpetas extraidas. Corre PVZ_TEST_MODES y baja capturas a frames/pak_<tag>.
Uso: test_pak.py <carpeta con main.pak y properties> <tag> [modos] [segundos]"""
import sys, os, io, tarfile, gzip
from console import connect
from PIL import Image
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
SRC, TAG = sys.argv[1], sys.argv[2]
MODES = sys.argv[3] if len(sys.argv) > 3 else '0,1,16,51,61,-1'
SECS = int(sys.argv[4]) if len(sys.argv) > 4 else 150
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'frames', 'pak_' + TAG); os.makedirs(OUT, exist_ok=True)
T = '/home/ark/pvz_paktest'
B = '"/home/ark/Plants Vs Zombies/build"'
tmp = os.path.join(os.environ.get('TEMP', '/tmp'), 'pvz_pak_upload.tar')
with tarfile.open(tmp, 'w') as tf:
    tf.add(os.path.join(SRC, 'main.pak'), 'main.pak')
    tf.add(os.path.join(SRC, 'properties'), 'properties')
s = connect(timeout=30)
def run(c, t=600):
    _, o, _ = s.exec_command(c + ' 2>&1', timeout=t); return o.read().decode('utf-8', 'replace')
sf = s.open_sftp()
run(f'rm -rf {T}; mkdir -p {T}')
sf.put(tmp, T + '/up.tar'); os.remove(tmp)
print(run(f'cd {T} && tar xf up.tar && rm up.tar && ln -s {B}/re-plants-vs-zombies . && cp -r /roms2/ports/pvz/savedata /roms2/ports/pvz/registry.regemu . && ls'))
try:
    run('sudo systemctl stop emulationstation; pkill -9 -x re-plants-vs-zo; sleep 2; rm -f /tmp/pvz_frame_*')
    print(run(f'cd {T} && S=$(date +%s); SDL_VIDEODRIVER=KMSDRM SDL_AUDIODRIVER=alsa PVZ_SOFT_CURSOR=1 PVZ_NATIVE_PAD=1 '
              f'PVZ_TEST_MODES={MODES} PVZ_TEST_TICKS=900 PVZ_DUMP_MS=4000 PVZ_DUMP_MAX=40 '
              f'timeout {SECS} ./re-plants-vs-zombies > run.log 2>&1; echo "exit=$? en $(( $(date +%s)-S ))s"; '
              'grep -a -E "MY_CODE_TEST: (modo|FIN|perfil)|MY_CODE_ASSERT|Segmentation|[Ff]ailed|ERROR|error" run.log | grep -v -E "ups_|FLUSH" | head -30; '
              'gzip -f /tmp/pvz_frame_*.ppm; gzip -c run.log > /tmp/pvz_run.log.gz', SECS + 60))
finally:
    run('sudo systemctl start emulationstation')
for f in sorted(sf.listdir('/tmp')):
    if f.startswith('pvz_frame_') and f.endswith('.ppm.gz'):
        loc = os.path.join(OUT, f); sf.get('/tmp/' + f, loc)
        Image.open(io.BytesIO(gzip.open(loc).read())).save(loc.replace('.ppm.gz', '.png')); os.remove(loc)
sf.get('/tmp/pvz_run.log.gz', os.path.join(OUT, 'run.log.gz'))
run(f'rm -rf {T} /tmp/pvz_frame_*')
print('frames:', len([x for x in os.listdir(OUT) if x.endswith('.png')]))
s.close()
