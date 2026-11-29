#!/bin/bash
# corre el lanzador $1 veces (20 s cada una) y muestra como termino el juego
L="${2:-${PVZ_PORTS:-/roms2/ports}/Plants Vs Zombies.sh}"
sudo systemctl stop emulationstation 2>/dev/null; sleep 2
for n in $(seq 1 $1); do
  ( sleep 20; pkill -x re-plants-vs-zo ) & K=$!
  [ -n "$FB" ] && ( for i in $(seq 1 30); do sudo cat /dev/fb0 > /tmp/fbx.raw; sleep 0.1; done ) &
  S=$(date +%s); ulimit -c unlimited; bash "$L" > /tmp/lo.txt 2>&1; E=$(( $(date +%s)-S ))
  kill $K 2>/dev/null; wait $K 2>/dev/null
  echo "run $n: ${E}s $(grep -o 'Segmentation fault\|Killed\|Terminated' /tmp/lo.txt | head -1) last: $(grep MY_CODE "$(dirname "$L")/pvz/last_run.log" | tail -1 | cut -c1-70) resload: $(grep -o 'Resource Loading Time: [0-9]*' "$(dirname "$L")/pvz/last_run.log")"
done
sudo systemctl start emulationstation 2>/dev/null
