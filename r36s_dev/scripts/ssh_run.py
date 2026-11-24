"""Corre un comando en la consola y muestra la salida. Uso: ssh_run.py "<comando>" [timeout_s]"""
import paramiko, sys, io
from console import connect
sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
s = connect(timeout=30, banner_timeout=60)
_, o, e = s.exec_command(sys.argv[1], timeout=int(sys.argv[2]) if len(sys.argv) > 2 else 120)
print(o.read().decode('utf-8', 'replace'), e.read().decode('utf-8', 'replace'))
s.close()
