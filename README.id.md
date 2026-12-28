# Lintang Launcher

Launcher untuk PSP dengan tampilan bergaya PS5. Tekan tombol HOME di layar pembuka dan langsung masuk ke beranda, tanpa layar pilih profil.

[English](README.md) | **Bahasa Indonesia**

![Demo](docs/demo.gif)

## Fitur
- Animasi pembuka, transisi beranda, dan latar yang mengikuti game terpilih
- Membaca ISO, CSO, ZSO, homebrew, PSN, PS1, dan UMD (sampai 300 judul)
- Tab Media berisi galeri foto dan pemutar MP3 yang tetap jalan sambil memilih game
- Pemutar video MP4: lompat, penuhi layar, dan lanjut dari bagian terakhir
- Layar Web: cari, ketik alamat, atau buka bookmark di browser bawaan PSP
- Tab Game dan Homebrew, halaman Koleksi, dan urutan terakhir dimainkan
- Lima bahasa: English, Indonesia, 日本語, Español, Türkçe
- Musik latar dan efek suara yang bisa diganti dengan WAV sendiri

| Beranda | Koleksi | Pengaturan |
|---|---|---|
| ![](docs/beranda.png) | ![](docs/koleksi.png) | ![](docs/pengaturan.png) |

| Galeri | Musik |
|---|---|
| ![](docs/galeri.png) | ![](docs/musik.png) |

| Video | Web |
|---|---|
| ![](docs/video.id.png) | ![](docs/web.id.png) |

Game, foto, lagu, dan video di gambar adalah contoh fiktif.

## Syarat
PSP dengan custom firmware (ARK-4, PRO, atau ME).

## Pasang
1. Unduh `Lintang-Launcher.zip` dari [halaman Releases](../../releases/latest).
2. Salin folder `PSP` ke Memory Stick, gabungkan dengan yang sudah ada.
3. Di PSP, buka **Game > Memory Stick > Lintang Launcher**.

Game dibaca dari `ms0:/ISO` dan `ms0:/PSP/GAME`, foto dari `ms0:/PICTURE`, `ms0:/PSP/PHOTO`, dan `ms0:/DCIM`, musik dari `ms0:/MUSIC` dan `ms0:/PSP/MUSIC`, serta video dari `ms0:/VIDEO`, `ms0:/PSP/VIDEO`, dan `ms0:/MP_ROOT`. Untuk menjadikannya launcher bawaan ARK-4, pakai `Lintang-Default-ARK4.zip` dan ikuti `BACA-DULU.txt` di dalamnya.

## Tombol
| Tombol | Fungsi |
|---|---|
| HOME | Masuk dari layar pembuka; di beranda: keluar ke XMB |
| Kiri / Kanan | Pilih game |
| X / O | Mainkan / kembali |
| L / R | Pindah tab |
| SELECT | Putar / jeda musik dari beranda |
| START | Pengaturan |

**Foto:** Kiri / Kanan untuk foto lain, X untuk zoom, L / R untuk zoom halus, tombol arah untuk bergeser, Segitiga untuk memutar, START untuk slideshow.

**Musik:** X putar atau jeda, L / R lagu sebelumnya atau berikutnya, Kiri / Kanan lompat 10 detik, Segitiga acak, Kotak ulang.

**Video:** X jeda, Kiri / Kanan lompat 10 detik, L / R lompat 1 menit, Kotak penuhi layar, O kembali.

Foto bisa JPG, PNG, atau BMP. PNG besar dan JPG progresif besar mungkin tidak muat di memori PSP. Foto HEIC dari iPhone perlu diubah ke JPG dulu. Musik harus MP3; sampul diambil dari filenya atau dari `cover.jpg` / `folder.jpg` di folder yang sama.

## Video
Salin file MP4 ke `ms0:/VIDEO`, lalu buka **Media > Video**. Dekoder PSP hanya bisa H.264 Main atau Baseline sampai 720 x 480 dengan suara AAC, jadi kebanyakan video unduhan dan rekaman HP harus dikonversi dulu. File yang tidak bisa diputar tetap muncul di daftar dengan keterangan.

Cara konversi dengan [HandBrake](https://handbrake.fr/) (gratis, untuk Mac, Windows, dan Linux):
1. Di HandBrake, pilih **Presets > Import**, lalu pilih `Lintang-PSP.json`. File itu ada di kedua ZIP rilis dan di [`extras/`](extras/).
2. Buka videonya, pilih preset **Lintang PSP**, lalu mulai.
3. Salin MP4 hasilnya ke `ms0:/VIDEO`.

Kalau ada video yang gagal, lampirkan `VIDEO.LOG` di Issue. File itu ada di samping `VIDEO.PBP`. Subtitle belum didukung.

## Web
Buka **Media > Web**. Sakelar Wi-Fi harus menyala dan koneksi sudah tersimpan di Network Settings PSP. Tutup browser untuk kembali ke Lintang.

Browser PSP dibuat pada era 2000-an, jadi banyak halaman https zaman sekarang tidak bisa dibuka. Karena itu pencarian, alamat yang diketik, dan bookmark https dibuka lewat [TrexFind](http://www.trexfind.com/), layanan pihak ketiga yang mengubah halaman menjadi HTML sederhana. Mereka bisa melihat apa yang kamu cari dan buka, dan koneksinya tidak terenkripsi, jadi jangan mengetik kata sandi atau hal pribadi. Untuk membuka halaman secara langsung, ketik `http://` di depannya.

Untuk menambah bookmark, buat `WEB.TXT` di samping `EBOOT.PBP` (atau `VBOOT.PBP`), satu per baris, paling banyak 20:

```
The Old Net | http://theoldnet.com/
Situsku | example.com
```

Untuk mencari dengan situs lain, tambahkan baris bernama `search` berisi awal alamat pencariannya:

```
search | http://wiby.me/?q=
```

Kalau [Tilefinch](https://github.com/stjanovitz/tilefinch), browser baru buatan komunitas, terpasang di `PSP/GAME/TILEFINCH`, ia ikut muncul di daftar. Tilefinch butuh PSP dengan memori 64 MB, jadi tidak jalan di PSP-1000. Itu proyek terpisah dan tidak disertakan di sini.

## Status pengujian
Sudah diuji di PSP asli dengan ARK-4 dan di emulator PPSSPP. Browser PSP sudah berhasil dibuka dari layar Web di PSP asli; pencarian lewat TrexFind baru diuji di emulator dan browser komputer. Pemutar video sudah lancar memutar MP4 360p di PSP-1000 asli; ukuran lain baru diuji di emulator. PRO dan ME belum diuji. Kalau ada masalah, tulis di [Issues](../../issues): tipe PSP, custom firmware, versi launcher, dan apa yang terjadi.

## Bahasa
Ganti di **START > baris pertama (ikon bola dunia)**. Semua teks ada di `src/lang.h`; perbaikan terjemahan sangat diterima. Judul game berhuruf kanji ditampilkan dengan nama file.

## Suara sendiri
Buat folder `SOUND` di samping `EBOOT.PBP`, isi dengan WAV PCM 16-bit bernama `nav`, `ok`, `back`, `boot`, `enter`, `tab`, atau `music`.

## Membangun dari kode sumber
Pasang toolchain [pspdev](https://github.com/pspdev/pspdev), tambahkan pustaka JPEG dengan `psp-pacman -S jpeg` kalau belum ada, lalu:

```sh
make
make -C HOMEKEY
make -C WEB
make -C VIDEO
```

Hasilnya `EBOOT.PBP`, `HOMEKEY/homekey.prx`, `WEB/EBOOT.PBP`, dan `VIDEO/EBOOT.PBP`. Taruh keempatnya di `PSP/GAME/LINTANG/`, ganti nama tiga yang terakhir menjadi `HOMEKEY.PRX`, `WEB.PBP`, dan `VIDEO.PBP`. Aset di `data/` sudah jadi; pembuatnya ada di `assets/`.

## Lisensi
MIT, lihat [LICENSE](LICENSE). Komponen lain: [THIRD-PARTY.md](THIRD-PARTY.md).

Proyek penggemar, tidak berafiliasi dengan atau didukung oleh Sony. PSP, PS5, dan PlayStation adalah merek dagang Sony Interactive Entertainment. Repositori ini tidak berisi game, firmware, logo, atau suara milik Sony.
