# Komponen pihak ketiga

Kode Lintang Launcher memakai lisensi MIT (lihat `LICENSE`). Komponen berikut memakai lisensinya masing-masing. Teks lengkapnya ada di folder `licenses/`.

| Komponen | Dipakai untuk | Lisensi |
|---|---|---|
| [PSPSDK](https://github.com/pspdev/pspsdk) | Pustaka sistem PSP | BSD |
| [newlib](https://github.com/pspdev/newlib) | Pustaka standar C | BSD dan sejenisnya |
| [pthread-embedded](https://github.com/pspdev/pthread-embedded) | Ditautkan otomatis oleh toolchain | LGPL |
| [stb_image](https://github.com/nothings/stb) | Membaca gambar PNG | MIT / domain publik |
| [Figtree](https://github.com/erikdkennedy/figtree) | Font huruf Latin | SIL OFL 1.1 |
| [Noto Sans JP](https://github.com/notofonts/noto-cjk) | Font huruf Jepang | SIL OFL 1.1 |

pthread-embedded ditautkan secara statis. Seluruh kode sumber launcher ada di repositori ini, sehingga siapa pun bisa membangun ulang program dengan versi pustaka tersebut yang sudah diubah.
