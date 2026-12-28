# Third-party components

Lintang Launcher itself is under the MIT license (see `LICENSE`). The components below keep their own licenses. The full texts are in `licenses/`.

| Component | Used for | License |
|---|---|---|
| [PSPSDK](https://github.com/pspdev/pspsdk) | PSP system libraries | BSD |
| [newlib](https://github.com/pspdev/newlib) | C standard library | BSD and similar |
| [pthread-embedded](https://github.com/pspdev/pthread-embedded) | Linked in by the toolchain | LGPL |
| [stb_image](https://github.com/nothings/stb) | Reading PNG and BMP images | MIT / public domain |
| [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo) | Reading JPEG photos | IJG and BSD |
| [minimp3](https://github.com/lieff/minimp3) | Playing MP3 files | CC0 |
| [Tilefinch](https://github.com/stjanovitz/tilefinch) | The way `VIDEO/codec.c` talks to the PSP's video and audio decoders is adapted from it | MIT |
| [Figtree](https://github.com/erikdkennedy/figtree) | Latin font | SIL OFL 1.1 |
| [Noto Sans JP](https://github.com/notofonts/noto-cjk) | Japanese font | SIL OFL 1.1 |

This software is based in part on the work of the Independent JPEG Group.

pthread-embedded is linked statically. The complete source of the launcher is in this repository, so anyone can rebuild it with a modified version of that library.
