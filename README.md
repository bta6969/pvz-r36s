# Plants vs. Zombies on the R36S (ArkOS)

PvZ GOTY running natively on the R36S, built on top of the re-plants-vs-zombies decompilation.
No PortMaster, no gptokeyb: the game reads the pad by itself.

| | | |
|:-:|:-:|:-:|
| <img src="docs/r36s/title.jpg" width="260"> | <img src="docs/r36s/menu.jpg" width="260"> | <img src="docs/r36s/level.jpg" width="260"> |

What's different from upstream:
- Cursor on the left stick / D-pad, it can't go off the screen.
- D-pad moves tile by tile on the lawn. X = shovel, Y = pause, Select+Start = quit.
- Launcher with a small boot screen, and it backs up your saves before every start.
- More cheat codes in Help, a speed button, hidden mini-games after finishing Adventure.
- Works with the Spanish/German/French/Italian GOTY versions too (accents included).
- My dev notes and test scripts are in `r36s_dev/` (in Spanish, sorry).

### You need your own copy of the game

The game data is **not** here. Grab `main.pak` and the `properties/` folder from your PvZ **GOTY** install on PC.

These are the ones I tested:

| Version | Language | Works |
|---|---|---|
| GOTY 1.2.0.1096 (Steam) | English | Yes |
| GOTY 1.2.0.1073 (Origin) | English | Yes |
| GOTY 1.2.0.1093 (Origin) | Spanish, German, French, Italian | Yes |
| GOTY 1.1.0.1056 | Chinese | No (needs 2-byte characters) |
| 1.0.0.1051 / 1.2.0.1065 (not GOTY) | English | No (missing GOTY files) |
| 1.0.4.7924 / 1.0.7.3556 (not GOTY) | Spanish | No (missing GOTY files) |

The stuff I added (cheats, options, launcher) is always in English.

### Install

1. Download the zip from Releases, or build it on the R36S itself: `cmake -B build && make -C build -j2`
   (`-j4` runs out of RAM) and copy `build/re-plants-vs-zombies` to `ports/pvz/`.
2. Put `main.pak` and `properties/` in `ports/pvz/`.
3. Copy what's inside `ports/` to `/roms2/ports` (or `/roms/ports`) and restart EmulationStation.
   A subfolder like `/roms2/ports/PROJECTS/` is fine, just keep the `.sh` and `pvz/` together.

If a save file gets damaged (pulling the SD, powering off while saving...), the launcher puts back the last good
copy from `pvz/savebackup/` so you don't end up at level 1-1 again.

### Credits

- [Patoke](https://github.com/Patoke) for the PvZ GOTY decompilation that made all of this possible.
- [Headshotnoby (headshot2017)](https://github.com/headshot2017) for the SDL + OpenGL port this is based on.
- PopCap for the game.

---

### En español

Plants vs. Zombies GOTY corriendo nativo en la R36S con ArkOS, sin PortMaster ni gptokeyb.

- **Controles:** stick izquierdo o cruceta = cursor. X = pala, Y = pausa, Select+Start = salir.
- **Juego:** no viene incluido. Necesitás `main.pak` y la carpeta `properties/` de tu PvZ **GOTY** de PC.
  Andan Steam 1096 y Origin 1073 en inglés, y Origin 1093 en español, alemán, francés e italiano.
- **Instalación:** bajá el zip de Releases y descomprimilo en `/roms2/ports`.
  Poné `main.pak` y `properties/` dentro de `pvz/` y reiniciá EmulationStation.
- **Partidas:** el lanzador hace una copia antes de cada arranque y la restaura si algo se rompe.
- **Gracias** a Patoke por la decompilación y a Headshotnoby por el port a SDL + OpenGL.

---

# re-plants-vs-zombies fork

Fork of Patoke's PVZ GOTY decompilation with the following objectives:
- [x] Replace renderer with SDL + OpenGL
- [x] Replace Windows code with cross-platform code
- [x] Replace DirectSound/BASS/FMod with [SDL Mixer X](https://github.com/WohlSoft/SDL-Mixer-X)
  * This project uses a fork of SDL Mixer X that adds compatibility with the MO3 format by using libopenmpt. This fork is located under SexyAppFramework/sound/SDL-Mixer-X
- [x] main.pak support
- [x] Optimize memory usage for console ports (Partial)
* Port the game to these platforms:

| Platform        | Data path                    | Status                                                                                 |
|-----------------|------------------------------|----------------------------------------------------------------------------------------|
| Windows (SDL2)  | Same as executable           | Works                                                                                  |
| Linux (SDL2)    | Same as executable           | Works                                                                                  |
| Haiku (SDL2)    | Same as executable           | Partially works: no music                                                              |
| Nintendo Switch | sdmc:/switch/PlantsvsZombies | Works on real hardware and Citron. Kenji-NX crashes on boot.                           |
| Nintendo 3DS    | sdmc:/3ds/PlantsvsZombies    | In development, might not have enough memory for Old 3DS, might barely work on New 3DS |
| Nintendo Wii U  |                              | No work started yet, but planned                                                       |

To play the game, you need the game data from PvZ GOTY. Copy "main.pak" and the "properties" folder to the path where the re-plants-vs-zombies executable is (or one of the above data paths for console ports).

Alternatively, you could use a PvZ .pak extractor tool and use extracted data instead of main.pak, but that's up to you

Original README continues below

# re-plants-vs-zombies

A project focused on decompiling the latest functionality from the first PvZ title and expand upon the game and its engine

The SexyAppFramework dating as back as 2005 is a very old game engine and it does not follow proper C++ conventions as per modern standards nor does it use a modern renderer backend

This project aims to modernize the engine by using features from the latest C++ standards aswell as replacing the old legacy DirectDraw and Direct3D7 renderers for the modern [GLFW](https://www.glfw.org/) cross-platform wrapper aswell as expanding upon an old (now deleted) decompilation project of PvZ version 0.9.9 by [Miya aka Kopie](https://github.com/rspforhp) to get the best possible PvZ experience both for modders and players alike

# DISCLAIMER

This project does not condone piracy

This project does not include any IP from PopCap outside of their open source game engine, this will only output the executable for a decompiled, fan version of PvZ

To play the game using this project you need to have access to the original game files by [purchasing it](https://store.steampowered.com/app/3590/Plants_vs_Zombies_GOTY_Edition/)

## Roadmap

#### Currently focused on
- [x] Add x64 support for the base game **(Partial)**
- [ ] Replace the old renderer backend for GLFW **(WIP)**
- [ ] Replace all Windows only code for cross-platform GLFW counterparts **(WIP)**

#### Left for when we have a working x64 build using GLFW
- [ ] Add all functionality from the GOTY version of the game
  - [x] Achievements **(Partial)**
  - [ ] Zombatar

#### Possible future features
- [ ] Create an easy to use modding API for the game
  - [ ] Parse zombies from files
  - [ ] Parse plants from files
  - [ ] Parse maps from files
  - [ ] Add scripting for custom sequences

## Installation

### Visual Studio Community

Open the folder containing the `CMakeSettings.json`, wait until cache finishes generating and build the project

### Other (Sublime, Visual Studio Code, MSYS2, etc..)

Run the following commands (assuming you have CMake installed with Ninja) where the `CMakeSettings.json` file is located

`cmake -G Ninja -B cmake-build`

`cmake --build cmake-build`

If running these commands does not create a successful build please [create an issue](https://github.com/Patoke/re-plants-vs-zombies/issue) and detail your problem

After you build, the output executable should be in the `Debug` or `Release` (depending on your build target) folder inside `SexyAppFramework`

Then you want to copy that executable inside of the original game's root folder (or copy the contents of the original game folder inside the previously mentioned folder)

After that you should be able to just open the built executable and enjoy re-pvz!

## Contributing

When contributing please follow the following guides:

<details><summary>SexyAppFramework coding philosophy</summary>

#### From the SexyAppFramework docs:

<br>
The framework differs from many other APIs in that some class properties are not wrapped in accessor methods, but rather are made to be accessed directly through public member data.   The window caption of your application, for example, is set by assigning a value to the std::string mTitle in the application object before the application’s window is created.  We felt that in many cases this reduced the code required to implement a class.  Also of note is the prefix notation used on variables: “m” denotes a class member, “the” denotes a parameter passed to a method or function, and “a” denotes a local variable.
</br>
</details>

<details><summary>Contributor markings</summary>

<br>
Whenever you need to leave a comment for other developers to find you should do so with the following grammar:

* Always include the name of the contributor as in:
  * `@Contributor`
* For todos include the todo marking as in:
  * `@Contributor todo`
* Always add a colon to specify that the start of the comment starts there
  * `@Contributor todo: Thing went wrong!`
* If a new function has been reversed and you have found the address in the latest version of the game (or have reversed a certain class member offset) please note it as follows:
  * `@Contributor GOTY: 0xADDRESS`
</br>
</details>


## Thanks to

- [@rspforhp](https://www.github.com/octokatherine) for their amazing work decompiling the 0.9.9 version of PvZ
- [@ruslan831](https://github.com/ruslan831) for archiving the [0.9.9 decompilation of PvZ](https://github.com/ruslan831/PlantsVsZombies-decompilation)
- The GLFW team for their amazing work
- PopCap for creating the amazing PvZ franchise (and making their game engine public)
- All the contributors which have worked or are actively working in this amazing project
