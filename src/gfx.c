#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <math.h>
#include <string.h>
#include "app.h"

static unsigned int __attribute__((aligned(16))) list[65536 * 2];
static unsigned int __attribute__((aligned(16))) clut[256];
static unsigned char __attribute__((aligned(16))) sprSw[256 * 256], fontSw[512 * FONT_TH], jpSw0[512 * JP_TH0], jpSw1[512 * JP_TH1];
extern unsigned char bin_spr[], bin_font[], bin_jp0[], bin_jp1[];
typedef struct { float u, v; u32 c; float x, y, z; } V;
typedef struct { u32 c; float x, y, z; } VC;
#define VT (GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D)
#define VCT (GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D)

static const void *bound; static float iw = 1, ih = 1; static int texOn = -1, addMode = -1;
static unsigned char cpmap[0x180];

void swizzle(unsigned char *out, const unsigned char *in, int wb, int h) {
	int bx = wb / 16, by = h / 8, j, i, k;
	for (j = 0; j < by; j++) for (i = 0; i < bx; i++) {
		const unsigned char *s = in + j * 8 * wb + i * 16;
		for (k = 0; k < 8; k++, s += wb, out += 16) memcpy(out, s, 16);
	}
}
void gfx_init(void) {
	int i;
	for (i = 0; i < 256; i++) clut[i] = ((u32)i << 24) | 0xFFFFFF;
	swizzle(sprSw, bin_spr, 256, 256); swizzle(fontSw, bin_font, 512, FONT_TH); swizzle(jpSw0, bin_jp0, 512, JP_TH0); swizzle(jpSw1, bin_jp1, 512, JP_TH1);
	memset(cpmap, 255, sizeof cpmap);
	for (i = 0; i < NCHARS; i++) if (CHARS[i] < 0x180) cpmap[CHARS[i]] = i;
	sceKernelDcacheWritebackInvalidateAll();
	sceGuInit(); sceGuStart(GU_DIRECT, list);
	sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512); sceGuDispBuffer(480, 272, (void *)0x88000, 512); sceGuDepthBuffer((void *)0x110000, 512);
	sceGuOffset(2048 - 240, 2048 - 136); sceGuViewport(2048, 2048, 480, 272); sceGuDepthRange(65535, 0);
	sceGuScissor(0, 0, 480, 272); sceGuEnable(GU_SCISSOR_TEST);
	sceGuDisable(GU_DEPTH_TEST); sceGuDepthMask(GU_TRUE); sceGuDisable(GU_CULL_FACE); sceGuDisable(GU_LIGHTING);
	sceGuShadeModel(GU_SMOOTH); sceGuEnable(GU_BLEND); sceGuEnable(GU_CLIP_PLANES);
	ScePspFMatrix4 id, o; memset(&id, 0, sizeof id); id.x.x = id.y.y = id.z.z = id.w.w = 1; o = id;
	o.x.x = 2.f / 480; o.y.y = -2.f / 272; o.z.z = -1; o.w.x = -1; o.w.y = 1;
	sceGuSetMatrix(GU_PROJECTION, &o); sceGuSetMatrix(GU_VIEW, &id); sceGuSetMatrix(GU_MODEL, &id); sceGuSetMatrix(GU_TEXTURE, &id);
	sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA); sceGuTexFilter(GU_LINEAR, GU_LINEAR); sceGuTexWrap(GU_CLAMP, GU_CLAMP);
	sceGuClutMode(GU_PSM_8888, 0, 0xFF, 0); sceGuClutLoad(32, clut);
	sceGuFinish(); sceGuSync(0, 0);
	sceDisplayWaitVblankStart(); sceGuDisplay(GU_TRUE);
}
void gfx_begin(void) {
	sceGuStart(GU_DIRECT, list); bound = 0; texOn = addMode = -1;
	sceGuClearColor(0xFF000000); sceGuClear(GU_COLOR_BUFFER_BIT); blend(0);
}
void gfx_end(void) { sceGuFinish(); sceGuSync(0, 0); sceDisplayWaitVblankStart(); sceGuSwapBuffers(); }
void blend(int add) {
	if (add == addMode) return;
	addMode = add;
	if (add) sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_FIX, 0, 0xFFFFFF); else sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
}
static void texture(int on) { if (on != texOn) { texOn = on; if (on) sceGuEnable(GU_TEXTURE_2D); else sceGuDisable(GU_TEXTURE_2D); } }
static void bindT8(const void *p, int w, int h) { texture(1); if (bound == p) return; bound = p; sceGuTexMode(GU_PSM_T8, 0, 0, 1); sceGuTexImage(0, w, h, w, p); iw = 1.f / w; ih = 1.f / h; }
static void bindImg(const Img *m) { texture(1); if (bound == m->px) return; bound = m->px; sceGuTexMode(m->f16 ? GU_PSM_5650 : GU_PSM_8888, 0, 0, 1); sceGuTexImage(0, m->tw, m->th, m->bw, m->px); iw = 1.f / m->tw; ih = 1.f / m->th; }
static void q(float x, float y, float w, float h, float u0, float v0, float u1, float v1, u32 c) {
	V *v = sceGuGetMemory(2 * sizeof(V));
	v[0].u = u0 * iw; v[0].v = v0 * ih; v[0].c = c; v[0].x = x; v[0].y = y; v[0].z = 0;
	v[1].u = u1 * iw; v[1].v = v1 * ih; v[1].c = c; v[1].x = x + w; v[1].y = y + h; v[1].z = 0;
	sceGuDrawArray(GU_SPRITES, VT, 2, 0, v);
}
u32 rgba(int r, int g, int b, float a) { int A = (int)(a * 255 + .5f); if (A < 0) A = 0; if (A > 255) A = 255; return (u32)r | ((u32)g << 8) | ((u32)b << 16) | ((u32)A << 24); }
#define HID(c) (((c) >> 24) == 0)
void spr(Spr s, float x, float y, float w, float h, u32 c) { if (HID(c)) return; bindT8(sprSw, 256, 256); float e = w == s.w && h == s.h ? 0 : .5f; q(x, y, w, h, s.x + e, s.y + e, s.x + s.w - e, s.y + s.h - e, c); }
void sprc(Spr s, float cx, float cy, float d, u32 c) { spr(s, cx - d / 2, cy - d / 2, d, d, c); }
void icon(Spr s, int x, int y, u32 c) { spr(s, x, y, s.w, s.h, c); }
void beam(float x, float y, float ang, float len, float w0, u32 c) { // a quad swinging from its apex
	if (HID(c)) return;
	bindT8(sprSw, 256, 256);
	float dx = sinf(ang), dy = cosf(ang), nx = dy, ny = -dx; Spr s = BEAM; V *v = sceGuGetMemory(4 * sizeof(V)); int i;
	for (i = 0; i < 4; i++) {
		int far_ = i >> 1, side = i & 1; float hw = (side ? 1 : -1) * w0;
		v[i].u = (s.x + (side ? s.w - .5f : .5f)) * iw; v[i].v = (s.y + (far_ ? s.h - .5f : .5f)) * ih; v[i].c = c;
		v[i].x = x + dx * len * far_ + nx * hw * (far_ ? 1 : .55f); v[i].y = y + dy * len * far_ + ny * hw * (far_ ? 1 : .55f); v[i].z = 0;
	}
	sceGuDrawArray(GU_TRIANGLE_STRIP, VT, 4, 0, v);
}
void nine(Spr s, float r, float x, float y, float w, float h, u32 c) {
	if (HID(c)) return;
	bindT8(sprSw, 256, 256);
	float X[4] = {x, x + r, x + w - r, x + w}, Y[4] = {y, y + r, y + h - r, y + h};
	float U[4] = {s.x, s.x + r, s.x + s.w - r, s.x + s.w}, T[4] = {s.y, s.y + r, s.y + s.h - r, s.y + s.h}; int i, j;
	for (j = 0; j < 3; j++) for (i = 0; i < 3; i++) if (X[i + 1] > X[i] && Y[j + 1] > Y[j]) q(X[i], Y[j], X[i + 1] - X[i], Y[j + 1] - Y[j], U[i], T[j], U[i + 1], T[j + 1], c);
}
void grad(float x, float y, float w, float h, u32 tl, u32 tr, u32 bl, u32 br) {
	VC *v = sceGuGetMemory(4 * sizeof(VC)); u32 c[4] = {tl, tr, bl, br}; int i;
	texture(0);
	for (i = 0; i < 4; i++) { v[i].c = c[i]; v[i].x = x + (i & 1) * w; v[i].y = y + (i >> 1) * h; v[i].z = 0; }
	sceGuDrawArray(GU_TRIANGLE_STRIP, VCT, 4, 0, v);
}
void full(const Img *m, float zoom, float a, int lum) { // whole screen, drawn in strips so the texture cache keeps up
	if (!m || !m->px || a <= .003f) return;
	bindImg(m); float w = 480 * zoom, h = 272 * zoom, x0 = 240 - w / 2, y0 = 136 - h / 2; int i, n = m->w >= 256 ? 15 : 1;
	float e = n == 1 ? .5f : 0;
	for (i = 0; i < n; i++) { // strip edges sit on whole pixels, so translucent strips never overlap
		float a0 = i ? floorf(x0 + w * i / n) : x0, a1 = i < n - 1 ? floorf(x0 + w * (i + 1) / n) : x0 + w;
		q(a0, y0, a1 - a0, h, e + (a0 - x0) / w * (m->w - 2 * e), e, e + (a1 - x0) / w * (m->w - 2 * e), m->h - e, rgba(lum, lum, lum, a));
	}
}
void rimg(const Img *m, float x, float y, float w, float h, float r, float crop, u32 c) { // rounded image; crop 1 = centre square
	static const float K[5][2] = {{0, 1}, {.383f, .924f}, {.707f, .707f}, {.924f, .383f}, {1, 0}};
	if (HID(c) || w < 1) return;
	V *v = sceGuGetMemory(22 * sizeof(V)); int i, k, n = 1; bindImg(m);
	float uw = m->w * (1 - crop * (1 - 80.f / 144)), u0 = (m->w - uw) / 2;
	v[0].x = x + w / 2; v[0].y = y + h / 2;
	for (k = 0; k < 4; k++) for (i = 0; i < 5; i++) {
		const float *p = K[k & 1 ? 4 - i : i]; float px, py;
		float s = (k == 0 || k == 1) ? 1 : -1, t = (k == 0 || k == 3) ? -1 : 1;
		px = s > 0 ? x + w - r + r * p[0] : x + r - r * p[0]; py = t < 0 ? y + r - r * p[1] : y + h - r + r * p[1];
		v[n].x = px; v[n].y = py; n++;
	}
	v[n] = v[1]; n++;
	for (i = 0; i < n; i++) { v[i].z = 0; v[i].c = c; v[i].u = (u0 + .5f + (v[i].x - x) / w * (uw - 1)) * iw; v[i].v = (.5f + (v[i].y - y) / h * (m->h - 1)) * ih; }
	sceGuDrawArray(GU_TRIANGLE_FAN, VT, n, 0, v);
}
// ---- text -------------------------------------------------------------------------------------
int utf8(const char **s) {
	const unsigned char *p = (const unsigned char *)*s; int c = *p++, n = 0;
	if (c >= 0xF0) { c &= 7; n = 3; } else if (c >= 0xE0) { c &= 15; n = 2; } else if (c >= 0xC0) { c &= 31; n = 1; }
	while (n-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 63);
	*s = (const char *)p; return c;
}
#define JP 1000 // glyph indices from here on are Japanese
int glyph(int c) {
	int lo = 0, hi = NJP - 1, i; if (c < 0x180) return cpmap[c] == 255 ? -1 : cpmap[c];
	while (lo <= hi) { i = (lo + hi) / 2; if (JPCH[i] == c) return JP + i; if (JPCH[i] < c) lo = i + 1; else hi = i - 1; }
	for (i = NCHARS - 1; i > 0 && CHARS[i] > 0x180; i--) if (CHARS[i] == c) return i;
	return -1;
}
static const Glyph *gl(int f, int g) { return g >= JP ? &JFONTS[f].g[g - JP] : &FONTS[f].g[g]; }
float textw(int f, const char *s) { int w = 0; while (*s) { int g = glyph(utf8(&s)); if (g >= 0) w += gl(f, g)->adv; } return w / 16.f; }
void text(int f, float x, float y, const char *s, u32 c, float maxw) {
	if (HID(c)) return;
	const Font *F = &FONTS[f]; int cut = maxw > 0 && textw(f, s) > maxw, dots = glyph(0x2026); float x0 = x, lim = maxw - F->g[dots].adv / 16.f;
	while (*s) {
		int g = glyph(utf8(&s)); if (g < 0) continue;
		const Glyph *G = gl(f, g);
		if (cut && x - x0 + G->adv / 16.f > lim) { g = dots; G = &F->g[g]; s = ""; }
		int jp = g >= JP, h = jp ? JFONTS[f].h : F->h, dy = jp ? F->asc - JFONTS[f].asc : 0;
		if (!jp) bindT8(fontSw, 512, FONT_TH); else if (f == F_L) bindT8(jpSw1, 512, JP_TH1); else bindT8(jpSw0, 512, JP_TH0);
		if (G->w) q(floorf(x + G->ox + .5f), y + dy, G->w, h, G->x, G->y, G->x + G->w, G->y + h, c);
		x += G->adv / 16.f;
	}
}
void textc(int f, float cx, float y, const char *s, u32 c) { text(f, floorf(cx - textw(f, s) / 2), y, s, c, 0); }
void textr(int f, float rx, float y, const char *s, u32 c) { text(f, floorf(rx - textw(f, s)), y, s, c, 0); }
