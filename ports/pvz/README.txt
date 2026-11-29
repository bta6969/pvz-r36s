Game folder. Copy the whole "ports" folder to the R36S (/roms2/ports or /roms/ports):

  ports/Plants Vs Zombies.sh     launcher (shows up in EmulationStation > Ports)
  ports/pvz/re-plants-vs-zombies the game, built on the R36S (see the main README)
  ports/pvz/main.pak             from your own copy of Plants vs. Zombies GOTY (PC)
  ports/pvz/properties/          from the same copy (folder next to main.pak)

Saves (savedata/, registry.regemu) and the log of the last run (last_run.log) are created here.
savebackup/ keeps the last good copy of the saves; the launcher restores damaged files from it.
The .sh and this pvz/ folder can also go in a subfolder of ports (e.g. ports/PROJECTS/), always together.
