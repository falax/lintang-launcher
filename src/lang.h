// UI text. One line per string, columns in the order of enum LANG. UTF-8.
// After adding characters outside Latin, run assets/gen_gfx.py so the font sheets pick them up.
#pragma once
enum { L_EN, L_ID, L_JA, L_ES, L_TR, LANGS };
#define STRINGS(X) \
X(T_PRESS_PS,   "Press the PS (HOME) button.", "Tekan tombol PS (HOME).", "PS(HOME)ボタンを押してください", "Pulsa el botón PS (HOME).", "PS (HOME) tuşuna bas.") \
X(T_PRESS_X,    "Press × to start.", "Tekan tombol × untuk mulai.", "×ボタンでスタート", "Pulsa × para empezar.", "Başlamak için × tuşuna bas.") \
X(T_GAMES,      "Games", "Game", "ゲーム", "Juegos", "Oyunlar") \
X(T_HOMEBREW,   "Homebrew", "Homebrew", "自作ソフト", "Homebrew", "Homebrew") \
X(T_LIBRARY,    "Library", "Koleksi", "ライブラリー", "Biblioteca", "Kitaplık") \
X(T_LIB_GAMES,  "Game library", "Koleksi game", "ゲームライブラリー", "Biblioteca de juegos", "Oyun kitaplığı") \
X(T_LIB_HB,     "Homebrew library", "Koleksi homebrew", "自作ソフトライブラリー", "Biblioteca de homebrew", "Homebrew kitaplığı") \
X(T_PLAY,       "Play", "Mainkan", "プレイ", "Jugar", "Oyna") \
X(T_LASTPLAYED, "Last played", "Terakhir main", "前回のプレイ", "Última partida", "Son oynama") \
X(T_SIZE,       "Size", "Ukuran", "サイズ", "Tamaño", "Boyut") \
X(T_LOCATION,   "Location", "Lokasi", "保存先", "Ubicación", "Konum") \
X(T_MS,         "Memory Stick", "Memory Stick", "Memory Stick", "Memory Stick", "Memory Stick") \
X(T_INTERNAL,   "System storage", "Memori internal", "本体ストレージ", "Memoria interna", "Dahili bellek") \
X(T_UMDDRIVE,   "UMD drive", "Drive UMD", "UMDドライブ", "Unidad UMD", "UMD sürücüsü") \
X(T_DISC,       "Disc", "Disk", "ディスク", "Disco", "Disk") \
X(T_NEVER,      "Never", "Belum pernah", "未プレイ", "Nunca", "Hiç") \
X(T_TODAY,      "Today", "Hari ini", "今日", "Hoy", "Bugün") \
X(T_YESTERDAY,  "Yesterday", "Kemarin", "昨日", "Ayer", "Dün") \
X(T_DAYS,       "%d days ago", "%d hari lalu", "%d日前", "Hace %d días", "%d gün önce") \
X(T_MONTHS,     "%d months ago", "%d bulan lalu", "%dか月前", "Hace %d meses", "%d ay önce") \
X(T_PSPGAME,    "PSP game", "Game PSP", "PSPゲーム", "Juego de PSP", "PSP oyunu") \
X(T_NOGAMES,    "No games yet", "Belum ada game", "ゲームがありません", "Aún no hay juegos", "Henüz oyun yok") \
X(T_NOHB,       "No homebrew yet", "Belum ada homebrew", "自作ソフトがありません", "Aún no hay homebrew", "Henüz homebrew yok") \
X(T_NGAMES,     "Games: %d", "%d game tersimpan", "ゲーム: %d本", "Juegos: %d", "%d oyun") \
X(T_NHB,        "Homebrew: %d", "%d homebrew tersimpan", "自作ソフト: %d本", "Homebrew: %d", "%d homebrew") \
X(T_OPENALL,    "View all", "Buka semua", "すべて見る", "Ver todo", "Tümünü gör") \
X(T_COPYISO,    "Copy ISO or CSO files to ms0:/ISO", "Salin file ISO atau CSO ke ms0:/ISO", "ISOまたはCSOを ms0:/ISO にコピーしてください", "Copia archivos ISO o CSO en ms0:/ISO", "ISO veya CSO dosyalarını ms0:/ISO içine kopyala") \
X(T_COPYHB,     "Copy the folders to ms0:/PSP/GAME", "Salin foldernya ke ms0:/PSP/GAME", "フォルダーを ms0:/PSP/GAME にコピーしてください", "Copia las carpetas en ms0:/PSP/GAME", "Klasörleri ms0:/PSP/GAME içine kopyala") \
X(T_BACK,       "Back", "Kembali", "戻る", "Atrás", "Geri") \
X(T_CHANGE,     "Change", "Ubah", "変更", "Cambiar", "Değiştir") \
X(T_SETTINGS,   "Settings", "Pengaturan", "設定", "Ajustes", "Ayarlar") \
X(T_LANGUAGE,   "Language", "Bahasa", "言語", "Idioma", "Dil") \
X(T_LANGNAME,   "English", "Bahasa Indonesia", "日本語", "Español", "Türkçe") \
X(T_SFX,        "Sound effects", "Efek suara", "効果音", "Efectos de sonido", "Ses efektleri") \
X(T_MUSIC,      "Background music", "Musik latar", "BGM", "Música de fondo", "Arka plan müziği") \
X(T_SORT,       "Sort games by", "Urutkan game", "並べ替え", "Ordenar juegos", "Oyunları sırala") \
X(T_BOOTANIM,   "Opening animation", "Animasi pembuka", "オープニング", "Animación inicial", "Açılış animasyonu") \
X(T_ABOUT,      "About", "Tentang", "このアプリについて", "Acerca de", "Hakkında") \
X(T_EXITXMB,    "Exit to XMB", "Keluar ke XMB", "XMBに戻る", "Salir al XMB", "XMB'ye dön") \
X(T_ON,         "On", "Nyala", "オン", "Activado", "Açık") \
X(T_OFF,        "Off", "Mati", "オフ", "Desactivado", "Kapalı") \
X(T_BYNAME,     "Name", "Nama", "名前", "Nombre", "Ad") \
X(T_BYRECENT,   "Last played", "Terakhir dimainkan", "最近プレイした順", "Últimos jugados", "Son oynanan") \
X(T_FULL,       "Full", "Lengkap", "フル", "Completa", "Tam") \
X(T_SHORT,      "Short", "Singkat", "ショート", "Corta", "Kısa") \
X(T_ABOUTTEXT,  "Made for the PSP, with original art and sound.", "Dibuat khusus untuk PSP. Aset dan suaranya orisinal.", "PSP専用に制作。素材と音はすべてオリジナルです。", "Hecho para PSP, con arte y sonido originales.", "PSP için yapıldı. Görseller ve sesler özgün.") \
X(T_EXITQ,      "Exit to XMB?", "Keluar ke XMB?", "XMBに戻りますか？", "¿Salir al XMB?", "XMB'ye dönülsün mü?") \
X(T_EXIT,       "Exit", "Keluar", "はい", "Salir", "Çık") \
X(T_CANCEL,     "Cancel", "Batal", "キャンセル", "Cancelar", "İptal") \
X(T_MEDIA,      "Media", "Media", "メディア", "Multimedia", "Medya") \
X(T_GALLERY,    "Gallery", "Galeri", "ギャラリー", "Galería", "Galeri") \
X(T_MUSICAPP,   "Music", "Musik", "ミュージック", "Música", "Müzik") \
X(T_NPHOTOS,    "Photos: %d", "%d foto", "写真: %d枚", "Fotos: %d", "%d fotoğraf") \
X(T_NTRACKS,    "Songs: %d", "%d lagu", "曲: %d曲", "Canciones: %d", "%d şarkı") \
X(T_NOPHOTOS,   "No photos yet", "Belum ada foto", "写真がありません", "Aún no hay fotos", "Henüz fotoğraf yok") \
X(T_NOTRACKS,   "No music yet", "Belum ada musik", "曲がありません", "Aún no hay música", "Henüz müzik yok") \
X(T_COPYPHOTO,  "Copy JPG or PNG files to ms0:/PICTURE", "Salin file JPG atau PNG ke ms0:/PICTURE", "JPGまたはPNGを ms0:/PICTURE にコピーしてください", "Copia archivos JPG o PNG en ms0:/PICTURE", "JPG veya PNG dosyalarını ms0:/PICTURE içine kopyala") \
X(T_COPYMP3,    "Copy MP3 files to ms0:/MUSIC", "Salin file MP3 ke ms0:/MUSIC", "MP3を ms0:/MUSIC にコピーしてください", "Copia archivos MP3 en ms0:/MUSIC", "MP3 dosyalarını ms0:/MUSIC içine kopyala") \
X(T_SEARCHING,  "Looking for files...", "Mencari file...", "ファイルを検索中...", "Buscando archivos...", "Dosyalar aranıyor...") \
X(T_OPEN,       "Open", "Buka", "開く", "Abrir", "Aç") \
X(T_NOWPLAYING, "Now playing", "Sedang diputar", "再生中", "Reproduciendo", "Şimdi çalıyor") \
X(T_PAUSED,     "Paused", "Dijeda", "一時停止中", "En pausa", "Duraklatıldı") \
X(T_PLAYSONG,   "Play", "Putar", "再生", "Reproducir", "Çal") \
X(T_PAUSE,      "Pause", "Jeda", "一時停止", "Pausa", "Duraklat") \
X(T_ROTATE,     "Rotate", "Putar", "回転", "Girar", "Döndür") \
X(T_ZOOM,       "Zoom", "Zoom", "ズーム", "Zoom", "Yakınlaştır") \
X(T_SLIDESHOW,  "Slideshow", "Slideshow", "スライドショー", "Presentación", "Slayt gösterisi") \
X(T_SHUFFLE,    "Shuffle", "Acak", "シャッフル", "Aleatorio", "Karıştır") \
X(T_REPEAT,     "Repeat", "Ulang", "リピート", "Repetir", "Tekrarla") \
X(T_BADPHOTO,   "This photo could not be opened.", "Foto ini tidak bisa dibuka.", "この写真を開けませんでした", "No se pudo abrir esta foto.", "Bu fotoğraf açılamadı.") \
X(T_WEB,        "Web", "Web", "ウェブ", "Web", "Web") \
X(T_WEBSUB,     "Open web pages over Wi-Fi", "Buka halaman web lewat Wi-Fi", "Wi-Fiでウェブページを開く", "Abre páginas web por Wi-Fi", "Wi-Fi ile web sayfalarını aç") \
X(T_SEARCHWEB,  "Search the web", "Cari di web", "ウェブを検索", "Buscar en la web", "Web'de ara") \
X(T_ADDRESS,    "Enter an address", "Ketik alamat", "アドレスを入力", "Escribir una dirección", "Adres gir") \
X(T_MODERN,     "Modern browser", "Browser modern", "最新ブラウザー", "Navegador moderno", "Modern tarayıcı") \
X(T_OLDWEB,     "The PSP browser is old, so modern pages go through trexfind.com.", "Browser PSP sudah tua, jadi halaman modern dibuka lewat trexfind.com.", "PSPのブラウザーは古いため、最新のページはtrexfind.com経由で開きます。", "El navegador de PSP es antiguo: las páginas modernas pasan por trexfind.com.", "PSP tarayıcısı eski, modern sayfalar trexfind.com üzerinden açılır.") \
X(T_WLANOFF,    "Turn on the PSP's Wi-Fi switch first.", "Nyalakan dulu sakelar Wi-Fi di PSP.", "先にPSPの無線LANスイッチを入れてください", "Activa primero el interruptor Wi-Fi de la PSP.", "Önce PSP'nin Wi-Fi anahtarını aç.") \
X(T_WEBFAIL,    "The browser could not start (%s).", "Browser gagal dibuka (%s).", "ブラウザーを起動できません (%s)", "No se pudo abrir el navegador (%s).", "Tarayıcı açılamadı (%s).") \
X(T_NOHELPER,   "WEB.PBP is missing from the Lintang folder.", "WEB.PBP tidak ada di folder Lintang.", "LintangフォルダーにWEB.PBPがありません", "Falta WEB.PBP en la carpeta de Lintang.", "Lintang klasöründe WEB.PBP yok.") \
X(T_VIDEO,      "Video", "Video", "ビデオ", "Vídeo", "Video") \
X(T_NVIDEOS,    "%d videos", "%d video", "%d本", "%d vídeos", "%d video") \
X(T_NOVIDEOS,   "No videos yet", "Belum ada video", "ビデオがありません", "Aún no hay vídeos", "Henüz video yok") \
X(T_COPYMP4,    "Copy MP4 files to ms0:/VIDEO", "Salin file MP4 ke ms0:/VIDEO", "MP4ファイルをms0:/VIDEOにコピーしてください", "Copia archivos MP4 en ms0:/VIDEO", "MP4 dosyalarını ms0:/VIDEO içine kopyala") \
X(T_SCREEN,     "Zoom", "Penuhi layar", "ズーム", "Ampliar", "Yakınlaştır") \
X(T_SEEKHINT,   "< > 10 s    L / R 1 min", "< > 10 dtk    L / R 1 mnt", "< > 10秒    L / R 1分", "< > 10 s    L / R 1 min", "< > 10 sn    L / R 1 dk") \
X(T_RESUME,     "Resume", "Lanjutkan", "続きから", "Reanudar", "Devam et") \
X(T_RESTART,    "From the start", "Dari awal", "最初から", "Desde el principio", "Baştan") \
X(T_LEFTAT,     "Stopped at %s", "Berhenti di %s", "%sまで再生", "Detenido en %s", "%s konumunda durdu") \
X(T_WATCHED,    "Watched", "Sudah ditonton", "視聴済み", "Visto", "İzlendi") \
X(T_LENGTH,     "Length", "Durasi", "長さ", "Duración", "Süre") \
X(T_PICTURE,    "Picture", "Gambar", "解像度", "Imagen", "Görüntü") \
X(T_NOSOUND,    "The sound of this video cannot play.", "Suara video ini tidak bisa diputar.", "このビデオの音声は再生できません", "El sonido de este vídeo no se puede reproducir.", "Bu videonun sesi oynatılamıyor.") \
X(T_CONVERT,    "Convert it for PSP first", "Perlu dikonversi dulu untuk PSP", "PSP用に変換してください", "Conviértelo antes para PSP", "Önce PSP için dönüştür") \
X(T_WHYFORMAT,  "The PSP cannot decode this format.", "PSP tidak bisa membaca format ini.", "PSPはこの形式を再生できません", "La PSP no puede leer este formato.", "PSP bu biçimi okuyamıyor.") \
X(T_WHYBIG,     "The picture is too large for the PSP.", "Resolusinya terlalu besar untuk PSP.", "解像度がPSPには大きすぎます", "La imagen es demasiado grande para la PSP.", "Görüntü PSP için çok büyük.") \
X(T_WHYBROKEN,  "This file is damaged or incomplete.", "File ini rusak atau tidak lengkap.", "ファイルが壊れています", "El archivo está dañado o incompleto.", "Dosya bozuk veya eksik.") \
X(T_VIDEOFAIL,  "The video could not play (%s).", "Video gagal diputar (%s).", "ビデオを再生できません (%s)", "No se pudo reproducir el vídeo (%s).", "Video oynatılamadı (%s).") \
X(T_NOPLAYER,   "VIDEO.PBP is missing from the Lintang folder.", "VIDEO.PBP tidak ada di folder Lintang.", "LintangフォルダーにVIDEO.PBPがありません", "Falta VIDEO.PBP en la carpeta de Lintang.", "Lintang klasöründe VIDEO.PBP yok.") \
X(T_NEEDCFW,    "Custom firmware is required (ARK-4, PRO or ME).", "Perlu custom firmware (ARK-4, PRO, atau ME).", "カスタムファームウェアが必要です (ARK-4, PRO, ME)", "Se necesita custom firmware (ARK-4, PRO o ME).", "Özel yazılım gerekli (ARK-4, PRO veya ME).") \
X(T_CANTRUN,    "This game could not be started.", "Game ini tidak bisa dijalankan.", "このゲームを起動できませんでした", "No se pudo iniciar este juego.", "Bu oyun başlatılamadı.")
#define X(id, ...) id,
enum { STRINGS(X) T_COUNT };
#undef X
extern const char *const TR[T_COUNT][LANGS];
#define _(id) (TR[id][cfg.lang])
