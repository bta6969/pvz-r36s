# R36S (ArkOS) - estado del port

Consola: los scripts leen IP/usuario/clave de `r36s_dev/console.local` (no se sube; ver `scripts/console.py`) o de `R36S_HOST`/`R36S_USER`/`R36S_PASS`.
Carpeta de Ports (donde estan el `.sh` y `pvz/`): `ports=` en `console.local` o `R36S_PORTS` (por defecto `/roms2/ports`; en mi consola `/roms2/ports/PROJECTS`). Juego compilado en `/home/ark/Plants Vs Zombies/build`.
Instalado en `/roms2/ports`: `Plants Vs Zombies.sh` + carpeta `pvz/` (ejecutable, datos, partidas, `registry.regemu`, log `last_run.log`). En el proyecto: `ports/`. Fuente y build de desarrollo: `/home/ark/Plants Vs Zombies` (`push_make.py` compila y copia el ejecutable a `/roms2/ports/pvz`).

## Controles (gptokeyb, archivo `build/pvz.gptk`)
| Boton | Accion |
|---|---|
| Stick izquierdo | mover cursor (en modo Pad: casillas) |
| Stick derecho | scroll (pantalla de logros); tambien baja/sube dejando el cursor contra el borde |
| D-pad | mover cursor fino (acelera si se mantiene); en modo Pad: casillas en partida, cursor en menus |
| A / R1 | clic (R1 = poner plantas en ambos modos; en modo Pad, en el tablero, R1 hace lo mismo que A) |
| X | en partida (ambos modos): agarrar / soltar la pala. No esta en `pvz.gptk`: lo maneja el juego (`GamepadBoard_CursorShovel` / `GamepadBoard_Button`) |
| L1 | clic derecho (suelta la semilla/pala de la mano) |
| B / Start / Select | ESC: sale del juego en la pantalla de titulo; abre/cierra el menu en partida; cancela dialogos |
| R3 | alternar modo Cursor / modo Pad (solo R3; lo lee el juego, se guarda en el registro) |
| Y | pausa; con Dave hablando avanza el dialogo |
| Select + Start | cerrar el juego (hotkey de PortMaster) |

## Que se arreglo
- **Pantalla negra**: el binario enlazaba `libGL.so.1` (Mesa de escritorio), que intercepta las llamadas gl* -> todo era no-op.
  Ahora enlaza `GLESv2`/`EGL` (Mali). Ademas `PreDraw()` hacia `glClear` en cada blit/FillRect/Redraw y
  la proyeccion ortho estaba mal; se rehizo igual que la referencia `platform/switch`.
- Texturas ARGB -> RGBA (swap R/B), RGBA4444, `GL_BLEND`, indice de `GfxAddVertices`.
- 800x600 logico escalado a 640x480 (`GameConstants.h` original).
- `LOW_MEMORY` en aarch64: primer cuadro en ~0.6 s (antes ~55 s de negro).
- Mouse: `GLInterface::Init` devolvia 0 -> `mScreenBounds` nunca se seteaba (todo el mouse caia en 0,0).
- Cursor por software (`PVZ_SOFT_CURSOR`) con posicion propia (KMSDRM no tiene cursor ni WarpMouse).
  Dibujo: flecha blanca con borde negro, agrandada x1.5 (`aSize` en `GLInterfaceModern.cpp`).
- Modo Cursor: sin recuadro amarillo (pedido del usuario). El cursor libre de modo Pad (antes R2, `CursorPlantCellDraw`)
  quedo sin boton: R2 ahora cambia de semilla y L3/R3 alternan Cursor/Pad.
- Crash en "Restart Level" (arreglado): con `LOW_MEMORY` cada Widget/CutScene libera sus grupos de recursos al
  destruirse; al reiniciar, el tablero nuevo se crea antes de borrar el viejo y el viejo liberaba el fondo en uso
  (segfault en `Board::DrawBackdrop`). Ahora hay contador de usos por grupo (`TodReleaseResources` en
  `Sexy.TodLib/TodCommon.cpp`, con mutex porque el hilo de carga tambien llama a `TodLoadResources`).
  Prueba automatica: `PVZ_TEST_RESTART=1` (elige plantas al azar y reinicia 2 veces, `LawnApp.cpp`).
  `run_gptk_test.py`: `PVZ_CORE=1` deja `core` en build/ si se cae; `PVZ_GDB=1` corre bajo gdb (muy lento).
- Bug "Recharging" para siempre (arreglado): el modo Pad usaba `Board::ClearCursor()` al cambiar de semilla/pala, que no
  reactiva el paquete que estaba en la mano (quedaba `mActive=0, mRefreshing=0, 0/0`). Ahora usa
  `RefreshSeedPacketFromCursor()` como el juego original. Partidas ya guardadas con el bug se reparan al cargar
  (`Lawn/System/SaveGame.cpp`, solo Aventura sin cinta: paquete apagado sin recarga y no en la mano -> `Activate()`).
- Estilo de los recuadros amarillos (`GamepadFrame`/`GamepadDashLine` en `Lawn/Board.cpp`): grosor +2 px y cada lado
  cortado con un hueco en el medio (1/3 del lado), asi quedan marcadas las esquinas.
- Foco: el tablero recupera el foco si quedo en NULL; teclas van al dialogo modal si no hay foco.
- Usuario nuevo con nombre "Player" pre-cargado (no hay teclado).
- Audio: SDL-Mixer-X decodificaba los .ogg con el lock de audio tomado -> underruns. Ahora solo MIDI toma el lock.
- Mapeo del control: se usa el de PortMaster/ArkOS (el `/home/ark/gamecontrollerdb.txt` viejo estaba mal).

## Menu de opciones
Se quitaron "Full Screen" y "3D Acceleration" (no aplican en la consola). Ahora:
- Barras Music / Sound FX / **Cursor** o **Grid**: sensibilidad (0.25x a 2.5x). Es la misma barra pero guarda un valor por modo:
  en modo cursor = velocidad del cursor (D-pad y stick); en modo Pad = velocidad del cuadro amarillo al mantener.
- **Mouse Accel** (casilla): el D-pad acelera el cursor si se mantiene apretado. Por defecto prendido.
- (2026-11-12) Botones de piedra en las posiciones originales: Almanac 241, Restart 284, Main Menu 327 (zen/arbol: Almanac +43). Boton **Mode: Cursor/Pad** solo cuando View Almanac no se muestra (menu principal, o en partida antes de desbloquear el Almanac), en la fila 241 (+10 desde el menu). Por control: solo R3 (L3 ya no).
  Jugando, el modo cambia solo (ver abajo) y el menu muestra siempre el modo activo (boton, etiqueta Cursor/Grid y barra).
- Botones de piedra: Restart Level (y=284) y Main Menu/Credits (y=327) siempre en su lugar original, ancho completo. Mode va en y=241; si Almanac tambien se ve y hay Restart, comparten esa fila en 2 columnas; sin Restart, Almanac baja a 284 como en el original.
  Si el texto no entra en la columna se usa la fuente de 15.
- Registro (`build/registry.regemu`): `CursorSpeed`, `GridSpeed` (x100), `MouseAccel`, `GamepadMode` (0/1).
- Codigo: `Lawn/Widget/NewOptionsDialog.cpp`, ajustes en `SexyAppFramework/platform/pc/Input.cpp` (`Sexy::Get/Set...`).

Modo por defecto: Cursor (se probo una alternancia automatica Pad/Cursor y se descarto a pedido del usuario).

### Modo Pad (estilo consola, solo en partida)
**Tablero** (partida, y en la intro solo con Dave hablando / tutorial de la pala; sin dialogos ni pausa):
| Boton | Accion |
|---|---|
| D-pad / stick izquierdo | mover el cuadro amarillo por las casillas (mantener = repetir); arriba desde la primera fila entra a la barra de semillas (izq/der elige paquete, abajo vuelve al pasto) |
| L2 / R2 | semilla anterior / siguiente (en el jardin zen: herramientas) |
| R1 | igual que A (poner plantas) |
| A | en la barra: tomar el paquete y volver al pasto. En el pasto: juntar sol/moneda que toque la casilla; si no, clic en la casilla (plantar, cavar, avanzar a Dave) |
| X | agarrar / soltar la pala |
| B / Start | menu (ESC) |

**Menus y dialogos:** aunque el modo Pad este activo, fuera del tablero (menus, pausa, dialogos) se usa el cursor
como en modo Cursor (pedido del usuario). La navegacion por botones de abajo sigue en el codigo pero apagada;
se prende con la variable de entorno `PVZ_MENU_NAV=1` (`SexyAppFramework/platform/pc/Input.cpp`).

Navegacion por botones (`Lawn/System/GamepadNav.cpp`, solo con `PVZ_MENU_NAV=1`): el D-pad salta al elemento mas cercano en esa direccion
(botones, casillas, barras, paquetes del selector de semillas, almanaque, tienda, Back/More de logros) y lo marca
con un recuadro amarillo; A hace clic (gptokeyb clickea donde quedo el cursor virtual). Reglas del salto:
el destino tiene que pasar el borde del actual, dentro de un cono de 45 grados, y gana lo que esta en la misma fila/columna.
En una barra, izquierda/derecha cambian el valor. Al abrir un dialogo el foco va al boton seguro
(Continue en "Continue Game?", No en Si/No, si no el unico boton, o el primero en orden de lectura).
En logros, si no hay nada arriba/abajo el D-pad desplaza la lista. El stick izquierdo mueve el cursor libre.

Codigo tablero: final de `Lawn/Board.cpp` (`GamepadBoard_*`). Mientras el tablero esta activo se ignoran los
clics/movimientos de mouse de gptokeyb. Prueba: `PVZ_GAMEPAD_MODE=1` fuerza el modo; `PVZ_PROFILE=1` loguea
botones, casillas y los destinos de la navegacion (`MY_CODE_NAV`).

## Perfil
- Usuario: `@bta6969` (las fuentes tienen '@'). `scripts/edit_profile.py <nombre> [Valor=entero ...]` renombra el
  usuario "Player", setea `CurUser`, `MouseAccel=1` y valores enteros del registro (con `.bak`). Solo con el juego cerrado
  (al salir reescribe el registro).
- Backup de partida + registro: `/home/ark/pvz_save_backup_20261105.tgz`.

## Optimizacion (2026-11-05)
- `fcaseopen.c`: cache de listados de directorio. Cada fopen fallido hacia readdir() de todo el directorio
  (reanim/ ~2000 archivos) -> ~10 ms por imagen. Carga de imagenes: 10.3 s -> 0.7 s.
- GL: batcher (se juntan los quads con mismo estado en un solo glDrawArrays) + texturas NPOT de una pieza
  (antes potencias de 2 partidas en piezas de 64-256 px). Logros: 930 -> 56 draws/cuadro, 9 fps -> fluido.
  Ancho de textura multiplo de 4 (si no, los formatos de 16 bits se suben corridos: lineas diagonales).
- LOW_MEMORY: la pantalla del selector y DelayLoad_Zombatar se precargan en la barra del titulo
  ("Click to Start": 4.2 s -> 0.16 s).
- Logros recorta lo que esta fuera de pantalla; scroll con stick derecho / borde.
- Diagnostico: `PVZ_PROFILE=1` (cuadros lentos, draws, tiempos de carga), `PVZ_POW2=1`, `PVZ_NOBATCH=1` (A/B).

## Herramientas de prueba (scripts/)
- `deploy_files.py <rutas>`: sube archivos y compila (`make -j2`).
- `push_build.py <rutas relativas>`: sube y compila (`make -j4`), muestra solo errores.
- `compare_src.py [--push]`: diferencias de codigo PC vs consola.
- `run_scenario.py`: corre el juego + inyector uinput (`tests_c/inject.c`) y baja cuadros a `frames/<tag>/`.
- `run_gptk_test.py`: igual pero con gptokeyb + clon del gamepad (`tests_c/padclone.c`, `axis ry <val> <ms>` para el stick derecho).
- `run_gdb_loop.py`: corre el juego N veces bajo gdb para cazar crashes.
- Variables de debug del juego: `PVZ_DUMP_MS=<ms>` (volcar cuadros a /tmp), `PVZ_GLDEBUG=1`, `PVZ_GLVERBOSE=1`.

## Usuarios nuevos
- `NewUserDialog` propone el primer nombre libre: `Player`, `Player1`, `Player2`... (busca en `ProfileMgr::GetProfileMap()`, sin distinguir mayusculas).
- Zombatar: no implementado en upstream ni en el fork `re-plants-vs-zombies-main` (case vacio en `GameSelector::ButtonDepress`). Muestra cartel "Not available at the moment :(". Recursos `DelayLoad_Zombatar` si estan.
- Launcher muestra "Loading Plants vs. Zombies..." (todo texto visible en ingles).
- Prueba: `PVZ_TEST_UI=1` pasa el titulo, abre el cartel Zombatar y crea usuario (Player, luego propone Player1). Modifica la partida: hacer backup antes (`pvz_save_backup_20261109.tgz`).

`scripts/push_make.py <archivos>`: sube fuentes y corre make en la consola.

## Codes y Cheat Codes (pantalla Help del menu)
- (2026-11-13) Separados: boton "Codes" (12,16) = Mustache, Trickedout, Future, Pinata, Dance, Daisies, Sukhbir; boton "Cheat Codes" (12,46, `AwardScreen::mCheatsButton`) = Unlimited Sun, Instant Recharge, Free Planting, Invincible Plants. Mismo `CheatCodesDialog(theApp, theGameCheats)`, `ShowCheatCodesDialog(app, bool)`.
- (2026-11-13) Mas Cheat Codes (`scripts/patch_morecheats.py`): One-Hit Kills (`Zombie::TakeDamage` -> 1000000; no en I, Zombie ni a hipnotizados), Auto Collect (`Coin::Update`, sol/monedas con edad > 20), Free Shop (`StoreScreen::GetItemCost` -> 0). Globals `gCheatOneHitKills/AutoCollect/FreeShop` en Board.cpp. Cheat Codes = 1 columna, `NumRows()` filas.
- Menu de pausa (`NewOptionsDialog`, solo `!mFromGameSelector`): `mCodesButton` (0,30,150,46) y `mCheatsButton` (273,30,150,46), esquinas de arriba a los lados de la calavera. Prueba: `PVZ_TEST_PAUSEMENU=1 PVZ_TEST_PAUSECHEATS=1` (clic real en Cheat Codes).
- (2026-11-13) `scripts/patch_morecheats2.py`: Plant Anywhere (envoltorio con guarda de recursion al inicio de `Board::CanPlantAt`: convierte NOT_ON_WATER / ONLY_IN_POOL / NEEDS_POT / NOT_ON_GRAVE / NOT_ON_CRATER / NEEDS_GROUND / ONLY_ON_GROUND en OK si la capa de la celda esta libre) y Freeze Zombies (`Zombie::Update`: `HitIceTrap` y mantiene `mIceTrapCounter`, solo con `mPosX < 720`). Globals extern declarados en cada .cpp (no en Board.h) para no recompilar todo. Cheat Codes con filas de 30 px. Botones de pausa ahora `NewLawnButton` con `SeedChooser_Button2` (estilo Help), en (20,45) y (292,45). Prueba: `PVZ_TEST_GAMECHEATS=2`.
- (2026-11-13) `scripts/patch_premul_menu.py`:
  - Render: los zombies congelados/hipnotizados dibujan cada pieza 2 veces (normal + aditivo); alternar el blend cortaba el lote del batcher (~1050 draws/cuadro con 25 congelados, fps prom 32, min 6). Ahora normal y aditivo comparten lote: blend premultiplicado (ONE, 1-SRC_ALPHA), shader `Premul` multiplica rgb por alfa y el vertice aditivo (`position.z = 1`) deja alfa 0. Resultado: ~130 draws, fps prom 63, min 35, imagen identica. `PVZ_NOPREMUL=1` vuelve al modo viejo (A/B). Prueba: `PVZ_TEST_GAMECHEATS=3 PVZ_PROFILE=1` (25 zombies congelados, x1).
  - Pausa: Codes / Cheat Codes abajo a la izquierda de la pantalla (hijos del dialogo fuera de su rectangulo; `mClip = false` en pausa). Cheat Codes desde pausa = trucos de nivel (sin Free Shop, que es el ultimo del enum); Help muestra los 9.
- (2026-11-13) `scripts/patch_multiplants.py`: Multi Plants (`gCheatMultiPlants`, reusa el bucle del minijuego Column en `Board::MouseDownWithPlant`; mejoras/Cattail reemplazan la base en cada fila). Plant Anywhere ahora deja plantar encima de otras plantas (solo respeta Challenge::CanPlantAt, Grave Buster, Coffee Bean, mejoras sin base y filas inexistentes: `theGridY >= (StageHas6Rows() ? 6 : 5)`, ojo que la fila 6 del dia es GRIDSQUARE_DIRT). Casillas en 2 columnas (casilla + nombre, bloque centrado por el nombre mas largo). Help: "Credits for @bta6969 ;)" abajo a la derecha (AwardScreen::Draw).
- (2026-11-18) `scripts/patch_morecheats3.py`: 7 Cheat Codes mas. Fast Plants (`Plant::UpdateShooter` mLaunchCounter /3 con minimo 51 para no saltear el 2do tiro de Repeater/Cattail en ==25/==50; productoras /3). Sun Rain (`UpdateSunSpawning`: countdown <=60, tambien de noche). Money Rain (`Zombie::DropLoot`: moneda de oro extra). Infinite Mowers (`LawnMower::Die`: vuelve a entrar como las de repuesto, solo SCENE_PLAYING). No Zombie Waves (`UpdateZombieSpawning` sale antes de oleadas/tumbas). Slow Motion (`gSlowMo` del juego original). Show Hitboxes (`DrawDebugObjectRects` del modo debug). Orden: izquierda plantas/sol (9 con Auto Collect), derecha zombies/varios, Free Shop ultimo (solo Help). Con >6 filas `RowStep` 32. Help 599x524. Pruebas: `PVZ_TEST_GAMECHEATS=4` (sin sol infinito, 9 zombies + uno pegado a la casa: sol 0->1550 en ~40 s, dinero +$550, podadoras 5 al final) y `=5` (0 zombies, ola 0/10 tras 6000 ticks). Backup: `pvz_save_pre_more3.tgz`.
- (2026-11-18) Cierre al tocar Continue: la partida guarda la clase `Music` entera (`SyncBytes(sizeof(Music))`). Si en esa sesion el audio no abrio (`Failed to initialize SDL mixer`, p.ej. otro proceso con `hw:0,0`: `aplay -l` muestra `Subdevices: 0/1`), `mMusicDisabled = true` y el mapa de canciones esta vacio; al cargar, el archivo pisaba `mMusicDisabled = false` y `GameMusicPause(false)` -> `PlayFromOffset` hacia `Mix_HaltMusicStream` con `end()` -> SIGSEGV (y Continue ya habia borrado el .dat). Arreglo: `LawnLoadGame` conserva `mMusicDisabled` y, si no hay musica, `StopAllMusic()`; `PlayFromOffset`/`GetMusicHandle`/`GameMusicPause` toleran canciones no cargadas (log `MY_CODE_MUSIC`). La causa del audio ocupado fue un juego de prueba colgado 1 h 30 (timeout sin -k): `run_gptk_test.py`/`run_scenario.py` ahora hacen `pkill -9 -f ./re-plants-vs-zombies` antes y `timeout -k 5`. Prueba: `PVZ_TEST_MODES=17,0 PVZ_TEST_CONTINUE=1` (toca Continue, id 0, en DIALOG_CONTINUE). `scripts/ssh_run.py "<cmd>"` para comandos sueltos.
- (2026-11-18) Codes / Cheat Codes: nombre centrado con su casilla (`TodDrawString` en `aY + 15`, antes `aY + 24` quedaba ~9 px abajo).
- Unlimited Sun da el logro "Sunny Days" (8000 de sol) al jugar.
- push_make.py usa `make -j2`: con -j4 un rebuild grande (Board.h) llena RAM+swap y sshd deja de responder varios minutos.
- Trucos (globales en Board.cpp, duran la sesion): Unlimited Sun = sol fijo 9990 en `Board::UpdateGame`; Instant Recharge = `SeedPacket::Update`; Free Planting = `mEasyPlantingCheat` del juego (gratis, mejoras sin base); Invincible Plants = `Board::PlantsInvincible()` (no en I, Zombie): sin dano por mordida ni proyectiles, sin aplastar (`Plant::Squish`), sin Jack-in-the-box ni zombie jalapeno. Bungee si se las lleva.
- `PVZ_TEST_CHEATUI=2` prueba el dialogo de trucos; `PVZ_TEST_GAMECHEATS=1` (con PVZ_TEST_MODES) activa trucos + x3 y planta 5 lanzaguisantes.

### Historia: Cheat Codes
- `AwardScreen` en modo `AWARD_HELP_ZOMBIENOTE`: el boton chico `mMenuButton` (oculto en Help en el original) se muestra arriba a la izquierda (12,16) con texto "Cheat Codes" y llama `ShowCheatCodesDialog()` (`NewOptionsDialog.cpp/.h`). Abre `CheatCodesDialog` (id `DIALOG_CHEAT_CODES`). Ya no esta en Options.
- Codigo bloqueado (Pinata/Dance/Daisies): buzzer + cartel "<Nombre> is locked" con la altura pedida del Tree of Wisdom (1000/500/100) y la actual.
- Casillas: Mustache, Trickedout, Future, Pinata, Dance, Daisies, Sukhbir. Mismo efecto/sonido que tipear el codigo en `GameSelector::KeyDown`.
- Pinata/Dance/Daisies respetan las condiciones originales (arbol de la sabiduria >= 1000/500/100 pies); si no se cumplen, etiqueta gris y buzzer.
- No se guardan (igual que el original): duran hasta cerrar el juego.

## Perfiles importados de PC
- `import_profiles.py <userdata PC>`: agrega perfiles nuevos (ids libres) sin tocar los existentes; backup `pvz_save_backup_<fecha>_preimport.tgz`.
- `users.dat` v14 y `userN.dat` v12 son compatibles con la version PC GOTY (PottedPlant 88 bytes igual en aarch64). Los 28 bytes extra del final del archivo PC se ignoran.
- Partidas en curso `gameN_M.dat` NO se pueden pasar: volcado binario con fecha de compilacion en el header.

## Prueba de modos (`PVZ_TEST_MODES`)
- `PVZ_TEST_MODES=16,17,-1,-2` (GameMode, -1 nota zombies, -2 creditos), `PVZ_TEST_PROFILE=<nombre>`, `PVZ_TEST_CHEATS=1`, `PVZ_TEST_TICKS=2500`.
- Elige semillas al azar a los 750 ticks (antes la barra de semillas todavia no bajo y queda fuera de pantalla: artefacto de la prueba, no bug).
- En el jardin zen riega plantas con clicks sinteticos. Loguea `ups_min/ups_prom` y `fps_min/fps_prom` por modo.

## Bugs encontrados con el barrido de modos (2026-11-09)
- Seeing Stars / Art Challenge: `GetArtChallengeSeed` asertaba con `ART_CHALLEGE_SIZE_X` (8) pero los arrays son `[6][9]`: cerraba el juego al dibujar. Assert corregido a `MAX_GRID_SIZE_X`.
- Vasebreaker 6: el dato pedia 44 jarrones en 35 casillas y abortaba en `TodPickFromWeightedGridArray`. Reducido a 35 (6/2/3/2/3 plantas, 5/4/5/5 zombies). `ScaryPotterPlacePot` corta si no quedan casillas.
- El build define `_DEBUG` (CMakeLists) => `TOD_ASSERT` activos. Ahora `TodAssertFailed` loguea `MY_CODE_ASSERT` y sigue (como el original en release). `PVZ_STRICT_ASSERT=1` = cierra (para pruebas).
- Lag del jardin zen: `localtime()` por maceta y cuadro hacia `stat(/etc/localtime)` sin `TZ`. `main.cpp` fija `TZ=:/etc/localtime`. Zen 45 -> 56 FPS.
- Resultado: survival 1-15, minijuegos 16-49, tree of wisdom, vasebreaker 51-60, I Zombie 61-70, zen (riego verificado), nota zombies y creditos: sin cierres. FPS promedio ~70 (I, Zombie ~50-57; zen 56).
- Muestreo de pila: `r36s_dev/scripts/pmp.sh <espera> <muestras>` (gdb, como root).
- `PVZ_TEST_CHEATUI=1`: abre Help > Cheat Codes y clica casillas reales. `PVZ_DUMP_MAX` = tope de capturas (60).

## Textos sin traducir (claves sin corchetes)
- `TodStringTranslate` solo traduce `[CLAVE]`. Sin corchetes muestra la clave cruda. Corregidos: `SEED_CHOOSER_PUFFSHROOM_WARNING` y `SEED_CHOOSER_SEEING_STARS_WARNING` (SeedChooserScreen.cpp), `ADVICE_WRONG_ART_TYPE` y `FREE_PLANTING_CHEAT` (Board.cpp). Bug del codigo base, no del port.
- `PVZ_TEST_REPICK=1`: aventura 2-1 primera vez (en memoria) + Let's Rock sin puff-shroom; loguea el texto del aviso. Restaurar la partida despues.

## Boton de velocidad (x1/x1.5/x2/x3, como PvZ2)
- `Board::mSpeedButton` (GameButton de piedra) a la izquierda de Menu (606,-10). Si la pala pasa x=604 (9-10 casillas, slot machine, squirrel) va debajo de Menu (721,26). Solo visible en `SCENE_PLAYING` con Menu visible; no existe en Zen/Tree/Upsell.
- Clic: x1 -> x1.5 -> x2 -> x3 -> x1. `gGameSpeed` (global en Board.cpp) va en medios (2, 3, 4, 6); se mantiene entre niveles, no entre sesiones.
- `LawnApp::UpdateFrames` hace `gGameSpeed/2` updates por cuadro (x1.5 acumula medios: 1 y 2 alternados) solo jugando, sin pausa ni dialogos. El cursor no se acelera (se mueve por SDL_GetTicks).
- Medido: x1 95, x1.5 139, x2 180-190, x3 277-299 updates/s.
- `PVZ_TEST_SPEED=1` (con PVZ_TEST_MODES): mide y clica el boton. Script: `scripts/patch_speed.py`.

## Cuadro del Pad en piscina
- `GamepadCellRect` (Board.cpp): en `StageHasPool()` (piscina y niebla) usa los bordes visuales del fondo {86,174,262,353,445,523,600} en vez de la grilla logica (85 px desde 80), que queda hasta 22 px arriba del dibujo. El centro de cada fila visual cae en su fila logica, asi que el clic del Pad planta en la misma casilla.
- `PVZ_TEST_PADGRID=1` (con PVZ_TEST_MODES y PVZ_TEST_PAUSEMENU): pone modo Pad y dibuja todas las celdas. `PVZ_TEST_MAINOPTS=1`: abre Options del menu principal.
- (2026-11-21) La consola puede cambiar de IP: actualizar `console.local`. Si no responde, buscar el puerto 22 en la LAN.
- (2026-11-21) `scripts/patch_hiddengames.py`: minijuegos ocultos (pagina Limbo de Mini-Games, botones "Page 1 / Limbo Page" abajo). `ChallengeScreen::ShowPageButtons` los muestra si `HasFinishedAdventure()` o con el truco nuevo "Hidden Mini-Games" (`gCheatHiddenGames`, definido en ChallengeScreen.cpp; solo en Help, despues de Free Shop). Intro/Upsell ocultos salvo con `mTodCheatKeys` (Intro tapaba a Squirrel). "Unlock Hidden Mini-Games" desbordaba el dialogo: nombre corto y `CalcSize` 350 (Help 692x524). Prueba: `PVZ_TEST_CHEATUI=3` (Help -> Cheat Codes -> clic en la casilla 18 -> Mini-Games -> Limbo: 19 botones). Backup: `pvz_save_pre_hidden.tgz`.
- (2026-11-21) Lanzador (`Plants Vs Zombies.sh`, instalado en `/roms2/ports/`; el viejo en `/home/ark/pvz_launcher_old.sh`): la pantalla negra de carga muestra cada paso (PortMaster, mapeo del control, governors, archivos, perfiles/partidas, espacio libre, gptokeyb, y del log del juego: init, ventana KMS/DRM, GLES2) con OK/WARN/FAIL y ms, fuente `Lat15-TerminusBold20x10`. Todo tarda ~1 s. El juego corre en segundo plano + `wait` para tener el codigo de salida: si no es 0/137/143 muestra "The game closed with an error" + ultimas 8 lineas del log por 6 s. Pruebas: `scripts/probe_fb.sh` (captura /dev/fb0 durante el arranque), `scripts/probe_crash.sh N` (N arranques de 20 s, `FB=1` agrega carga). Visto 1 segfault en carga (tras TodParticleLoadDefinitions, en PreloadForUser); no se repitio en 9 arranques.
- (2026-11-21) **Sin PortMaster ni gptokeyb** (pedido del usuario: ya no tiene PortMaster). `scripts/patch_nativepad.py` (`SexyAppFramework/platform/pc/Input.cpp`): `PVZ_NATIVE_PAD=1` = modo pasivo de siempre (D-pad, X pala, R3, L2/R2, modo Pad) + lo que hacia gptokeyb: stick izquierdo = cursor (`UpdateStickCursor`, deadzone 2000, 500 px/s de pantalla x CursorSpeed), A/R1 = clic izq (doble clic < 400 ms), L1 = clic der (en modo Pad del tablero no se mandan clics, igual que antes), B/Start/Select = ESC (ESC en el titulo = salir), Y = espacio, Select+Start = salir (`mShutdown`, exit 0). Mapeo: `SDL_GAMECONTROLLERCONFIG` si existe; si no, `gamecontrollerdb.txt` local o `/opt/inttools/` (ArkOS) + mapeo de la R36S incluido (GUID `190000004b4800000011000000010000`). Lanzador sin `control.txt`/`get_controls`/`$GPTOKEYB`/`$ESUDO` (usa `sudo`); paso "Checking gamepad" mira `/proc/bus/input/devices`. `PVZ_NO_GAMEPAD` (gptokeyb) sigue andando para las pruebas viejas. Prueba nueva: `scripts/run_native_test.py` (lanzador real, sin gptokeyb, clon del pad; padclone ahora tiene `down`/`up` para combinaciones). Probado: A en titulo -> menu, stick mueve el cursor, A abre Help, B en titulo sale, Select+Start sale. Backup: `pvz_save_pre_native.tgz`.

## Limites del cursor (2026-11-22)
- `scripts/patch_cursorbounds.py` (Input.cpp, `VirtualCursorClamp`): limites segun la resolucion real detectada
  (`mMouseSourceRect` = area de juego en pantalla, 640x480 en la R36S). Margen de 16 px (derecha) y 24 px (abajo)
  de pantalla porque la flecha se dibuja hacia abajo/derecha de la punta: antes en 799,599 quedaba fuera de pantalla.
- Log: `MY_CODE_CURSOR: pantalla 640x480 (area de juego en 0,0), logico 800x600, cursor 0..779 x 0..569`.
- Probado con `run_native_test.py` empujando el stick a cada borde: se queda en 0..779 x 0..569 y la flecha se ve.

## Versiones de main.pak y carpeta ports (2026-11-24)
- `scripts/test_pak.py <carpeta con main.pak y properties> <tag>`: prueba un pak como instalacion nueva (carpeta aparte
  `/home/ark/pvz_paktest`, copia de partidas, `PVZ_TEST_MODES=0,1,16,51,61,-1`). `scripts/paklist.py <main.pak> [filtro]` lista el pak.
- Andan: GOTY 1.2.0.1096 Steam EN, 1.2.0.1073 Origin EN, 1.2.0.1093 Origin ES/DE/FR/IT. No: ZH 1.1.0.1056 (2 bytes por
  caracter) ni las no-GOTY (1.0.0.1051, 1.2.0.1065, ES 1.0.4/1.0.7: falta `reanim/LoadBar_sprout.reanim` y archivos GOTY).
- Paks en otros idiomas: fuentes en UTF-8 con BOM y `LawnStrings.txt` en UTF-16LE con BOM. El motor usa 1 byte por caracter
  (Windows-1252). `patch_utf8fonts.py` + `patch_localized_paks.py`: `Sexy::TextFileToCp1252()` (DescParser y TodStringFile),
  kerning de ImageFont byte a byte y `WStringToString` sin `wcstombs` (fallaba con el locale "C").
- El juego paso a `/roms2/ports/pvz/` (ejecutable, `main.pak` Steam 1096, `properties/`, partidas, `registry.regemu`,
  `last_run.log`): 52 MB en vez de 425 MB con las carpetas extraidas (clusters de 128 KB en exFAT).
  Backup previo: `/home/ark/pvz_save_pre_ports.tgz`; lanzador viejo: `/home/ark/pvz_launcher_pre_ports.sh`.
- `CurUser` habia quedado en "PvZ" por una prueba del 22/11: vuelto a `@bta6969`.
- (2026-11-29) Movido a `/roms2/ports/PROJECTS/`. Al arrancar, `registry.regemu` ("Invalid header") y `user1.dat` de
  `@bta6969` estaban rotos (copia/apagado a mitad de escritura): el juego reseteo el perfil al 1-1 y borro `CurUser`.
  Restaurado del backup del 22/11 (3-7, 371 monedas); lo reseteado quedo en `pvz/backup_reset_20261129/`.
  Lanzador: paso "Checking saves" valida `registry.regemu` (empieza con `REGEMU`) y `user*.dat` (version 12) y copia todo a
  `pvz/savebackup/`; si algo esta roto lo restaura de ahi (WARN "restored: ..."). `sync` al salir del juego.
