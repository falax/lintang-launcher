# Lintang Launcher

Launcher untuk PSP dengan tampilan bergaya konsol modern. Tekan tombol HOME di layar pembuka dan langsung masuk ke beranda, tanpa layar pilih profil.

*A PS5-inspired game launcher for the Sony PSP (custom firmware required). Interface languages: English, Indonesian, Japanese, Spanish, Turkish.*

![Demo](docs/demo.gif)

## Fitur
- Animasi pembuka, transisi beranda, dan latar yang mengikuti game terpilih
- Membaca ISO, CSO, ZSO, homebrew, PSN, PS1, dan UMD (sampai 300 judul)
- Tab Game dan Homebrew, halaman Koleksi, dan urutan terakhir dimainkan
- Lima bahasa: English, Indonesia, 日本語, Español, Türkçe
- Musik latar dan efek suara yang bisa diganti dengan WAV sendiri

| Beranda | Koleksi | Pengaturan |
|---|---|---|
| ![](docs/beranda.png) | ![](docs/koleksi.png) | ![](docs/pengaturan.png) |

Game di gambar adalah contoh fiktif.

## Syarat
PSP dengan custom firmware (ARK-4, PRO, atau ME).

## Pasang
1. Unduh `Lintang-Launcher.zip` dari [halaman Releases](../../releases/latest).
2. Salin folder `PSP` ke Memory Stick, gabungkan dengan yang sudah ada.
3. Di PSP, buka **Game > Memory Stick > Lintang Launcher**.

Game dibaca dari `ms0:/ISO` dan `ms0:/PSP/GAME`. Untuk menjadikannya launcher bawaan ARK-4, pakai `Lintang-Default-ARK4.zip` dan ikuti `BACA-DULU.txt` di dalamnya.

## Tombol
| Tombol | Fungsi |
|---|---|
| HOME | Masuk dari layar pembuka; di beranda: keluar ke XMB |
| Kiri / Kanan | Pilih game |
| X / O | Mainkan / kembali |
| L / R | Tab Game / Homebrew |
| START | Pengaturan |

## Status pengujian
Diuji di emulator PPSSPP. Laporan dari PSP asli sangat membantu: tulis di [Issues](../../issues) tipe PSP, custom firmware, versi launcher, dan apa yang terjadi.

## Bahasa
Ganti di **START > baris pertama (ikon bola dunia)**. Semua teks ada di `src/lang.h`; perbaikan terjemahan sangat diterima. Judul game berhuruf kanji ditampilkan dengan nama file.

## Suara sendiri
Buat folder `SOUND` di samping `EBOOT.PBP`, isi dengan WAV PCM 16-bit bernama `nav`, `ok`, `back`, `boot`, `enter`, `tab`, atau `music`.

## Membangun dari kode sumber
Pasang toolchain [pspdev](https://github.com/pspdev/pspdev), lalu:

```sh
make
make -C HOMEKEY
```

Hasilnya `EBOOT.PBP` dan `HOMEKEY/homekey.prx`. Taruh keduanya di `PSP/GAME/LINTANG/` dan ganti nama yang kedua menjadi `HOMEKEY.PRX`. Aset di `data/` sudah jadi; pembuatnya ada di `assets/`.

## Lisensi
MIT, lihat [LICENSE](LICENSE). Komponen lain: [THIRD-PARTY.md](THIRD-PARTY.md).

Proyek penggemar, tidak berafiliasi dengan atau didukung oleh Sony. PSP, PS5, dan PlayStation adalah merek dagang Sony Interactive Entertainment. Repositori ini tidak berisi game, firmware, logo, atau suara milik Sony.
