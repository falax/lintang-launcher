#pragma once
#include <psptypes.h>
#include "gfx_data.h"
typedef struct { void *px; short tw, th, w, h, bw, f16, lin; } Img; // bw: buffer width in pixels, f16: 5650 instead of 8888, lin: not swizzled

// gfx.c
extern void (*gfx_overlay)(void); void gfx_init(void); void gfx_begin(void); void gfx_end(void); void blend(int add);
void swizzle(unsigned char *out, const unsigned char *in, int wb, int h);
u32 rgba(int r, int g, int b, float a);
void spr(Spr s, float x, float y, float w, float h, u32 c); void sprc(Spr s, float cx, float cy, float d, u32 c); void icon(Spr s, int x, int y, u32 c);
void beam(float x, float y, float ang, float len, float w0, u32 c);
void rrect(float x, float y, float w, float h, float r, u32 c); void rrect2(float x, float y, float w, float h, float r, u32 top, u32 bottom); void rline(float x, float y, float w, float h, float r, float th, u32 c);
void rpoint(float x, float y, float w, float h, float r, float t, float *px, float *py);
void grad(float x, float y, float w, float h, u32 tl, u32 tr, u32 bl, u32 br);
void full(const Img *m, float zoom, float a, int lum);
void rimg(const Img *m, float x, float y, float w, float h, float r, float crop, u32 c);
void photo(const Img *m, float cx, float cy, float scale, float ang, float a);
int utf8(const char **s); int glyph(int c); float textw(int f, const char *s);
void text(int f, float x, float y, const char *s, u32 c, float maxw); void textc(int f, float cx, float y, const char *s, u32 c); void textr(int f, float rx, float y, const char *s, u32 c);

// snd.c
enum { S_NAV, S_OK, S_BACK, S_BOOT, S_ENTER, S_TAB, S_N };
void snd_init(void); void sfx(int id); void snd_stop(void);
extern volatile int musicVol, musicOpen, sfxOn; // targets 0..256; musicOpen = low-pass amount, 256 = fully open

// games.c
enum { G_ISO, G_UMD, G_PSN, G_PS1, G_HB };
typedef struct {
	char path[256], name[96], id[16]; int type, old; u64 size; u32 last;
	u32 icoOff, icoLen, picOff, picLen; Img ico; volatile int icoState; // 0 not read, 1 ready, 2 none
} Game;
#define MAXG 300
typedef struct { Img im; volatile int game, state; } Hero; // state 0 free, 1 loading, 2 ready
#define NHERO 4
extern Game *games[MAXG]; extern volatile int nGames, scanDone, heroWant, heroCur, heroPrev, icoWant;
extern Hero heroes[NHERO]; extern char appDir[256]; 
typedef struct { int sfx, music, sort, shortBoot, lang, shuffle, repeat; } Cfg; extern Cfg cfg;
void games_start(const char *self); void cfg_save(void); void mark_played(Game *g); int launch(Game *g); int run_homebrew(const char *file, char *args, int len); extern char selfPath[256]; int have_cfw(void);

// media.c
#define MAXP 600
#define MAXT 500
#define NTHUMB 32
typedef struct { char path[256]; int name; u32 time; } Photo; // name: offset of the file name inside path
typedef struct { char path[256], title[96], artist[64]; u32 size, tag, artOff, artLen; volatile int meta; } Track;
typedef struct { Img im; volatile int photo, state; volatile u32 seen; } Thumb; // state 0 empty, 1 loading, 2 ready, 3 failed
typedef struct { Img im; volatile int photo, state, use; } View;               // use: on screen, hands off
typedef struct { Img im, wash; volatile int track, state, use; } Art;
extern Photo *photos; extern Track *tracks; extern Thumb thumbs[NTHUMB]; extern View views[2]; extern Art arts[2]; extern volatile u32 frameNo;
extern volatile int nPhotos, nTracks, scanWant, scanState[3], viewWant, artWant, metaWant, thumbWant; // scanState: 0 not yet, 1 busy, 2 done; [0] photos, [1] music, [2] films
int media_work(void);

// player.c
#define RINGN 32768
extern short ring[RINGN * 2]; extern volatile u32 ringW, ringR; extern volatile int ringRate, plTrack, plPaused, plShuffle, plRepeat; // plRepeat 0 off, 1 all, 2 one
extern volatile int plLevel; void pl_count(int n); int pl_pos(void); int pl_len(void); void pl_play(int i); void pl_toggle(void); void pl_next(int d); void pl_seek(int d);

// web.c
#define MAXMARK 24
typedef struct { char name[48], url[256]; } Mark;
extern Mark marks[MAXMARK]; extern int nMarks; extern char tilefinch[64];
int osk_open(const char *desc, const char *start); int osk_poll(char *out, int cap); void web_setup(void); int web_ready(int own); int web_go(const char *url); void web_search_url(const char *q, char *o, int cap); void web_fix_url(const char *s, char *o, int cap, int typed); extern char searchName[40];

// video.c
#define MAXV 200
typedef struct { char path[256], title[96]; int pos, len, w, h, why, mute; volatile int meta; } Video; // seconds; why: reason it cannot play (mp4.h)
extern Video *videos; extern volatile int nVideos, vidWant; int vid_name(const char *n); void vid_sorted(void); void vid_meta(Video *v); int vid_ready(void); int vid_go(const Video *v, int from);
