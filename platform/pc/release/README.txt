Batman & Robin - unofficial PC port (work in progress)
=======================================================

This is an unofficial fan project. It contains NO game assets, NO disc images
and NO original executables. You need your own copy of the PlayStation game
"Batman & Robin" (USA, SLUS-00393). Not affiliated with or endorsed by the
rights holders.

What you need
-------------
* Windows 10 or newer (the build is 32-bit and runs on 64-bit Windows).
* Your own disc image of the USA version (3 tracks: .cue + Track 1/2/3 .bin).
* A tool that extracts files from a PS1 image: 7-Zip (opens the Track 1 .bin),
  dumpsxiso/mkpsxiso, or jpsxdec.

Setup
-----
1. Extract this archive anywhere (a path without special permissions, not
   Program Files).
2. Put your disc files into the "disc" folder so it looks like this:

     disc\
       file_system\          <- all files from Track 1 of the disc
         SLUS_003.93
         SYSTEM.CNF
         MISC\  GFX0\  SECT0\  SECT1\  SECT2\  STR\  XA\
       Batman & Robin (USA) (Track 2).bin     <- CD audio music
       Batman & Robin (USA) (Track 3).bin

   (Track 1 .bin is only needed to extract file_system; it is not read at run
   time. Tracks 2 and 3 are the music. Without them the game runs silent.)
3. Double-click run.bat (or start batman.exe from this folder; the working
   directory must be the folder that contains "disc").

Controls (keyboard)
-------------------
  D-pad            W A S D
  Cross            Numpad 2
  Circle           Numpad 3
  Square           Numpad 1
  Triangle         Numpad 5
  L1 / R1          Numpad 4 / Numpad 6
  L2 / R2          Numpad 7 / Numpad 9
  Start            E
  Select           Q

Controls (gamepad)
------------------
  D-pad            D-pad or left stick
  Cross            Bottom face button (A on Xbox, Cross on PlayStation)
  Circle           Right face button (B on Xbox, Circle on PlayStation)
  Square           Left face button (X on Xbox, Square on PlayStation)
  Triangle         Top face button (Y on Xbox, Triangle on PlayStation)
  L1 / R1          Left / right bumper
  L2 / R2          Left / right trigger
  Start            Start / Menu / Options
  Select           Back / View / Share

The first SDL-compatible gamepad works alongside the keyboard. You can plug
it in or unplug it while the game is running.

Known state
-----------
This is a development build. Known problems: the camera may stop following the player after a
scripted camera, rare random hangs, some graphics glitches (stray font glyphs,
no dithering). Please report problems with build\log.txt and build\crash.txt
(created next to the exe) attached.

Files in this archive
---------------------
  batman.exe   the game (reimplementation, our own code)
  SDL2.dll     SDL 2 (zlib license, https://www.libsdl.org)
  run.bat      launcher, writes build\log.txt
  disc\        put your game files here
  build\       log and crash report are written here
  saves\      memory card images (created on first start, see below)

Memory card
-----------
Slot 1 uses saves\card0.mcr and slot 2 uses saves\card1.mcr. The game creates
any missing card at startup. Both are standard 128 KB .mcr images and can
also be opened in DuckStation / PCSX-Redux. Each card holds three game saves.

Credits
-------
Made by nikita600 with the help of Claude (Anthropic).
