"""Sube los arreglos de PakInterface a la R36S, fija governors en performance y recompila."""
import io, sys as _s; _s.stdout = io.TextIOWrapper(_s.stdout.buffer, encoding="utf-8", errors="replace")
import paramiko, sys, os
from console import connect

LOCAL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
REMOTE = "/home/ark/Plants Vs Zombies"
FILES = sys.argv[1:] or ["SexyAppFramework/platform/pc/graphics/GLInterfaceModern.cpp"]

ssh = connect(timeout=30)

def run(cmd, timeout=1800):
    _, out, _ = ssh.exec_command(cmd + ' 2>&1', timeout=timeout)
    return out.read().decode('latin1')

sftp = ssh.open_sftp()
for f in FILES:
    sftp.put(f"{LOCAL}/{f}", f"{REMOTE}/{f}")
    print("subido", f)
sftp.close()

print(run("sudo sh -c 'for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do echo performance > $c/scaling_governor; done; "
          "for g in /sys/class/devfreq/*/governor; do echo performance > $g; done'; "
          "cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor /sys/class/devfreq/*/governor; df -h / | tail -1"))
out = run(f'cd "{REMOTE}/build" && make -j2 && cp re-plants-vs-zombies /roms2/ports/pvz/ && echo "copiado a /roms2/ports/pvz"')
print(out[-3000:])
ssh.close()
sys.exit(0 if 'Error' not in out else 1)
