# Star Wars Episode I: The Phantom Menace on the original Xbox (unofficial loader)

A loader that runs the Windows version of *The Phantom Menace* natively on an original Xbox. It loads the game's own executable and replaces the Win32, DirectDraw, Direct3D, DirectInput and sound calls it makes with Xbox code, drawing on the console's GPU.

**No game files are included.** You need your own copy of the PC game. Please do not ask for or share game files here.

## Status

Experimental.

- Tested on real 64 MB and 128 MB consoles, including saving. Finishing the whole game has not been tested.
- Runs in xbased and xemu.

## What you need

- A modded original Xbox, or an emulator.
- Your own PC copy. **Use the game files from the original PC release. The GOG version is not supported.** Tested with a `GAMEDATA\BIN\WMAIN.EXE` of 829,952 bytes, MD5 `7c5af8428c19b17cca09ae3a49bd10ef`. Other versions are likely to fail, because the loader relies on fixed addresses.

## Setup

Make a folder on your Xbox like this, then start `default.xbe` from your dashboard:

```
Phantom Menace Xbox\
  default.xbe          from Releases, or built from this source
  GAMEDATA\            the whole folder from your game
```

Saves go to `E:\TPM`. The log is `E:\tpm-loader.log`; include it when reporting a problem.

### Optional menu text changes

`patch_data.py` edits **your own** game files: it renames the title screen's Quit to Dashboard, renames the pause menu's Quit to Main Menu, and adds "Xbox Edition" under the logo. It needs Windows, Python and Pillow. Put your `GAMEDATA` folder in a folder named `disc` beside the script, then run:

```
python patch_data.py
```

Keep a backup of your `GAMEDATA` folder first.

## Controls in a level

| Pad | Action |
|---|---|
| Left stick / D-pad | Move |
| A | Jump |
| X or right trigger | Attack |
| B | Use / talk |
| Y | Force push |
| Left trigger | Roll |
| White, Black | Roll left / right |
| Back | Change weapon |
| Start | Pause |
| Right stick click | Third-person view on/off |

In menus, the D-pad or left stick moves the highlight, A selects and B goes back. There is no mouse pointer.

## Changes from the PC menus

Removed: the mouse pointer, performance options, control options, screen resolution, sound card list, and the volume and brightness sliders. The music and sound effect on/off switches remain.

## Building

You need [nxdk](https://github.com/XboxDev/nxdk) (developed against commit `112f0f4`, with submodules). Apply the included pbkit changes to it first:

```
git -C path/to/nxdk apply path/to/this/repo/patches/nxdk-pbkit.patch
make -C loader NXDK_DIR=path/to/nxdk
```

The result is `loader/bin/default.xbe`.

## Credits and license

- Based on [OpenSWE1R](https://github.com/OpenSWE1R/openswe1r); parts of the graphics, input and audio handling are ported from that project.
- Shares its loader with [swe1-racer-xbox](https://github.com/Prodigy488/swe1-racer-xbox).
- Built with [nxdk](https://github.com/XboxDev/nxdk).
- Developed with help from Claude.

Licensed under the GNU GPL, version 2 or later. See `LICENSE`.

This is a fan project. It is not affiliated with or endorsed by Lucasfilm, Disney or Microsoft. *Star Wars* and related names are trademarks of their owners.
