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
X(T_NEEDCFW,    "Custom firmware is required (ARK-4, PRO or ME).", "Perlu custom firmware (ARK-4, PRO, atau ME).", "カスタムファームウェアが必要です (ARK-4, PRO, ME)", "Se necesita custom firmware (ARK-4, PRO o ME).", "Özel yazılım gerekli (ARK-4, PRO veya ME).") \
X(T_CANTRUN,    "This game could not be started.", "Game ini tidak bisa dijalankan.", "このゲームを起動できませんでした", "No se pudo iniciar este juego.", "Bu oyun başlatılamadı.")
#define X(id, ...) id,
enum { STRINGS(X) T_COUNT };
#undef X
extern const char *const TR[T_COUNT][LANGS];
#define _(id) (TR[id][cfg.lang])
