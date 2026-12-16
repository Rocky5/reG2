reG2 for the original Xbox: test build
======================================

GTA2, rebuilt from its decompiled source by the reG2 project, running
natively on the original Xbox. Plays online on the same servers as reG2
on Windows, macOS, Linux and Android.
https://github.com/MrMilenko/reG2/releases

You need a console that runs your own code (softmodded, modded or a
development kit) and your own copy of GTA2 for PC. The free 2004 Rockstar
release works. No game files or SDK files are included.

INSTALL
  1. Fill data\ with your game files (see data\PUT_YOUR_GAME_FILES_HERE.txt).
  2. Optional: cmdline.txt adds command line options (see ONLINE).
  3. FTP the reG2 folder to the console, for example E:\Games\reG2\, and
     launch default.xbe.

UPDATING
  Replace default.xbe (and README.txt) only. Keep your data\ and player\
  folders and gta2_registry.ini. Online, everyone needs the same reG2
  version as the server.

CONTROLS
  The controller works in every menu, on foot and driving. OPTIONS >
  CONTROLS changes the buttons.

ONLINE
  MULTIPLAYER on the start menu, then Join game. It joins the public reG2
  server. To set your name, highlight Name and press A, then use the
  d-pad: up and down change the letter, right adds a letter, left deletes
  one. Press A to finish. The name is saved for next time. (--name YOURNAME
  in cmdline.txt also works, until you type a name in the game.) Online
  works but is still slow on the Xbox; that's the next thing being worked
  on.

PROBLEMS
  reG2.log beside default.xbe says what happened. Grab it over FTP once
  you're back at the dashboard and include it with your report. It is
  written anew each time reG2 starts, so fetch it before you launch again.

Tested on a 128 MB console.

LICENSE
  Based on reG2, https://github.com/reG2-project/reG2
  The port's code is AGPL-3.0-or-later (LICENSE.txt, NOTICE.txt). The
  source and how to build this yourself:
  https://github.com/MrMilenko/reG2 (port/xbox).
  Includes SDL 3 (zlib), libbink (LGPL-2.1) and ENet (MIT): THIRD_PARTY.txt.
  Grand Theft Auto and GTA2 are trademarks of Take-Two Interactive. reG2 is
  not affiliated with or endorsed by Take-Two or Rockstar Games.
