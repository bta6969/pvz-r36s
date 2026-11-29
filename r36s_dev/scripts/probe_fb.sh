#!/bin/bash
# Prueba del lanzador: captura /dev/fb0 durante el arranque (pantalla de carga en tty0).
sudo systemctl stop emulationstation; sleep 2
rm -f /tmp/fb_*.raw
( for i in $(seq -w 1 30); do sudo cat /dev/fb0 > /tmp/fb_$i.raw; sleep 0.1; done ) &
( sleep ${1:-12}; pkill -x re-plants-vs-zo ) &
START=$(date +%s%N)
bash "${PVZ_PORTS:-/roms2/ports}/Plants Vs Zombies.sh" > /tmp/launcher_out.txt 2>&1
echo "launcher exit after $(( ($(date +%s%N)-START)/1000000 )) ms"
wait
sudo systemctl start emulationstation
ls /tmp/fb_*.raw | wc -l
