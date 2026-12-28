#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psploadexec_kernel.h>
#include <pspumd.h>
#include <pspsdk.h>
#include <psprtc.h>
#include <psputility_sysparam.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <malloc.h>
#include "app.h"
#include "lang.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_LINEAR
#define STBI_MAX_DIMENSIONS 8192
#include "stb_image.h"

int sctrlKernelLoadExecVSHWithApitype(int apitype, const char *file, struct SceKernelLoadExecVSHParam *param);
int sctrlHENGetVersion(void); void sctrlSESetUmdFile(char *file); void sctrlSESetBootConfFileIndex(int index); void sctrlSESetDiscType(int type);

Game *games[MAXG]; volatile int nGames, scanDone, heroWant = -1, heroCur = -1, heroPrev = -1, icoWant = -1;
Hero heroes[NHERO]; char appDir[256]; char selfPath[256]; Cfg cfg = {1, 1, 0, 0, L_EN, 0, 1};

// ---- random access into .iso / .cso / .zso ------------------------------------------------------
typedef struct { SceUID fd; int kind, align; u32 bsz, have; unsigned char *blk, *tmp; } Src;
static u32 rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static int at(SceUID fd, s64 off, void *b, int n) { if (sceIoLseek(fd, off, PSP_SEEK_SET) != off) return -1; return sceIoRead(fd, b, n); }
static int lz4(const unsigned char *s, int n, unsigned char *d, int cap) {
	const unsigned char *e = s + n; unsigned char *o = d, *oe = d + cap;
	while (s < e) {
		int t = *s++, l = t >> 4, b;
		if (l == 15) do { if (s >= e) return -1; b = *s++; l += b; } while (b == 255);
		if (l > e - s) l = e - s;
		if (l > oe - o) l = oe - o;
		memcpy(o, s, l); o += l; s += l;
		if (o >= oe || e - s < 2) break;
		int off = s[0] | s[1] << 8; s += 2; if (!off || off > o - d) return -1;
		l = t & 15; if (l == 15) do { if (s >= e) return -1; b = *s++; l += b; } while (b == 255);
		l += 4; while (l-- && o < oe) { *o = o[-off]; o++; }
	}
	return o - d;
}
static int src_open(Src *s, const char *path) {
	unsigned char h[24]; memset(s, 0, sizeof *s); s->have = ~0u;
	if ((s->fd = sceIoOpen(path, PSP_O_RDONLY, 0)) < 0) return -1;
	if (at(s->fd, 0, h, 24) == 24 && (!memcmp(h, "CISO", 4) || !memcmp(h, "ZISO", 4))) {
		s->kind = h[0] == 'C' ? 1 : 2; s->bsz = rd32(h + 16); s->align = h[21];
		if (h[20] > 1 || s->bsz < 2048 || s->bsz > 65536 || (s->bsz & (s->bsz - 1)) || s->align > 11) { sceIoClose(s->fd); return -1; }
		s->blk = malloc(s->bsz); s->tmp = malloc(s->bsz * 2 + 4096);
		if (!s->blk || !s->tmp) { free(s->blk); free(s->tmp); sceIoClose(s->fd); return -1; }
	}
	return 0;
}
static void src_close(Src *s) { sceIoClose(s->fd); free(s->blk); free(s->tmp); }
static int src_read(Src *s, u32 off, void *out, int n) {
	unsigned char *o = out; int left = n;
	if (!s->kind) return at(s->fd, off, out, n);
	while (left > 0) {
		u32 b = off / s->bsz, in = off % s->bsz; int k = s->bsz - in; if (k > left) k = left;
		if (s->have != b) {
			unsigned char ix[8]; if (at(s->fd, 24 + (s64)b * 4, ix, 8) != 8) return -1;
			u32 a = rd32(ix), z = rd32(ix + 4); s64 p = (s64)(a & 0x7FFFFFFF) << s->align; int len = (int)(((s64)(z & 0x7FFFFFFF) << s->align) - p), got; s->have = ~0u;
			if (len <= 0 || len > (int)s->bsz * 2 + 4096) return -1;
			if (a >> 31) { if (at(s->fd, p, s->blk, s->bsz) <= 0) return -1; }
			else {
				if ((len = at(s->fd, p, s->tmp, len)) <= 0) return -1;
				got = s->kind == 1 ? stbi_zlib_decode_noheader_buffer((char *)s->blk, s->bsz, (char *)s->tmp, len) : lz4(s->tmp, len, s->blk, s->bsz);
				if (got <= 0) return -1;
			}
			s->have = b;
		}
		memcpy(o, s->blk + in, k); o += k; off += k; left -= k;
	}
	return n;
}
static int iso_find(Src *s, u32 lba, u32 size, const char *name, u32 *olba, u32 *osize) {
	static unsigned char sec[2048]; u32 i; int nl = strlen(name);
	if (size > 65536) size = 65536;
	for (i = 0; i < size; i += 2048) {
		if (src_read(s, (lba + i / 2048) * 2048, sec, 2048) != 2048) return 0;
		int p = 0; while (p < 2048 - 33 && sec[p]) {
			int l = sec[p + 32]; const char *nm = (char *)sec + p + 33;
			if (p + 33 + l <= 2048 && l >= nl && !strncasecmp(nm, name, nl) && (l == nl || nm[nl] == ';')) { *olba = rd32(sec + p + 2); *osize = rd32(sec + p + 10); return 1; }
			p += sec[p];
		}
	}
	return 0;
}
// ---- PARAM.SFO ----------------------------------------------------------------------------------
static int sfo(const unsigned char *b, int n, const char *key, char *out, int cap) {
	if (n < 20 || rd32(b) != 0x46535000) return 0;
	u32 kt = rd32(b + 8), dt = rd32(b + 12), c = rd32(b + 16), i;
	for (i = 0; i < c && 20 + i * 16 + 16 <= (u32)n; i++) {
		const unsigned char *e = b + 20 + i * 16; u32 k = kt + (e[0] | e[1] << 8), len = rd32(e + 4), o = dt + rd32(e + 12);
		if (k >= (u32)n || o >= (u32)n || strncmp((char *)b + k, key, n - k)) continue;
		if (len > n - o) len = n - o;
		if (len > (u32)cap - 1) len = cap - 1;
		memcpy(out, b + o, len); out[len] = 0; return 1;
	}
	return 0;
}
static void clean(Game *g, const char *fallback) { // one line, and only if the font can draw most of it
	char *w = g->name; const char *r = g->name; int bad = 0, all = 0; // a missing CJK character means the title would read wrong, so use the file name
	while (*r) { const char *a = r; int c = utf8(&r); all++; if (c == '\n' || c == '\r' || c == '\t') { *w++ = ' '; continue; } if (glyph(c) < 0) { bad += c >= 0x2E80 ? 1000 : 1; continue; } while (a < r) *w++ = *a++; }
	*w = 0;
	if (!all || bad * 3 > all) { snprintf(g->name, sizeof g->name, "%s", fallback); char *d = strrchr(g->name, '.'); if (d && d > g->name) *d = 0; }
}
static u32 played(const char *path);
static void add(Game *g) { if (nGames < MAXG) { g->last = played(g->path); games[nGames] = g; nGames++; } else free(g); }
static int self(const char *p) { return !strcasecmp(p, selfPath); }

static void add_iso(const char *path, const char *fname, const char *shortp, u64 size) {
	Src s; unsigned char *b = malloc(4096); u32 l, z, gl, gz, a, n; Game *g = 0;
	if (!b) return;
	if (src_open(&s, path) < 0) { free(b); return; }
	if (src_read(&s, 16 * 2048, b, 2048) == 2048 && !memcmp(b + 1, "CD001", 5)) {
		l = rd32(b + 156 + 2); z = rd32(b + 156 + 10);
		if (iso_find(&s, l, z, "PSP_GAME", &gl, &gz) && (g = memalign(16, sizeof *g))) {
			memset(g, 0, sizeof *g); g->type = G_ISO; g->size = size; snprintf(g->path, sizeof g->path, "%s", shortp);
			if (iso_find(&s, gl, gz, "PARAM.SFO", &a, &n)) { int k = n > 4096 ? 4096 : n; if (src_read(&s, a * 2048, b, k) == k) { sfo(b, k, "TITLE", g->name, sizeof g->name); sfo(b, k, "DISC_ID", g->id, sizeof g->id); } }
			if (iso_find(&s, gl, gz, "ICON0.PNG", &a, &n)) { g->icoOff = a * 2048; g->icoLen = n; }
			if (iso_find(&s, gl, gz, "PIC1.PNG", &a, &n)) { g->picOff = a * 2048; g->picLen = n; }
			if (iso_find(&s, gl, gz, "SYSDIR", &a, &n)) g->old = iso_find(&s, a, n, "EBOOT.OLD", &l, &z);
			clean(g, fname); add(g);
		}
	}
	src_close(&s); free(b);
}
static int add_pbp(const char *path, const char *dir) {
	unsigned char h[40]; char cat[8] = ""; SceIoStat st; SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0); Game *g;
	if (fd < 0) return 0;
	if (self(path) || !(g = memalign(16, sizeof *g))) { sceIoClose(fd); return 1; }
	memset(g, 0, sizeof *g); g->type = G_HB; snprintf(g->path, sizeof g->path, "%s", path);
	if (sceIoGetstat(path, &st) >= 0) g->size = st.st_size;
	if (sceIoRead(fd, h, 40) == 40 && !memcmp(h, "\0PBP", 4)) {
		u32 o[8]; int i; for (i = 0; i < 8; i++) o[i] = rd32(h + 8 + i * 4);
		int n = o[1] - o[0]; if (n > 0 && n <= 65536) { unsigned char *b = malloc(n); if (b) { if (at(fd, o[0], b, n) == n) { sfo(b, n, "TITLE", g->name, sizeof g->name); sfo(b, n, "DISC_ID", g->id, sizeof g->id); sfo(b, n, "CATEGORY", cat, sizeof cat); } free(b); } }
		if (o[2] > o[1]) { g->icoOff = o[1]; g->icoLen = o[2] - o[1]; }
		if (o[5] > o[4]) { g->picOff = o[4]; g->picLen = o[5] - o[4]; }
		if (!strcmp(cat, "ME")) g->type = G_PS1; else if (!strcmp(cat, "EG")) g->type = G_PSN;
	}
	sceIoClose(fd); clean(g, dir); if (g->type == G_HB) g->id[0] = 0;
	add(g); return 1;
}
static int ext(const char *n, const char *e) { int a = strlen(n), b = strlen(e); return a > b && !strcasecmp(n + a - b, e); }
static void scan_iso(const char *dir, int depth) {
	SceUID d = sceIoDopen(dir); char p[512], sp[300]; static struct { u32 size; char s[16]; char l[1024]; } pri; // the driver's 8.3 names
	if (d < 0) return;
	SceIoDirent *e = memalign(64, sizeof *e); if (!e) { sceIoDclose(d); return; }
	for (;;) {
		memset(e, 0, sizeof *e); memset(&pri, 0, sizeof pri); pri.size = sizeof pri; e->d_private = (void *)&pri;
		if (sceIoDread(d, e) <= 0) break;
		if (e->d_name[0] == '.') continue;
		snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
		if (FIO_S_ISDIR(e->d_stat.st_mode)) { if (depth < 1 && strcasecmp(e->d_name, "VIDEO")) scan_iso(p, depth + 1); }
		else if (ext(e->d_name, ".iso") || ext(e->d_name, ".cso") || ext(e->d_name, ".zso")) {
			pri.s[15] = 0; snprintf(sp, sizeof sp, "%s/%s", dir, pri.s[0] && strlen(p) > 200 ? pri.s : e->d_name); add_iso(p, e->d_name, sp, e->d_stat.st_size);
		}
	}
	free(e); sceIoDclose(d);
}
static void scan_game(const char *dir, int depth) {
	SceUID d = sceIoDopen(dir); char p[512]; if (d < 0) return;
	SceIoDirent *e = memalign(64, sizeof *e); if (!e) { sceIoDclose(d); return; }
	for (;;) {
		memset(e, 0, sizeof *e); if (sceIoDread(d, e) <= 0) break;
		if (e->d_name[0] == '.' || !FIO_S_ISDIR(e->d_stat.st_mode) || !strcasecmp(e->d_name, "UPDATE")) continue;
		snprintf(p, sizeof p, "%s/%s/EBOOT.PBP", dir, e->d_name);
		if (!add_pbp(p, e->d_name) && depth < 1) { snprintf(p, sizeof p, "%s/%s", dir, e->d_name); scan_game(p, depth + 1); }
	}
	free(e); sceIoDclose(d);
}
static void *slurp(const char *path, int *n) {
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0); if (fd < 0) return 0;
	*n = (int)sceIoLseek(fd, 0, PSP_SEEK_END); void *b = *n > 0 && *n < 3 * 1024 * 1024 ? malloc(*n) : 0; if (b && at(fd, 0, b, *n) != *n) { free(b); b = 0; }
	sceIoClose(fd); return b;
}
static void scan_umd(void) {
	int n; unsigned char *b; Game *g; if (sceUmdCheckMedium() <= 0) return;
	sceUmdActivate(1, "disc0:"); if (sceUmdWaitDriveStatWithTimer(PSP_UMD_READY, 4000000) < 0) return;
	if (!(b = slurp("disc0:/PSP_GAME/PARAM.SFO", &n))) return;
	if ((g = memalign(16, sizeof *g))) { memset(g, 0, sizeof *g); g->type = G_UMD; strcpy(g->path, "disc0:"); sfo(b, n, "TITLE", g->name, sizeof g->name); sfo(b, n, "DISC_ID", g->id, sizeof g->id); g->icoLen = g->picLen = 1; clean(g, "UMD"); add(g); }
	free(b);
}
// ---- pictures -----------------------------------------------------------------------------------
static unsigned char *picture(Game *g, int pic, int *w, int *h) {
	u32 off = pic ? g->picOff : g->icoOff, len = pic ? g->picLen : g->icoLen; unsigned char *b = 0, *px; int n = len, c;
	if (!len) return 0;
	if (g->type == G_UMD) b = slurp(pic ? "disc0:/PSP_GAME/PIC1.PNG" : "disc0:/PSP_GAME/ICON0.PNG", &n);
	else if (len < 3 * 1024 * 1024 && (b = malloc(len))) {
		Src s; int ok = 0; if (src_open(&s, g->path) >= 0) { ok = src_read(&s, off, b, len) == (int)len; src_close(&s); }
		if (!ok) { free(b); b = 0; }
	}
	if (!b) return 0;
	px = stbi_load_from_memory(b, n, w, h, &c, 4); free(b); return px;
}
static void resample(const unsigned char *s, int sw, int sh, unsigned char *d, int dw, int dh, int stride, int mul) { // box filter, flattened on near-black
	int x, y, i, j;
	for (y = 0; y < dh; y++) for (x = 0; x < dw; x++) {
		int x0 = x * sw / dw, x1 = (x + 1) * sw / dw, y0 = y * sh / dh, y1 = (y + 1) * sh / dh, r = 0, g = 0, b = 0, n = 0; if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1;
		for (j = y0; j < y1; j++) for (i = x0; i < x1; i++) { const unsigned char *p = s + (j * sw + i) * 4; int a = p[3]; r += p[0] * a + 16 * (255 - a); g += p[1] * a + 16 * (255 - a); b += p[2] * a + 22 * (255 - a); n += 255; }
		unsigned char *o = d + y * stride + x * 4; o[0] = (r / n) * mul >> 8; o[1] = (g / n) * mul >> 8; o[2] = (b / n) * mul >> 8; o[3] = 255;
	}
}
static void load_icon(Game *g) {
	int w, h; unsigned char *p = picture(g, 0, &w, &h);
	if (p) {
		static const signed char BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; int x, y, small = nGames > 160, len = 144 * 80 * (small ? 2 : 4); // full icon resolution; big collections use 16-bit to save memory
		unsigned char *t = malloc(144 * 80 * 4), *o = memalign(16, len);
		if (t && o) {
			resample(p, w, h, t, 144, 80, 576, 256);
			if (small) for (y = 0; y < 80; y++) for (x = 0; x < 144; x++) {
				unsigned char *c = t + (y * 144 + x) * 4; int d = BAY[(y & 3) * 4 + (x & 3)], R = c[0] + d / 2, G = c[1] + d / 4, B = c[2] + d / 2; if (R > 255) R = 255; if (G > 255) G = 255; if (B > 255) B = 255;
				((unsigned short *)t)[y * 144 + x] = (R >> 3) | (G >> 2) << 5 | (B >> 3) << 11;
			}
			swizzle(o, t, small ? 288 : 576, 80); sceKernelDcacheWritebackRange(o, len); g->ico.tw = 256; g->ico.th = 128; g->ico.w = g->ico.bw = 144; g->ico.h = 80; g->ico.f16 = small; g->ico.px = o;
		} else free(o);
		free(t); stbi_image_free(p);
	}
	g->icoState = g->ico.px ? 1 : 2;
}
static void load_hero(int gi) {
	int i, k = -1, w, h; static int turn;
	for (i = 0; i < NHERO; i++) if (heroes[i].state == 2 && heroes[i].game == gi) return;
	for (i = 0; i < NHERO; i++) { int j = (turn + i) % NHERO; if (j != heroCur && j != heroPrev) { k = j; break; } }
	if (k < 0) return;
	turn = k + 1; Hero *H = &heroes[k]; H->state = 1; H->game = gi;
	if (!H->im.px && !(H->im.px = memalign(16, 512 * 272 * 4))) { H->state = 0; heroWant = -1; return; }
	unsigned char *t = malloc(512 * 272 * 4), *p = picture(games[gi], 1, &w, &h); if (!t) { stbi_image_free(p); H->state = 0; heroWant = -1; return; }
	if (p) { resample(p, w, h, t, 480, 272, 2048, 256); swizzle(H->im.px, t, 2048, 272); H->im.tw = H->im.bw = 512; H->im.th = 512; H->im.w = 480; H->im.h = 272; }
	else { // no artwork: a soft, darkened wash of the icon
		int x, y, c, r, n; memset(t, 0, 64 * 32 * 4 * 2); unsigned char *a = t, *b = t + 64 * 32 * 4;
		if ((p = picture(games[gi], 0, &w, &h))) resample(p, w, h, a, 64, 32, 256, 150); else for (y = 0; y < 32; y++) for (x = 0; x < 64; x++) { a[(y * 64 + x) * 4] = 40 - y / 3; a[(y * 64 + x) * 4 + 1] = 42 - y / 3; a[(y * 64 + x) * 4 + 2] = 58 - x / 3; a[(y * 64 + x) * 4 + 3] = 255; }
		for (n = 0; n < 6; n++) { int hz = !(n & 1), R = hz ? 6 : 4; unsigned char *S = hz ? a : b, *D = hz ? b : a;
			for (y = 0; y < 32; y++) for (x = 0; x < 64; x++) for (c = 0; c < 4; c++) { int s = 0; for (r = -R; r <= R; r++) { int xx = hz ? x + r : x, yy = hz ? y : y + r; xx = xx < 0 ? 0 : xx > 63 ? 63 : xx; yy = yy < 0 ? 0 : yy > 31 ? 31 : yy; s += S[(yy * 64 + xx) * 4 + c]; } D[(y * 64 + x) * 4 + c] = s / (2 * R + 1); } }
		swizzle(H->im.px, a, 256, 32); H->im.tw = H->im.bw = H->im.w = 64; H->im.th = H->im.h = 32;
	}
	sceKernelDcacheWritebackRange(H->im.px, 512 * 272 * 4); stbi_image_free(p); free(t); H->state = 2;
}
// ---- play history, settings ---------------------------------------------------------------------
static struct { u32 t; char p[256]; } hist[64]; static int nHist;
static u32 played(const char *p) { int i; for (i = 0; i < nHist; i++) if (!strcmp(hist[i].p, p)) return hist[i].t; return 0; }
static void cfg_load(void) {
	char f[300], l[400]; snprintf(f, sizeof f, "%sLINTANG.TXT", appDir); FILE *h = fopen(f, "r");
	if (!h) { // first run: follow the console language where we have it, otherwise English
		int sys = 1; sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &sys); cfg.lang = sys == PSP_SYSTEMPARAM_LANGUAGE_JAPANESE ? L_JA : sys == PSP_SYSTEMPARAM_LANGUAGE_SPANISH ? L_ES : L_EN; return;
	}
	cfg.lang = L_ID; // files from before 1.3 have no language line; those versions were Indonesian only
	while (fgets(l, sizeof l, h)) {
		int v; u32 t; char p[256]; l[strcspn(l, "\r\n")] = 0;
		if (sscanf(l, "sfx=%d", &v) == 1) cfg.sfx = !!v; else if (sscanf(l, "music=%d", &v) == 1) cfg.music = !!v; else if (sscanf(l, "sort=%d", &v) == 1) cfg.sort = !!v; else if (sscanf(l, "shortboot=%d", &v) == 1) cfg.shortBoot = !!v; else if (sscanf(l, "shuffle=%d", &v) == 1) cfg.shuffle = !!v; else if (sscanf(l, "repeat=%d", &v) == 1) cfg.repeat = v < 0 || v > 2 ? 1 : v; else if (sscanf(l, "lang=%d", &v) == 1) cfg.lang = v >= 0 && v < LANGS ? v : L_EN;
		else if (sscanf(l, "played=%lu %255[^\n]", (unsigned long *)&t, p) == 2 && nHist < 64) { hist[nHist].t = t; strcpy(hist[nHist].p, p); nHist++; }
	}
	fclose(h);
}
void cfg_save(void) {
	char f[300]; int i; snprintf(f, sizeof f, "%sLINTANG.TXT", appDir); FILE *h = fopen(f, "w"); if (!h) return;
	fprintf(h, "sfx=%d\nmusic=%d\nsort=%d\nshortboot=%d\nlang=%d\nshuffle=%d\nrepeat=%d\n", cfg.sfx, cfg.music, cfg.sort, cfg.shortBoot, cfg.lang, cfg.shuffle, cfg.repeat);
	for (i = 0; i < nHist; i++) fprintf(h, "played=%lu %s\n", (unsigned long)hist[i].t, hist[i].p);
	fclose(h);
}
void mark_played(Game *g) {
	ScePspDateTime d; time_t t = 0; int i; sceRtcGetCurrentClockLocalTime(&d); sceRtcGetTime_t(&d, &t); g->last = (u32)t;
	for (i = 0; i < nHist && strcmp(hist[i].p, g->path); i++);
	if (i == nHist) { if (nHist < 64) nHist++; else i = 63; }
	memmove(&hist[1], &hist[0], sizeof hist[0] * i); hist[0].t = g->last; snprintf(hist[0].p, sizeof hist[0].p, "%s", g->path); cfg_save();
}
int have_cfw(void) { return (sctrlHENGetVersion() & 0xFFFF0000) != 0x80020000; }
int run_homebrew(const char *file, char *args, int len) { // args: NUL separated, the first one is the file itself
	struct SceKernelLoadExecVSHParam p; memset(&p, 0, sizeof p); p.size = sizeof p; p.args = len; p.argp = args; p.key = "game"; return have_cfw() ? sctrlKernelLoadExecVSHWithApitype(strncmp(file, "ef0", 3) ? 0x141 : 0x152, file, &p) : 0x8002013A;
}
int launch(Game *g) {
	struct SceKernelLoadExecVSHParam p; memset(&p, 0, sizeof p); p.size = sizeof p; int ef = !strncmp(g->path, "ef0", 3), api; const char *f = g->path;
	p.argp = g->path; p.key = "game";
	if (!have_cfw()) return 0x8002013A;
	switch (g->type) {
	case G_ISO: api = ef ? 0x125 : 0x123; p.key = "umdemu"; p.argp = g->old ? "disc0:/PSP_GAME/SYSDIR/EBOOT.OLD" : "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN"; sctrlSESetDiscType(0x10); sctrlSESetBootConfFileIndex(3); sctrlSESetUmdFile(g->path); break;
	case G_UMD: api = 0x120; f = p.argp = "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN"; sctrlSESetDiscType(0x10); sctrlSESetBootConfFileIndex(0); sctrlSESetUmdFile(""); break;
	case G_PSN: api = ef ? 0x125 : 0x123; p.key = "umdemu"; p.argp = "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN"; sctrlSESetBootConfFileIndex(0); sctrlSESetUmdFile(""); break;
	case G_PS1: api = ef ? 0x155 : 0x144; p.key = "pops"; break;
	default: api = ef ? 0x152 : 0x141;
	}
	p.args = strlen(p.argp) + 1; return sctrlKernelLoadExecVSHWithApitype(api, f, &p);
}
// ---- background loader --------------------------------------------------------------------------
static int worker(SceSize a, void *b) {
	int i; pspSdkDisableFPUExceptions();
	scan_umd(); scan_iso("ms0:/ISO", 0); scan_game("ms0:/PSP/GAME", 0);
	SceUID ef = sceIoDopen("ef0:/"); if (ef >= 0) { sceIoDclose(ef); scan_iso("ef0:/ISO", 0); scan_game("ef0:/PSP/GAME", 0); }
	scanDone = 1;
	for (;;) {
		int w = heroWant, busy = 0, c = icoWant;
		if (w >= 0 && w < nGames) { load_hero(w); if (heroWant == w) heroWant = -1; busy = 1; }
		else if (c >= 0 && c < nGames && !games[c]->icoState) { load_icon(games[c]); busy = 1; }
		else if (media_work()) busy = 1;
		else for (i = 0; i < nGames; i++) if (!games[i]->icoState) { load_icon(games[i]); busy = 1; break; }
		if (!busy) sceKernelDelayThread(15000);
	}
	return 0;
}
void games_start(const char *me) {
	snprintf(selfPath, sizeof selfPath, "%s", me ? me : "ms0:/PSP/GAME/LINTANG/EBOOT.PBP"); strcpy(appDir, selfPath);
	char *s = strrchr(appDir, '/'); if (s) s[1] = 0;
	cfg_load(); SceUID t = sceKernelCreateThread("loader", worker, 0x30, 0x10000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
}
