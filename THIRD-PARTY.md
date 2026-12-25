# Third-party components

Lintang Launcher itself is under the MIT license (see `LICENSE`). The components below keep their own licenses. The full texts are in `licenses/`.

| Component | Used for | License |
|---|---|---|
| [PSPSDK](https://github.com/pspdev/pspsdk) | PSP system libraries | BSD |
| [newlib](https://github.com/pspdev/newlib) | C standard library | BSD and similar |
| [pthread-embedded](https://github.com/pspdev/pthread-embedded) | Linked in by the toolchain | LGPL |
| [stb_image](https://github.com/nothings/stb) | Reading PNG images | MIT / public domain |
| [Figtree](https://github.com/erikdkennedy/figtree) | Latin font | SIL OFL 1.1 |
| [Noto Sans JP](https://github.com/notofonts/noto-cjk) | Japanese font | SIL OFL 1.1 |

pthread-embedded is linked statically. The complete source of the launcher is in this repository, so anyone can rebuild it with a modified version of that library.
