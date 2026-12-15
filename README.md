# Rush'n Attack Recomp

A native PC port of **Rush'n Attack (USA)** for the NES, made by static
recompilation with [NESRecomp](https://github.com/mstan/nesrecomp). The
cartridge's 6502 code is translated to C and compiled (100% native on the
tested routes); the PPU, APU and mapper come from the NESRecomp engine.

**No game files are included, and piracy is not supported** (see the
[legal notice](#legal-notice)). You need your own copy of the cartridge:
`Rush'n Attack (USA).nes`, 131,088 bytes, CRC32 `ED2C6A3B` (file) /
`DE25B90F` (without the iNES header). Mapper 2 (UNROM), 128 KiB PRG, CHR RAM.

*Português mais abaixo.*

## Install

- **RecompLauncher:** find *Rush'n Attack Recomp*, install, and point it to your `.nes` file.
- **By hand:** download `RushnAttackRecomp-vX.Y.Z-Windows-x64.zip` from
  [Releases](../../releases), unzip it anywhere and run `RushnAttackRecomp.exe`.
  Pick your ROM in the launcher screen; it is remembered for next time.

## Enhancements

In the in-game menu, section **"Melhorias"**:

| Option | Default | What it does |
|---|---|---|
| Sem piscar (todos os sprites) — *no flicker* | on | Redraws the background and all 64 sprites without the NES limit of 8 per line. Only the picture changes; the game runs the same. |
| Vidas infinitas — *infinite lives* | off | Keeps the lives counter (`$0022`, `$0023` for player 2) at 3 or more while playing. (Fixed in 1.1.0: 1.0.0 watched the wrong address.) |
| Arma especial infinita — *infinite special weapon* | off | While holding a POW weapon (`$051C` > 0), its ammo stays at 9. It is still lost on death. |
| Tiro automático (B) — *turbo B* | off | Holding B attacks repeatedly (about 15 times a second). |

From the engine and its launcher: save states with a thumbnail browser (**F7**),
rewind (**F8**), controller remapping, full screen and scaling, two players.
Settings live in `config.ini` and states in `saves/`, next to the program.

Command line (for testing): `--no-flicker on|off`, `--infinite-lives on|off`,
`--infinite-pow on|off`, `--turbo-b on|off`.

## Achievements

Supports **Recomp Achievements** in RecompLauncher: 16 achievements (stages,
special weapons, no-death and knife-only clears, score) and a high-score
leaderboard. The set was written for this port; it is not copied from any
other achievement service. `rna_host.c` watches the game's RAM and reports
named events; the list that maps them to achievements is
[`achievements/rushnattackrecomp.json`](achievements/rushnattackrecomp.json).

Unlocks count as **Casual** (not ranked) once infinite lives or infinite
special weapon is turned on, or a save state is loaded. Outside RecompLauncher
nothing is sent. To try the list without the launcher:
`set RL_ACH_TEST=achievements\rushnattackrecomp.json` before starting the game;
unlocks go to `rl_achievements_test.log`.

## Build

Windows, Visual Studio 2022 or 2026 (C++ and CMake), Python 3.11+.

```powershell
git clone --recursive https://github.com/geekcom/RushnAttackRecomp.git
cd RushnAttackRecomp
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 `
  "-DNESRECOMP_ROM=C:/path/to/Rush'n Attack (USA).nes" `
  -DNESRECOMP_BUILD_PROFILE=release
cmake --build build --config Release --parallel
```

A release zip (no ROM inside): `tools\package.ps1 -Rom <rom> -Version X.Y.Z`.

Headless test build: configure another folder with `-DRNA_HEADLESS=ON` and run
`RushnAttackRecomp.exe <rom> --frames 3000 --input route.txt --screenshot x.png`.

## Files

- `game.toml` — recompiler settings.
- `cyc_seeds.txt` — code addresses found on test routes, compiled natively
  (anything missing runs in the engine's interpreter, just as correctly).
- `rna_host.c` — the enhancements, the RAM map and the achievement events.
- `achievements/rushnattackrecomp.json` — the Recomp Achievements list.
- `recomplauncher.json` — how RecompLauncher installs and starts the game.
- `tools/ramscan.py`, `tools/ramfind.py` — RAM address search used to find the counters.
- `tools/package.ps1` — builds the release zip.
- `nesrecomp/`, `recomp-ui/`, `rl-achievements/` — the engine, its UI and the
  Recomp Achievements SDK, as git submodules.

---

## Português

Port nativo para PC de **Rush'n Attack (USA)** do NES, feito por recompilação
estática com o NESRecomp. **Nenhuma ROM vem incluída**: use a sua
(`Rush'n Attack (USA).nes`, CRC32 `ED2C6A3B`, ou `DE25B90F` sem o cabeçalho).

**Instalar:** pelo RecompLauncher (procure *Rush'n Attack Recomp*) ou baixe o
zip em [Releases](../../releases), descompacte e rode `RushnAttackRecomp.exe`.

**Melhorias** (menu do jogo, seção "Melhorias"): sem piscar (ligado por padrão),
vidas infinitas, arma especial infinita e tiro automático no B. Do motor:
save states (**F7**), rewind (**F8**), remapeamento de controle, tela cheia, 2 jogadores.

**Conquistas:** 16 conquistas próprias e um placar de recordes no RecompLauncher
(Recomp Achievements). Com vidas ou arma infinitas ligadas, ou depois de
carregar um save state, os desbloqueios contam como Casual.

**Compilar:** veja a seção *Build* acima.

## License

The code written for this project (`rna_host.c`, `CMakeLists.txt`,
`game.toml`, `cyc_seeds.txt`, `recomplauncher.json`, `tools/`, the docs) is
under the [MIT License](LICENSE). It does not cover the submodules below, nor
Rush'n Attack itself (its code, graphics, sound and trademarks belong to
Konami, and none of it is in this repository or its releases).

The engine and UI it builds on, [NESRecomp](https://github.com/mstan/nesrecomp)
and [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui), keep their
own licenses: NESRecomp is under the PolyForm Noncommercial License 1.0.0,
recomp-ui under MIT. The achievements SDK,
[Recomp Achievements](https://github.com/elripalda/RecompAchievements), is
under the Recomp Achievements License 1.0 (rcheevos and cJSON inside it are
MIT). Release builds include NESRecomp, so a release as a whole may only be
used and shared noncommercially, on its terms. All license texts are in the
`licenses/` folder of every release.

## Legal notice

- **This repository and its releases contain no ROMs, no game code, graphics,
  sound or other copyrighted data from Rush'n Attack.** The program only runs
  with a cartridge dump supplied by the player.
- **Piracy is not supported.** Use only a dump you made yourself from a
  cartridge you own, or one you obtained legally. Do not ask for ROMs, links to
  ROMs, or help finding them in the issues; such requests will be closed.
- Do not redistribute builds or packages that include a ROM or data extracted
  from one.
- Rush'n Attack is a trademark of Konami Digital Entertainment. NES and
  Nintendo Entertainment System are trademarks of Nintendo. This is an
  unofficial fan project, not affiliated with, endorsed or sponsored by Konami,
  Nintendo or any other rights holder. Names are used only to identify the
  game this program works with.
- This is a noncommercial project. It is provided "as is", without warranty
  of any kind; see [LICENSE](LICENSE).
- Rights holders with concerns can open an issue, and they will be addressed
  promptly.

### Aviso legal (Português)

Este repositório e seus releases **não contêm ROM nem qualquer dado do jogo**.
O programa só funciona com um dump do cartucho fornecido por quem joga.
**Pirataria não é apoiada:** use apenas um dump feito por você de um cartucho
seu, ou obtido legalmente. Pedidos de ROM ou de links serão fechados.
Rush'n Attack é marca da Konami e NES é marca da Nintendo. Este é um projeto
de fã, não oficial, sem fins comerciais e sem vínculo ou aprovação de nenhum
detentor de direitos. Fornecido "como está", sem garantia.
