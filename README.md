# Lintang Launcher

A PS5-style game launcher for the Sony PSP. Press the HOME button on the opening screen and you go straight to your games, with no profile screen in between.

**English** | [Bahasa Indonesia](README.id.md)

![Demo](docs/demo.gif)

## Features
- Opening animation, home screen transitions, and backgrounds that follow the selected game
- Reads ISO, CSO, ZSO, homebrew, PSN, PS1, and UMD (up to 300 titles)
- Games and Homebrew tabs, a full library page, and recently played sorting
- Five languages: English, Indonesian, 日本語, Español, Türkçe
- Background music and sound effects that you can replace with your own WAV files

| Home | Library | Settings |
|---|---|---|
| ![](docs/home.png) | ![](docs/library.png) | ![](docs/settings.png) |

The games shown are made up for the screenshots.

## Requirements
A PSP with custom firmware (ARK-4, PRO, or ME).

## Install
1. Download `Lintang-Launcher.zip` from [Releases](../../releases/latest) and extract it.
2. Copy the `PSP` folder to your Memory Stick and merge it with the existing one. On a Mac, copy only the `LINTANG` folder into `PSP/GAME`, because "Replace" would delete your old folder.
3. On the PSP, open **Game > Memory Stick > Lintang Launcher**.

Games are read from `ms0:/ISO` and `ms0:/PSP/GAME`.

## Use it as the default launcher (ARK-4)
1. In `ms0:/PSP/SAVEDATA/ARK_01234`, rename `VBOOT.PBP` to `VBOOT_ORIGINAL.PBP` to keep a backup.
2. Copy `VBOOT.PBP` and `HOMEKEY.PRX` from `Lintang-Default-ARK4.zip` into that folder.
3. Open **Custom Launcher** from the Game column and check that your games start.
4. Turn on **Custom Firmware Settings > Autoboot Launcher**, then power the PSP off completely and on again.

To get back to the XMB, power on while holding SELECT, then turn Autoboot Launcher off.

## Controls
| Button | Action |
|---|---|
| HOME | Enter from the opening screen; on the home screen: exit to XMB |
| Left / Right | Choose a game |
| Up | Go to the tabs and the settings icon |
| X / O | Play / back |
| L / R | Games / Homebrew tab |
| START | Settings |

## Language
Press **START** and change the first row (globe icon). All text lives in `src/lang.h`, and translation fixes are welcome. Titles written in kanji are shown by file name.

## Your own sounds
Create a `SOUND` folder next to `EBOOT.PBP` and add 16-bit PCM WAV files named `nav`, `ok`, `back`, `boot`, `enter`, `tab`, or `music`.

## Tested on
A real PSP running ARK-4, and the PPSSPP emulator. PRO and ME have not been tested yet. If something goes wrong, open an [issue](../../issues) with your PSP model, custom firmware, launcher version, and what happened.

## Build from source
Install the [pspdev](https://github.com/pspdev/pspdev) toolchain, then run:

```sh
make
make -C HOMEKEY
```

This gives you `EBOOT.PBP` and `HOMEKEY/homekey.prx`. Put both in `PSP/GAME/LINTANG/` and rename the second one to `HOMEKEY.PRX`. The files in `data/` are ready to use; the scripts that made them are in `assets/`.

## License
MIT, see [LICENSE](LICENSE). Other components: [THIRD-PARTY.md](THIRD-PARTY.md).

This is a fan project, not affiliated with or endorsed by Sony. PSP, PS5, and PlayStation are trademarks of Sony Interactive Entertainment. This repository contains no games, firmware, logos, or sounds from Sony.
