# Rush'n Attack Recomp

A native PC port of **Rush'n Attack (USA)** for the NES, made by static
recompilation with [NESRecomp](https://github.com/mstan/nesrecomp).

**No game files are included.** You need your own copy:
`Rush'n Attack (USA).nes`, 131,088 bytes, CRC32 `ED2C6A3B`.

## Install

- **RecompLauncher:** find *Rush'n Attack Recomp*, install it and pick your `.nes` file.
- **By hand:** unpack the latest [release](../../releases) for Windows or Linux (x64) and run `RushnAttackRecomp`.

## Features

- No sprite flicker (on by default)
- Optional infinite lives, infinite special weapon and auto attack
- Two players, keyboard or controller, with remapping
- Save states (**F7**) and rewind (**F8**)
- Full screen, scaling and picture filters
- Settings on the game's page in RecompLauncher

Press **Escape** in the game for the menu.

## Build

Windows: Visual Studio 2022 or newer with C++ and CMake, and Python 3.11+.

```powershell
git clone --recursive https://github.com/geekcom/RushnAttackRecomp.git
cd RushnAttackRecomp
cmake -S . -B build -A x64 "-DNESRECOMP_ROM=C:/path/to/Rush'n Attack (USA).nes" -DNESRECOMP_BUILD_PROFILE=release
cmake --build build --config Release --parallel
```

Release packages, without the ROM:

- Windows: `tools\package.ps1 -Rom <rom> -Version X.Y.Z`
- Linux, with Docker: `tools/package-linux.sh <rom> X.Y.Z`

## License

This project's own code is under the [MIT License](LICENSE). NESRecomp is under
the PolyForm Noncommercial License 1.0.0, so release builds are for
**noncommercial use only**. Every license is in the release's `licenses/` folder.

## Legal notice

This repository contains no ROM and no code, graphics or sound from the game.
Releases contain a program compiled from a translation of the game's code, but
no ROM: it only runs with your own copy. Piracy is not supported: use a dump of
a cartridge you own. Requests for ROMs will be closed.

This is an unofficial fan project, not affiliated with or endorsed by Konami or
Nintendo. Rush'n Attack is a trademark of Konami; NES is a trademark of
Nintendo. Rights holders can open an issue with any concern.
