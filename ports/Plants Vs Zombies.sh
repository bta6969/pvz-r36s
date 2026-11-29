#!/bin/bash
# Plants vs. Zombies (re-plants-vs-zombies) - launcher de Ports para ArkOS
# Sin PortMaster ni gptokeyb: el juego maneja el control solo (PVZ_NATIVE_PAD=1, mapeo de la R36S incluido).
# La pantalla negra de carga muestra cada paso del arranque (OK/WARN/FAIL y tiempo) en /dev/tty0.
# Si el juego se cierra con error, lo avisa unos segundos antes de volver a EmulationStation.

# El juego va en la carpeta pvz/ al lado de este .sh (p.ej. /roms2/ports/pvz o /roms/ports/pvz)
GAMEDIR="$(cd "$(dirname "$0")" && pwd)/pvz"
LOG="$GAMEDIR/last_run.log"
TTY=/dev/tty0

# --- pantalla de carga -------------------------------------------------------
sudo chmod 666 $TTY 2>/dev/null
sudo setfont -C $TTY /usr/share/consolefonts/Lat15-TerminusBold20x10.psf.gz 2>/dev/null   # 64x24 en 640x480
printf "\033c\033[?25l" > $TTY   # limpiar y ocultar el cursor
T0=$(date +%s%N); TS=$T0
out()  { printf "$@" > $TTY; }
step() { TS=$(date +%s%N); out "  %-44s" "$1"; }
ok()   { out "\033[1;32m%-6s\033[0m \033[0;37m%5d ms\033[0m\n" "${1:-OK}" $(( ($(date +%s%N) - TS) / 1000000 )); }
warn() { out "\033[1;33m%-6s\033[0m \033[0;37m%s\033[0m\n" "WARN" "$1"; }
fail() { out "\033[1;31m%-6s\033[0m \033[0;37m%s\033[0m\n" "FAIL" "$1"; }

out "\n\033[1;32m  PLANTS\033[0m \033[1;37mvs.\033[0m \033[1;35mZOMBIES\033[0m\n"
out "\033[0;37m  ------------------------------------------------------------\033[0m\n\n"

step "Checking gamepad"
if grep -q "js[0-9]" /proc/bus/input/devices 2>/dev/null; then ok; else warn "no gamepad found"; fi

step "Setting CPU and GPU to performance"
for c in /sys/devices/system/cpu/cpu[0-3]/cpufreq; do echo performance | sudo tee $c/scaling_governor >/dev/null; done
for g in /sys/class/devfreq/*/governor; do echo performance | sudo tee $g >/dev/null; done
ok

step "Checking game files"
cd "$GAMEDIR" 2>/dev/null
MISSING=""
[ -f ./re-plants-vs-zombies ] || MISSING="$MISSING re-plants-vs-zombies"
[ -d properties ] || MISSING="$MISSING properties/"
# datos del juego: main.pak de PvZ GOTY o las carpetas ya extraidas
if [ ! -f main.pak ]; then
  for d in images reanim sounds particles; do [ -d "$d" ] || { MISSING="$MISSING main.pak"; break; }; done
fi
if [ -z "$MISSING" ]; then ok; else fail "missing:$MISSING"; fi

step "Reading profiles and saved games"
NUSERS=$(ls savedata/userdata/user*.dat 2>/dev/null | wc -l)
NGAMES=$(ls savedata/userdata/game*.dat 2>/dev/null | wc -l)
ok
out "\033[0;37m      %d profile(s), %d saved level(s)\033[0m\n" $NUSERS $NGAMES

# Copia de las partidas en savebackup/. Si un archivo quedo roto (p.ej. copia o apagado a mitad de
# escritura en la SD), el juego lo resetea: perfil al 1-1 y registro sin CurUser. Aca se detecta antes.
step "Checking saves (backup in savebackup/)"
BK=savebackup
valid() {  # registry.regemu empieza con REGEMU; user*.dat con la version 12 (0c 00 00 00)
  case "$1" in
    registry.regemu) [ "$(head -c 6 "$1" 2>/dev/null)" = REGEMU ] ;;
    */user[0-9]*.dat) [ "$(head -c 4 "$1" 2>/dev/null | od -An -tx1 | tr -d ' \n')" = 0c000000 ] ;;
    *) [ -s "$1" ] ;;
  esac
}
SAVES="registry.regemu $(ls savedata/userdata/*.dat 2>/dev/null)"
BROKEN=""
for f in $SAVES; do valid "$f" || BROKEN="$BROKEN $f"; done
if [ -z "$BROKEN" ]; then
  mkdir -p $BK/savedata/userdata
  for f in $SAVES; do cp -p "$f" "$BK/$f"; done
  ok
else
  FIXED=""
  for f in $BROKEN; do
    if [ -f "$BK/$f" ] && valid "$BK/$f"; then cp -p "$BK/$f" "$f"; FIXED="$FIXED ${f##*/}"; fi
  done
  sync
  if [ -n "$FIXED" ]; then warn "restored:$FIXED"; else warn "damaged, no backup:$BROKEN"; fi
  sleep 3
fi

step "Checking free space for saves"
FREE=$(df -Pm "$GAMEDIR" | awk 'NR==2{print $4}')
if [ "${FREE:-0}" -ge 50 ]; then ok; else warn "only ${FREE} MB free"; fi

export SDL_VIDEODRIVER=KMSDRM
export SDL_AUDIODRIVER=alsa
export PVZ_NATIVE_PAD=1
export PVZ_SOFT_CURSOR=1

step "Starting game engine"
./re-plants-vs-zombies > "$LOG" 2>&1 &
GAME=$!
ok

# progreso del motor hasta que abre la ventana (ahi la pantalla pasa al juego)
STAGES=("MY_CODE_INIT_BASE: SexyAppBase::Init START|Initializing engine"
        "created window|Opening display (KMS/DRM)"
        "GLInterface::Init called|Starting graphics (OpenGL ES 2)")
for s in "${STAGES[@]}"; do
  step "${s#*|}"
  for i in $(seq 1 100); do
    grep -q "${s%%|*}" "$LOG" 2>/dev/null && break
    kill -0 $GAME 2>/dev/null || break
    sleep 0.05
  done
  if grep -q "${s%%|*}" "$LOG" 2>/dev/null; then ok; else break; fi
done
out "\n\033[1;37m  Loading Plants vs. Zombies...\033[0m  \033[0;37m(%d ms)\033[0m\n" $(( ($(date +%s%N) - T0) / 1000000 ))

wait $GAME
CODE=$?
sync   # que las partidas queden escritas en la SD (exFAT) antes de volver a EmulationStation

sudo systemctl restart oga_events &

# 0 = salida normal (Select+Start o salir del menu); 137/143 = cerrado desde afuera
if [ $CODE -ne 0 ] && [ $CODE -ne 137 ] && [ $CODE -ne 143 ]; then
  printf "\033c" > $TTY
  out "\n\033[1;31m  The game closed with an error (code %d).\033[0m\n\n" $CODE
  out "\033[0;37m  Last lines of %s:\033[0m\n\n" "$LOG"
  tail -n 8 "$LOG" | cut -c1-60 | sed 's/^/  /' > $TTY
  sleep 6
fi
printf "\033c\033[?25h" > $TTY
