<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/reg2_logo_black.svg">
    <img src="docs/images/reg2_logo_light.svg" width="160" alt="reG2">
  </picture>
</p>

# reG2 for the original Xbox

GTA2 running natively on the original Xbox. This is the Xbox line of [reG2](https://github.com/reG2-project/reG2), the
definitive edition of GTA2 rebuilt from its decompiled source. It stays compatible with upstream reG2, so the Xbox
plays online on the same servers as the PC, Mac, Linux and Android versions.

> [!WARNING]
> **This is a test build.** Single player plays well. Online works but is still slow on the Xbox, and that's what
> I'm working on next.

![Downtown on the original Xbox](docs/images/xbox_hospital.png)

## Download

[reG2-xbox.zip](https://github.com/MrMilenko/reG2/releases/latest/download/reG2-xbox.zip) from the
[releases page](https://github.com/MrMilenko/reG2/releases).

You need a console that runs your own code (softmodded, modded or a development kit) and your own copy of GTA2 for
PC. The free 2004 Rockstar release works. The zip has no game files or SDK files.

## Install

1. Unzip it. You get a `reG2` folder.
2. Put your game files in `reG2\data`. The easiest way is to run [reG2](https://github.com/reG2-project/reG2) on a
   PC once and copy the `data` folder it sets up. `data\PUT_YOUR_GAME_FILES_HERE.txt` has the details.
3. Set your online name in `cmdline.txt` (`--name YOURNAME`).
4. FTP the `reG2` folder to the console, for example `E:\Games\reG2\`, and launch `default.xbe`.

To update, replace `default.xbe` and keep everything else.

## Online

Pick MULTIPLAYER on the start menu, then Join game. It joins the public reG2 server.

## What works

- Single player.
- The intro movie, music and sound.
- The controller in every menu, on foot and driving.
- Online play against PC players, still slow for now.

Tested on a 128 MB console.

## Building

See [port/xbox/README.md](port/xbox/README.md). It builds with [OXDK](https://github.com/Horrible-Dev/OXDK) and
[RXDK-SDL3](https://github.com/Team-Resurgent/RXDK-SDL3).

## Credits

Based on reG2, https://github.com/reG2-project/reG2. Everything on the game and the PC port is theirs, and the
decompilation it stands on is [gta2_re](https://github.com/CriminalRETeam/gta2_re) by the CriminalRETeam. The Xbox port
is mine, on [RXDK-SDL3](https://github.com/Team-Resurgent/RXDK-SDL3) by Team Resurgent.

## License

The port's code is AGPL-3.0-or-later; see [port/NOTICE](port/NOTICE) and [port/LICENSE](port/LICENSE).
reG2 includes no game data. Grand Theft Auto and GTA2 are trademarks of Take-Two Interactive. This project isn't
affiliated with or endorsed by Take-Two or Rockstar Games.
