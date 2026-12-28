# Lintang Launcher

A PS5-style game launcher for the Sony PSP. Press the HOME button on the opening screen and you go straight to your games, with no profile screen in between.

**English** | [Bahasa Indonesia](README.id.md)

![Demo](docs/demo.gif)

## Features
- Opening animation, home screen transitions, and backgrounds that follow the selected game
- Reads ISO, CSO, ZSO, homebrew, PSN, PS1, and UMD (up to 300 titles)
- Media tab with a photo gallery and an MP3 player that keeps playing while you browse your games
- Video player for MP4 files: skip, fill the screen, and carry on where you stopped
- Web screen: search, type an address, or open a bookmark in the PSP's own browser
- Games and Homebrew tabs, a full library page, and recently played sorting
- Five languages: English, Indonesian, 日本語, Español, Türkçe
- Background music and sound effects that you can replace with your own WAV files

| Home | Library | Settings |
|---|---|---|
| ![](docs/home.png) | ![](docs/library.png) | ![](docs/settings.png) |

| Gallery | Music |
|---|---|
| ![](docs/gallery.png) | ![](docs/music.png) |

| Video | Web |
|---|---|
| ![](docs/video.png) | ![](docs/web.png) |

The games, photos, songs, and videos shown are made up for the screenshots.

## Requirements
A PSP with custom firmware (ARK-4, PRO, or ME).

## Install
1. Download `Lintang-Launcher.zip` from [Releases](../../releases/latest) and extract it.
2. Copy the `PSP` folder to your Memory Stick and merge it with the existing one. On a Mac, copy only the `LINTANG` folder into `PSP/GAME`, because "Replace" would delete your old folder.
3. On the PSP, open **Game > Memory Stick > Lintang Launcher**.

Games are read from `ms0:/ISO` and `ms0:/PSP/GAME`, photos from `ms0:/PICTURE`, `ms0:/PSP/PHOTO`, and `ms0:/DCIM`, music from `ms0:/MUSIC` and `ms0:/PSP/MUSIC`, and videos from `ms0:/VIDEO`, `ms0:/PSP/VIDEO`, and `ms0:/MP_ROOT`.

## Use it as the default launcher (ARK-4)
1. In `ms0:/PSP/SAVEDATA/ARK_01234`, rename `VBOOT.PBP` to `VBOOT_ORIGINAL.PBP` to keep a backup.
2. Copy `VBOOT.PBP`, `HOMEKEY.PRX`, `WEB.PBP`, and `VIDEO.PBP` from `Lintang-Default-ARK4.zip` into that folder.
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
| L / R | Switch tabs |
| SELECT | Play / pause music from the home screen |
| START | Settings |

**Photo viewer:** Left / Right for the next photo, X to zoom, L / R to zoom smoothly, D-pad to move around, Triangle to rotate, START for a slideshow.

**Music:** X to play or pause, L / R for the previous or next song, Left / Right to skip 10 seconds, Triangle for shuffle, Square for repeat.

**Video:** X to pause, Left / Right to skip 10 seconds, L / R to skip a minute, Square to fill the screen, O to go back.

Photos can be JPG, PNG, or BMP. Large PNG and progressive JPG files may not fit in the PSP's memory. HEIC photos from an iPhone need to be converted to JPG first. Music has to be MP3; cover art comes from the file itself or from `cover.jpg` / `folder.jpg` in the same folder.

## Video
Copy MP4 files to `ms0:/VIDEO` and open **Media > Video**. The PSP's own decoder only handles H.264 Main or Baseline up to 720 x 480 with AAC sound, so most downloads and phone recordings have to be converted first. Files it cannot play stay in the list with a note.

To convert with [HandBrake](https://handbrake.fr/) (free, for Mac, Windows, and Linux):
1. In HandBrake, choose **Presets > Import** and pick `Lintang-PSP.json`. It is in both release ZIPs and in [`extras/`](extras/).
2. Open your film, choose the **Lintang PSP** preset, and start.
3. Copy the new MP4 to `ms0:/VIDEO`.

If a video does not play, please attach `VIDEO.LOG` to your issue. It is next to `VIDEO.PBP`. Subtitles are not supported yet.

## Web
Open **Media > Web**. You need the Wi-Fi switch on and a connection saved in the PSP's Network Settings. Close the browser to come back to Lintang.

The PSP's browser dates from the 2000s and cannot open many modern https pages. Searches, addresses you type, and https bookmarks therefore go through [TrexFind](http://www.trexfind.com/), a third-party service that turns pages into simple HTML. It sees what you search for and open, and the connection is not encrypted, so do not type passwords or anything private. To open a page directly, type `http://` in front.

To add bookmarks, create `WEB.TXT` next to `EBOOT.PBP` (or `VBOOT.PBP`), one per line, up to 20:

```
The Old Net | http://theoldnet.com/
My site | example.com
```

To search with another site, add a line named `search` with the start of its search address:

```
search | http://wiby.me/?q=
```

If you have installed [Tilefinch](https://github.com/stjanovitz/tilefinch), a newer community browser, in `PSP/GAME/TILEFINCH`, it appears in the list too. It needs a PSP with 64 MB of memory, so it does not run on the PSP-1000. It is a separate project and not included here.

## Language
Press **START** and change the first row (globe icon). All text lives in `src/lang.h`, and translation fixes are welcome. Titles written in kanji are shown by file name.

## Your own sounds
Create a `SOUND` folder next to `EBOOT.PBP` and add 16-bit PCM WAV files named `nav`, `ok`, `back`, `boot`, `enter`, `tab`, or `music`.

## Tested on
A real PSP running ARK-4, and the PPSSPP emulator. The PSP browser has been opened from the Web screen on a real PSP; searching through TrexFind has only been tested in the emulator and a desktop browser so far. The video player has played 360p MP4 files smoothly on a real PSP-1000; other sizes have only been tested in the emulator. PRO and ME have not been tested yet. If something goes wrong, open an [issue](../../issues) with your PSP model, custom firmware, launcher version, and what happened.

## Build from source
Install the [pspdev](https://github.com/pspdev/pspdev) toolchain, install the JPEG library with `psp-pacman -S jpeg` if it is not there yet, then run:

```sh
make
make -C HOMEKEY
make -C WEB
make -C VIDEO
```

This gives you `EBOOT.PBP`, `HOMEKEY/homekey.prx`, `WEB/EBOOT.PBP`, and `VIDEO/EBOOT.PBP`. Put all four in `PSP/GAME/LINTANG/`, renaming the last three to `HOMEKEY.PRX`, `WEB.PBP`, and `VIDEO.PBP`. The files in `data/` are ready to use; the scripts that made them are in `assets/`.

## License
MIT, see [LICENSE](LICENSE). Other components: [THIRD-PARTY.md](THIRD-PARTY.md).

This is a fan project, not affiliated with or endorsed by Sony. PSP, PS5, and PlayStation are trademarks of Sony Interactive Entertainment. This repository contains no games, firmware, logos, or sounds from Sony.
