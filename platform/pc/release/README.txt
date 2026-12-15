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

   The game reads the extracted files from Track 1. Keep the exact filenames
   shown above for Tracks 2 and 3 or their CD audio will be missing.
3. Double-click run.bat. Press E for Start on the keyboard.

Updating an existing installation
---------------------------------
Close the game and back up saves\ before updating. Extract the new ZIP into
a separate folder, then copy disc\ and saves\ from your previous installation
into the folder containing the new batman.exe.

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

Troubleshooting
---------------
* If run.bat cannot find SLUS_003.93, check that it is directly inside
  disc\file_system\ and that Windows has not added a filename extension.
* If CD music is missing, check the Track 2 and Track 3 names and location.
* If SDL2.dll is missing, extract the entire ZIP before starting run.bat.

This development build may hang, show graphics glitches or lose camera
tracking after a scripted sequence. When reporting a problem, include the
archive name, the steps to reproduce it and build\log.txt. Include
build\crash.txt if available. Copy the log before launching again.
Do not attach game files or disc images.

Files in this archive
---------------------
  batman.exe   the game (reimplementation, our own code)
  SDL2.dll     SDL 2 (zlib license, https://www.libsdl.org)
  run.bat      launcher, writes build\log.txt
  disc\        put your game files here

The launcher uses build\ for logs and crash reports. The game creates
saves\ for memory card images on first start.

Memory card
-----------
Slot 1 uses saves\card0.mcr and slot 2 uses saves\card1.mcr. The game creates
any missing card at startup. Both are standard 128 KB .mcr images and can
also be opened in DuckStation / PCSX-Redux. Each card holds three game saves.

Credits
-------
Made by nikita600 with the help of Claude (Anthropic).
