#pragma once
#include <psptypes.h>
#include "gfx_data.h"
typedef struct { void *px; short tw, th, w, h, bw, f16; } Img; // bw: buffer width in pixels, f16: 5650 instead of 8888

// gfx.c
void gfx_init(void); void gfx_begin(void); void gfx_end(void); void blend(int add);
void swizzle(unsigned char *out, const unsigned char *in, int wb, int h);
u32 rgba(int r, int g, int b, float a);
void spr(Spr s, float x, float y, float w, float h, u32 c); void sprc(Spr s, float cx, float cy, float d, u32 c); void icon(Spr s, int x, int y, u32 c);
void beam(float x, float y, float ang, float len, float w0, u32 c);
void nine(Spr s, float r, float x, float y, float w, float h, u32 c);
void grad(float x, float y, float w, float h, u32 tl, u32 tr, u32 bl, u32 br);
void full(const Img *m, float zoom, float a, int lum);
void rimg(const Img *m, float x, float y, float w, float h, float r, float crop, u32 c);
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
typedef struct { int sfx, music, sort, shortBoot, lang; } Cfg; extern Cfg cfg;
void games_start(const char *self); void cfg_save(void); void mark_played(Game *g); int launch(Game *g); int have_cfw(void);
