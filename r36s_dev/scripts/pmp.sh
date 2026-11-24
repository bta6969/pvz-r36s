#!/bin/sh
# pmp.sh <segundos_espera> <muestras>: espera, y toma N backtraces del hilo principal del juego con gdb
sleep $1
P=$(pgrep -f "^./re-plants-vs-zombies" | head -1)
for i in $(seq 1 $2); do
  gdb -q -batch -p $P -ex "thread 1" -ex bt 2>/dev/null | grep -E "^#" | head -14 | sed 's/0x[0-9a-f]* in //' | awk '{print $2}' | tr '\n' ' '
  echo
  sleep 0.3
done
