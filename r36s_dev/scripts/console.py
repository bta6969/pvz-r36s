"""Conexion SSH a la consola. Los datos NO van en los scripts:
- variables de entorno R36S_HOST, R36S_USER (por defecto ark), R36S_PASS, o
- archivo r36s_dev/console.local (no se sube a git), una linea por dato:
      host=192.168.x.x
      user=ark
      pass=...
      ports=/roms2/ports/PROJECTS   (opcional: carpeta del .sh y de pvz/, por defecto /roms2/ports)
En ArkOS `sudo` no pide contraseña, asi que los comandos remotos usan `sudo` directo."""
import os, paramiko

def _local():
    cfg = {}
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'console.local')
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            if '=' in line and not line.lstrip().startswith('#'):
                k, v = line.split('=', 1); cfg[k.strip()] = v.strip()
    return cfg

# carpeta de Ports donde estan "Plants Vs Zombies.sh" y pvz/ (env R36S_PORTS o ports= en console.local)
PORTS = os.environ.get('R36S_PORTS', _local().get('ports', '/roms2/ports')).rstrip('/')

def settings():
    cfg = _local()
    host = os.environ.get('R36S_HOST', cfg.get('host'))
    user = os.environ.get('R36S_USER', cfg.get('user', 'ark'))
    pw = os.environ.get('R36S_PASS', cfg.get('pass'))
    if not host or pw is None:
        raise SystemExit('Falta la consola: crear r36s_dev/console.local (host=..., pass=...) o exportar R36S_HOST/R36S_PASS')
    return host, user, pw

def connect(timeout=30, **kw):
    host, user, pw = settings()
    s = paramiko.SSHClient(); s.set_missing_host_key_policy(paramiko.AutoAddPolicy())
    s.connect(host, username=user, password=pw, timeout=timeout, **kw)
    return s
