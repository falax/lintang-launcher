// Lintang Launcher: boot scene -> press the PS button -> straight to the home screen.
#include <pspkernel.h>
#include <pspctrl.h>
#include <psppower.h>
#include <psprtc.h>
#include <pspimpose.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "app.h"
#include "mp4.h"
#include "lang.h"

PSP_MODULE_INFO("Lintang", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1536);

SceUID kuKernelLoadModule(const char *path, int flags, SceKernelLMOption *option);
extern unsigned char bin_bg[];
#define X(id, ...) {__VA_ARGS__},
const char *const TR[T_COUNT][LANGS] = {STRINGS(X)};
#undef X
#define PI 3.14159265f
#define ROWMAX 14
enum { BOOT, PROMPT, ENTER, HOME, GRID, SETTINGS, LAUNCH, GALLERY, PHOTO, MUSIC, WEB, VIDEO };
#define TABS 3 // games, homebrew, media
static int st = BOOT, pad, hit, homeKey, tab, topFocus, area, askExit, setSel; // area: 0 tiles, 1 play button, 2 top bar
static float t, dt = 1 / 60.f, clk, ht, rest, press, toastT; static char toast[160];
static volatile u32 __attribute__((aligned(64))) kflag[16]; static int kmod;
static Img bg = {0, 512, 512, 480, 272, 512, 0};
static int view[TABS][MAXG], nv[TABS], cur[TABS]; volatile u32 frameNo = 10; static float foc[ROWMAX + 1], heroA = 1, infoA, nameA, tabA;
static float gridY, gridF[MAXG], setY, leave; static int gridSel, next = -1; static Game *go;

static float cl(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float seg(float x, float a, float b) { return cl((x - a) / (b - a)); }
static float eo(float x) { x = 1 - cl(x); return 1 - x * x * x; }
static float eio(float x) { x = cl(x); return x * x * (3 - 2 * x); }
static float ap(float v, float to, float rate) { return v + (to - v) * (1 - expf(-rate * dt)); }
static float rnd(void) { static u32 s = 0x2545F491; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xFFFFFF) / 16777216.f; }
static u32 W(float a) { return rgba(255, 255, 255, a); }
static u32 K(float a) { return rgba(8, 9, 13, a); }
static void say(const char *s) { snprintf(toast, sizeof toast, "%s", s); toastT = 3.2f; }

// ---- the room: slate backdrop, swaying light beams, gold dust ------------------------------------
#define NP 130
static struct { float s, off, z, sp, ph, dx, dy, tw; int r, g, b; } P[NP];
static void dust_init(void) {
	int i; for (i = 0; i < NP; i++) {
		float g = (rnd() + rnd() + rnd() - 1.5f) / 1.5f, a = rnd() * 2 * PI, k = rnd();
		P[i].s = rnd(); P[i].off = g; P[i].z = rnd(); P[i].z = P[i].z * P[i].z * P[i].z; P[i].sp = .5f + rnd(); P[i].ph = rnd() * 6.28f; P[i].tw = .6f + rnd() * 1.6f; P[i].dx = cosf(a) * (.25f + rnd()); P[i].dy = sinf(a) * (.25f + rnd());
		if (k < .55f) { P[i].r = 255; P[i].g = 208; P[i].b = 148; } else if (k < .82f) { P[i].r = 246; P[i].g = 160; P[i].b = 116; } else { P[i].r = 255; P[i].g = 246; P[i].b = 232; }
	}
}
// burst: seconds since the dust appeared; density 0..1; a: overall alpha; lift: the surge after the button press
static void dust(float burst, float density, float a, float lift) {
	int i; if (a <= 0) return;
	blend(1);
	for (i = 0; i < NP; i++) {
		float vis = cl(density * NP - i), s = P[i].s + clk * .006f * P[i].sp + lift * .035f * P[i].sp; if (vis <= 0) continue;
		s -= floorf(s);
		float base = 172 + 34 * sinf(s * 6.0f + .55f) - 26 * s + 6 * sinf(clk * .35f + s * 9);
		float x = s * 520 - 20 + 5 * sinf(clk * .4f * P[i].sp + P[i].ph), y = base + P[i].off * (34 + 38 * fabsf(s - .45f)) + 5 * sinf(clk * .5f + P[i].ph * 2) - lift * 8 * P[i].sp;
		float m = eio(seg(burst, .5f, 3.2f)), e = 1 - expf(-2.6f * burst); // bloom outwards first, then settle into the ribbon
		if (m < 1) { float bx = 318 + P[i].dx * 190 * e, by = 118 + P[i].dy * 120 * e + burst * 6; x = bx + (x - bx) * m; y = by + (y - by) * m; }
		float d = 2.2f + P[i].z * 10, tw = .55f + .45f * sinf(clk * P[i].tw + P[i].ph), al = a * vis * tw * (d > 7 ? .42f : .95f) * cl(burst * 5) * cl(s * 12) * cl((1 - s) * 12);
		if (d > 7) sprc(BOKEH, x, y, d, rgba(P[i].r, P[i].g, P[i].b, al)); else { sprc(DOT, x, y, d + 1.4f, rgba(P[i].r, P[i].g, P[i].b, al)); if (d > 4) sprc(GLOW, x, y, d * 3.2f, rgba(P[i].r, P[i].g, P[i].b, al * .35f)); }
	}
	blend(0);
}
static void room(float a, float sweep) {
	static const float B[5][4] = {{-.10f, 34, 250, .20f}, {.12f, 44, 270, .24f}, {.34f, 30, 290, .20f}, {.60f, 40, 330, .15f}, {-.34f, 30, 220, .12f}}; int i;
	full(&bg, 1, a, 255); if (a < .02f) return;
	blend(1);
	for (i = 0; i < 5; i++) beam(58, -34, B[i][0] + .035f * sinf(clk * (.21f + .06f * i) + i * 2), B[i][2], B[i][1], rgba(168, 130, 116, a * B[i][3] * (.72f + .28f * sinf(clk * (.5f + .13f * i) + i * 1.7f))));
	if (sweep > 0 && sweep < 1) beam(118, -40, .98f - .10f * sweep, 560, 30, rgba(190, 158, 146, a * .34f * sinf(sweep * PI)));
	blend(0);
}
static void button(float cx, float cy, float pt, float a) { // pt: time inside one 3.4 s pulse
	float dim = 1 - .5f * seg(pt, 0, .08f) * (1 - seg(pt, .1f, .35f)), r = 39 + 9 * eo(pt / .45f), ra = pt < 3 ? cl(pt / .06f) * (1 - eio(seg(pt, .75f, 1.7f))) : 0, fl = seg(pt, .15f, .4f) * (1 - seg(pt, .5f, 1.2f));
	blend(1); sprc(RINGGLOW, cx, cy, r * 1.52f, rgba(255, 238, 224, a * ra * .55f)); sprc(GLOW, cx, cy, 66, rgba(255, 238, 224, a * fl * .55f)); blend(0);
	sprc(RING, cx, cy, r, W(a * ra)); if (pt > .15f && pt < 1.2f) sprc(RING, cx, cy, 27 + 8 * eo((pt - .15f) / .6f), W(a * fl * .7f));
	sprc(MARK, cx, cy, 22, W(a * dim)); sprc(DISC, cx, cy, 22, W(a * fl * .55f));
}
// ---- shared home pieces --------------------------------------------------------------------------
#define RAD(w, h) (.235f * ((w) < (h) ? (w) : (h))) // corner radius in proportion to the tile
static void frame(float x, float y, float w, float h, float r, float a) { // focus outline with a glint that travels round it
	rline(x, y, w, h, r, 1.6f, W(a * .94f)); float p = fmodf(clk * 150 / (2 * (w + h)), 2.2f), gx, gy; if (p > 1) return;
	rpoint(x + 1, y + 1, w - 2, h - 2, r - 1, p, &gx, &gy); blend(1); sprc(GLOW, gx, gy, 24, W(a * .55f)); blend(0);
}
static int rowN(void) { if (tab == 2) return 4; int n = nv[tab] < ROWMAX ? nv[tab] : ROWMAX; return n + 1; } // last tile opens the library
static Game *curGame(void) { return tab != 2 && cur[tab] < rowN() - 1 ? games[view[tab][cur[tab]]] : 0; }
static int sortKind; static int cmp(const void *a, const void *b) { Game *x = games[*(int *)a], *y = games[*(int *)b]; if (!sortKind && x->last != y->last) return x->last > y->last ? -1 : 1; return strcasecmp(x->name, y->name); }
static void build(void) { int i; nv[0] = nv[1] = 0; for (i = 0; i < nGames; i++) { int k = games[i]->type == G_HB; view[k][nv[k]++] = i; } sortKind = cfg.sort; qsort(view[0], nv[0], sizeof(int), cmp); qsort(view[1], nv[1], sizeof(int), cmp); }
static void reset_focus(void) { int i; for (i = 0; i <= ROWMAX; i++) foc[i] = i == cur[tab]; }
static void tile(Game *g, float x, float y, float w, float h, float crop, float a) {
	if (g && g->icoState == 1) rimg(&g->ico, x, y, w, h, RAD(w, h), crop, W(a));
	else { rrect(x, y, w, h, RAD(w, h), rgba(38, 41, 52, a * .92f)); Spr s = !g ? I_GRID : g->type == G_HB ? I_CODE : I_DISC; if (g && !g->icoState) a *= .35f + .25f * sinf(clk * 5); float d = 20 + 20 * cl((h - 36) / 61); spr(s, x + (w - d) / 2, y + (h - d) / 2, d, d, W(a * .9f)); }
}
static void size_str(u64 b, char *o) { if (b >= 1u << 30) sprintf(o, "%d%c%02d GB", (int)(b >> 30), cfg.lang == L_EN || cfg.lang == L_JA ? '.' : ',', (int)(((b & ((1 << 30) - 1)) * 100) >> 30)); else if (b >= 1 << 20) sprintf(o, "%d MB", (int)(b >> 20)); else sprintf(o, "%d KB", (int)(b >> 10)); }
static void when_str(u32 l, char *o) {
	ScePspDateTime d; time_t n = 0; if (!l) { strcpy(o, _(T_NEVER)); return; }
	sceRtcGetCurrentClockLocalTime(&d); sceRtcGetTime_t(&d, &n); int k = (int)((u32)n / 86400) - (int)(l / 86400);
	if (k <= 0) strcpy(o, _(T_TODAY)); else if (k == 1) strcpy(o, _(T_YESTERDAY)); else if (k < 60) sprintf(o, _(T_DAYS), k); else sprintf(o, _(T_MONTHS), k / 30);
}
static void eq(float x, float y, float h, float a) { // three little bars that dance with the music
	static float v[3]; int i; float l = plPaused ? 0 : cl(plLevel / 9000.f);
	for (i = 0; i < 3; i++) { v[i] = ap(v[i], plPaused ? .16f : .2f + .8f * l * (.55f + .45f * sinf(clk * (7 + i * 2.3f) + i * 2)), 14); rrect(x + i * 5, y + h * (1 - v[i]), 3, h * v[i] + .5f, 1.5f, W(a)); }
}
static void topbar(float a) {
	const char *N[TABS] = {_(T_GAMES), _(T_HOMEBREW), _(T_MEDIA)}; int i; float x = 42; char b[16]; ScePspDateTime d;
	for (i = 0; i < TABS; i++) { int f = i == tab; float w = textw(F_B, N[i]); if (area == 2 && topFocus == i && st == HOME) frame(x - 10, 5, w + 20, 22, 11, a); text(f ? F_B : F_M, x, 8, N[i], W(a * (f ? 1 : .62f)), 0); x += w + 24; }
	sceRtcGetCurrentClockLocalTime(&d); sprintf(b, "%02d:%02d", d.hour, d.minute); textr(F_M, 462, 8, b, W(a * .95f));
	int p = scePowerIsBatteryExist() ? scePowerGetBatteryLifePercent() : -1;
	if (p >= 0) { icon(BATT, 402, 11, W(a * .85f)); spr(WHITE, 404, 14, 13.4f * cl(p / 100.f), 5.4f, p < 15 ? rgba(255, 96, 80, a) : W(a * .9f)); if (scePowerIsBatteryCharging()) icon(I_BOLT, 382, 7, W(a * .8f)); }
	if (area == 2 && topFocus == TABS && st == HOME) sprc(DISC, 362, 17, 26, W(a)); icon(I_GEAR, 352, 7, area == 2 && topFocus == TABS && st == HOME ? K(a) : W(a * .9f));
	if (plTrack >= 0) eq(326, 10, 14, a * .95f);
}
static void hint(float x, float y, Spr s, const char *l, float a) { icon(s, x, y + 1, W(a * .85f)); text(F_S, x + 18, y + 1, l, W(a * .85f), 0); }

static void hints(const char *act, float a) { float x = 452 - textw(F_S, _(T_BACK)) - 18; hint((int)x, 251, B_O, _(T_BACK), a); hint((int)(x - textw(F_S, act) - 34), 251, B_X, act, a); }

static void media_enter(int m);

// ---- home ----------------------------------------------------------------------------------------
static void hero_pick(void) { // PS5-style: the picture follows shortly after the cursor stops
	Game *g = curGame(); int i, w = g ? view[tab][cur[tab]] : -2;
	if (rest < .16f) return;
	if (!g) { if (heroCur >= 0 && heroPrev < 0) { heroPrev = heroCur; heroCur = -1; heroA = 0; } return; } // library: back to the plain room
	if (heroCur >= 0 && heroes[heroCur].game == w) return;
	for (i = 0; i < NHERO; i++) if (heroes[i].state == 2 && heroes[i].game == w) { if (heroA < 1 && heroPrev >= 0) return; heroPrev = heroCur; heroCur = i; heroA = 0; return; }
	heroWant = w;
}
enum { M_PHOTO, M_MUSIC, M_VIDEO, M_WEB }; // the Media tab
static const char *media_name(int i) { return i == M_WEB ? _(T_WEB) : i == M_VIDEO ? _(T_VIDEO) : i ? _(T_MUSICAPP) : _(T_GALLERY); }
static int media_count(int i) { return i == M_WEB ? 1 : i == M_VIDEO ? nVideos : i ? nTracks : nPhotos; }
static void media_tile(int i, float x, float y, float s, float a) {
	static const unsigned char C[4][6] = {{84, 170, 240, 58, 84, 196}, {250, 104, 118, 190, 44, 104}, {255, 176, 88, 214, 82, 58}, {74, 206, 176, 20, 112, 134}}; const unsigned char *c = C[i]; Spr I[4] = {BIG_PHOTO, BIG_NOTE, BIG_FILM, BIG_GLOBE};
	rrect2(x, y, s, s, RAD(s, s), rgba(c[0], c[1], c[2], a), rgba(c[3], c[4], c[5], a)); float d = s * .5f; spr(I[i], x + (s - d) / 2, y + (s - d) / 2, d, d, W(a));
}
static void mmss(int s, char *o) { sprintf(o, "%d:%02d", s / 60, s % 60); }
static void bar(float x, float y, float w, float f, float a) { rrect(x, y, w, 4, 2, W(a * .24f)); if (f > .012f) rrect(x, y, w * cl(f) < 4 ? 4 : w * cl(f), 4, 2, W(a * .95f)); }
static void media_info(float ia, float yo) {
	static const int NO[3] = {T_NOPHOTOS, T_NOTRACKS, T_NOVIDEOS}, CP[3] = {T_COPYPHOTO, T_COPYMP3, T_COPYMP4}, NN[3] = {T_NPHOTOS, T_NTRACKS, T_NVIDEOS};
	int m = cur[2], n = media_count(m), busy = m < M_WEB && scanState[m] < 2; char c[64];
	text(F_L, 41, 143 + yo, busy || n ? media_name(m) : _(NO[m]), W(ia), 0);
	if (busy) strcpy(c, _(T_SEARCHING)); else if (m == M_WEB) snprintf(c, sizeof c, "%s", _(T_WEBSUB)); else if (n) sprintf(c, _(NN[m]), n);
	text(F_M, 42, 172 + yo, busy || n ? c : _(CP[m]), W(ia * .8f), 430); if (n) hint(42, 196 + yo, B_X, _(T_OPEN), ia);
	if (plTrack >= 0 && plTrack < nTracks) { Track *t = &tracks[plTrack]; int len = pl_len(); rrect(42, 222 + yo, 300, 40, 13, rgba(66, 70, 84, ia * .42f)); eq(56, 233 + yo, 16, ia); text(F_M, 82, 225 + yo, t->title, W(ia), 246); text(F_S, 82, 239 + yo, t->artist[0] ? t->artist : plPaused ? _(T_PAUSED) : _(T_NOWPLAYING), W(ia * .62f), 246); bar(82, 255 + yo, 246, len ? (float)pl_pos() / len : 0, ia * .9f); }
}
static void home_draw(float a, float zoomOut) {
	int i, n = rowN(); float X[ROWMAX + 1], Wd[ROWMAX + 1], anchor = 0, L = 0, grow = eio(seg(ht, .8f, 1.12f)), bgA = eio(seg(ht, .22f, .55f)); Game *g = curGame();
	float z = 1.09f - .09f * eo(ht / 1.5f) + zoomOut * .12f;
	if (ht < .6f) room(a, 0); else if (heroCur < 0 || bgA < 1) room(a, 0);
	if (heroPrev >= 0 && heroA < 1) full(&heroes[heroPrev].im, z, a * bgA * (heroCur < 0 ? 1 - eio(heroA) : 1), 255);
	if (heroCur >= 0) full(&heroes[heroCur].im, z, a * bgA * eio(heroA), 255);
	float sh = a * bgA * (heroCur < 0 ? (heroPrev >= 0 ? 1 - .7f * heroA : .3f) : 1); // shading so text stays readable on any picture
	grad(0, 0, 480, 96, K(sh * .72f), K(sh * .62f), K(0), K(0)); grad(0, 60, 330, 212, K(sh * .48f), K(0), K(sh * .86f), K(0)); grad(0, 176, 480, 96, K(0), K(0), K(sh * .72f), K(sh * .55f));
	for (i = 0; i < n; i++) { float f = foc[i] * grow; Wd[i] = 36 + 61 * f; L += 3 * f; X[i] = L; anchor += foc[i] * L; L += Wd[i] + 5 + 3 * f; }
	float slide = 200 * (1 - eo(ht / .72f)), ry = 36 + 7 * (1 - grow), da = area == 0 ? 1 : .75f;
	for (i = 0; i < n; i++) {
		float k = eo((ht - .05f - i * .04f) / .32f), x = 42 + X[i] - anchor + slide * (1 + i * .03f), w = Wd[i], h = 36 + 61 * foc[i] * grow, s = .3f + .7f * k; if (x > 490 || x + w < -10 || k <= 0) continue;
		if (i == cur[tab] && area == 0) s *= 1 - .05f * press;
		float aa = a * k * da * (.86f + .14f * foc[i]), cx = x + w / 2, cy = ry + h / 2; Game *q = i < n - 1 ? games[view[tab][i]] : 0;
		rrect(cx - w * s / 2 - 1, cy - h * s / 2, w * s + 2, h * s + 2, RAD(w * s, h * s) + 1, K(aa * .35f)); if (tab == 2) media_tile(i, cx - w * s / 2, cy - h * s / 2, w * s, aa); else tile(q, cx - w * s / 2, cy - h * s / 2, w * s, h * s, 1, aa);
		if (i == cur[tab] && area == 0) frame(x - 3.5f, ry - 3.5f, w + 7, h + 7, RAD(w, h) + 3.5f, a * grow * foc[i]);
	}
	float ta = a * seg(ht, .9f, 1.2f); topbar(ta);
	const char *nm = g ? g->name : tab == 2 ? media_name(cur[2]) : _(T_LIBRARY); text(F_M, 42 + 97 + 9, 36 + 41, nm, W(a * nameA * seg(ht, 1.2f, 1.4f)), 300);
	float ia = a * eio(infoA) * eio(seg(ht, 1.3f, 1.55f)), yo = 6 * (1 - eo(infoA)); char b[4][48]; int k;
	if (tab == 2) { if (ia > 0) media_info(ia, yo); return; }
	if (ia > 0 && g) {
		snprintf(b[0], 48, "%s%s%s", (g->type == G_ISO ? _(T_PSPGAME) : g->type == G_UMD ? "UMD" : g->type == G_PSN ? "PSN" : g->type == G_PS1 ? "PS1" : _(T_HOMEBREW)), g->id[0] ? "  |  " : "", g->id); text(F_S, 42, 141 + yo, b[0], W(ia * .8f), 0);
		text(F_L, 41, 154 + yo, g->name, W(ia), 396);
		float pf = area == 1 ? 1 : 0; float pw = 48 + textw(F_B, _(T_PLAY)); if (pw < 104) pw = 104; float px = 42 + (pw - 20 - textw(F_B, _(T_PLAY))) / 2; rrect(42, 187 + yo, pw, 26, 13, pf ? W(ia) : rgba(90, 94, 108, ia * .62f)); if (pf) rline(39, 184 + yo, pw + 6, 32, 16, 1.6f, W(ia)); u32 c = pf ? rgba(16, 17, 22, ia) : W(ia); icon(B_X, (int)px, 193 + (int)yo, c); text(F_B, (int)px + 20, 191 + yo, _(T_PLAY), c, 0);
		const char *H[3] = {_(T_LASTPLAYED), _(T_SIZE), _(T_LOCATION)}; when_str(g->last, b[1]); if (g->type == G_UMD) strcpy(b[2], _(T_DISC)); else size_str(g->size, b[2]);
		if (g->type == G_UMD) strcpy(b[3], _(T_UMDDRIVE)); else snprintf(b[3], 48, "%s", strncmp(g->path, "ef0", 3) ? _(T_MS) : _(T_INTERNAL));
		static const float CW[3] = {118, 92, 118}; float x = 42; for (k = 0; k < 3; k++) { float ca = ia * eo((infoA * 1.5f - k * .2f)), cy = 226 + yo * (1 + k); rrect(x, cy, CW[k], 36, 12, rgba(66, 70, 84, ca * .42f)); text(F_S, x + 11, cy + 3, H[k], W(ca * .62f), 0); text(F_M, x + 11, cy + 16, b[k + 1], W(ca), CW[k] - 18); x += CW[k] + 6; }
	} else if (ia > 0) {
		char c[64]; text(F_L, 41, 154 + yo, nv[tab] ? _(T_LIBRARY) : tab ? _(T_NOHB) : _(T_NOGAMES), W(ia), 0);
		if (nv[tab]) { sprintf(c, tab ? _(T_NHB) : _(T_NGAMES), nv[tab]); text(F_M, 42, 185 + yo, c, W(ia * .8f), 0); hint(42, 212 + yo, B_X, _(T_OPENALL), ia); }
		else { text(F_M, 42, 185 + yo, tab ? _(T_COPYHB) : _(T_COPYISO), W(ia * .8f), 0); }
	}
}
static void open_media(int m) { if (m == M_WEB) { web_setup(); st = WEB; t = 0; leave = 0; sfx(S_OK); return; } if (scanState[m] < 2 || !media_count(m)) { sfx(S_BACK); return; } st = m == M_VIDEO ? VIDEO : m ? MUSIC : GALLERY; t = 0; leave = 0; if (m != M_VIDEO) media_enter(m); sfx(S_OK); }
static void move(int d) { int n = rowN(), c = cur[tab] + d; if (c < 0 || c >= n) return; cur[tab] = c; rest = 0; infoA = 0; nameA = 0; sfx(S_NAV); }
static void set_tab(int k) { if (k == tab) return; tab = topFocus = k; /* the frame follows L / R */ if (k == 2) scanWant = 7; area = area == 2 ? 2 : 0; reset_focus(); rest = 0; infoA = nameA = 0; ht = 1.15f; tabA = 0; sfx(S_TAB); }
static int wasPlaying; static void start_game(Game *g) { go = g; st = LAUNCH; t = 0; sfx(S_OK); musicVol = 0; wasPlaying = plTrack >= 0 && !plPaused; if (wasPlaying) plPaused = 1; }
static void home_step(void) {
	int i; if (tab == 2 && (scanState[0] < 1 || scanState[1] < 1 || scanState[2] < 1)) scanWant |= 7; float s = 0; ht += dt; rest += dt; press = ap(press, (pad & PSP_CTRL_CROSS) ? 1 : 0, 25);
	for (i = 0; i <= ROWMAX; i++) { foc[i] = ap(foc[i], i == cur[tab], 17); if (foc[i] < .001f) foc[i] = 0; s += foc[i]; } if (s > 0) for (i = 0; i <= ROWMAX; i++) foc[i] /= s;
	heroA = cl(heroA + dt / .28f); if (heroA >= 1) heroPrev = -1;
	hero_pick(); nameA = ap(nameA, 1, 20); Game *g = curGame(); int ready = !g || (heroCur >= 0 && heroes[heroCur].game == view[tab][cur[tab]]); if (rest > .24f && (ready || rest > 1.2f)) infoA = cl(infoA + dt / .26f);
	int c = cur[tab]; icoWant = -1; for (i = 0; i < ROWMAX && icoWant < 0; i++) { int k; for (k = -1; k <= 1; k += 2) { int j = c + i * k; if (j >= 0 && j < nv[tab] && !games[view[tab][j]]->icoState) { icoWant = view[tab][j]; break; } } }
	if (ht < .9f || st != HOME) return;
	if (homeKey) { askExit = 1; sfx(S_TAB); return; }
	if ((hit & PSP_CTRL_LTRIGGER) && tab) set_tab(tab - 1); if ((hit & PSP_CTRL_RTRIGGER) && tab < TABS - 1) set_tab(tab + 1);
	if ((hit & PSP_CTRL_SELECT) && plTrack >= 0) { pl_toggle(); say(plPaused ? _(T_PAUSED) : _(T_NOWPLAYING)); }
	if (hit & PSP_CTRL_START) { st = SETTINGS; t = 0; leave = 0; sfx(S_OK); return; }
	if (area == 2) {
		if ((hit & PSP_CTRL_LEFT) && topFocus > 0) { topFocus--; sfx(S_NAV); } if ((hit & PSP_CTRL_RIGHT) && topFocus < TABS) { topFocus++; sfx(S_NAV); }
		if (hit & (PSP_CTRL_DOWN | PSP_CTRL_CIRCLE)) { area = 0; sfx(S_NAV); }
		if (hit & PSP_CTRL_CROSS) { if (topFocus == TABS) { st = SETTINGS; t = 0; leave = 0; sfx(S_OK); } else set_tab(topFocus); }
		return;
	}
	if (hit & PSP_CTRL_LEFT) move(-1); if (hit & PSP_CTRL_RIGHT) move(1);
	if (hit & PSP_CTRL_UP) { if (area) area = 0; else { area = 2; topFocus = tab; } sfx(S_NAV); }
	if ((hit & PSP_CTRL_DOWN) && !area && curGame()) { area = 1; sfx(S_NAV); }
	if ((hit & PSP_CTRL_CIRCLE) && area) { area = 0; sfx(S_BACK); }
	if (area == 1 && !curGame()) area = 0; // only the Play button needs a game; the tabs and settings icon do not
	if ((hit & PSP_CTRL_CROSS) && tab == 2) { open_media(cur[2]); return; }
	if (hit & PSP_CTRL_CROSS) { if ((g = curGame())) start_game(g); else if (nv[tab]) { st = GRID; t = 0; leave = 0; gridSel = 0; gridY = 0; memset(gridF, 0, sizeof gridF); sfx(S_OK); } else sfx(S_BACK); }
}
// ---- library -------------------------------------------------------------------------------------
static void grid(void) {
	int i, n = nv[tab]; float a = eio(seg(t, .08f, .34f)) * (1 - leave), y0 = 46 + 12 * (1 - eo(t / .4f)); char b[48];
	room(1, 0); if (leave > 0) leave = cl(leave + dt / .18f);
	if (leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; return; }
	float want = gridSel / 4 > 1 ? (gridSel / 4 - 1) * 66 : 0; gridY = ap(gridY, want, 14);
	for (i = 0; i < n; i++) {
		gridF[i] = ap(gridF[i], i == gridSel, 18); float x = 28 + (i % 4) * 108, y = y0 + (i / 4) * 66 - gridY, f = gridF[i], w = 100 + 5 * f, h = 56 + 3 * f, k = eo((t - .05f - .02f * (i % 4 + i / 4)) / .3f); if (y < -70 || y > 262) continue;
		float e = cl((y + 34) / 40) * cl((250 - y) / 30); tile(games[view[tab][i]], x - 2.5f * f, y - 1.5f * f, w, h, 0, a * k * e * (.8f + .2f * f)); if (i == gridSel) frame(x - 2.5f * f - 3.5f, y - 1.5f * f - 3.5f, w + 7, h + 7, RAD(w, h) + 3.5f, a * f);
	}
	grad(0, 0, 480, 30, rgba(34, 32, 38, a), rgba(16, 18, 29, a), rgba(34, 32, 38, a), rgba(16, 18, 29, a)); grad(0, 30, 480, 12, rgba(34, 32, 38, a), rgba(16, 18, 29, a), rgba(34, 32, 38, 0), rgba(16, 18, 29, 0));
	text(F_B, 28, 9, tab ? _(T_LIB_HB) : _(T_LIB_GAMES), W(a), 0); sprintf(b, "%d / %d", gridSel + 1, n); textr(F_M, 452, 9, b, W(a * .7f));
	grad(0, 236, 480, 36, K(0), K(0), K(a * .9f), K(a * .9f)); text(F_M, 28, 250, games[view[tab][gridSel]]->name, W(a), 280); hints(_(T_PLAY), a);
	icoWant = -1; for (i = gridSel / 4 * 4 - 4; i < gridSel + 16 && icoWant < 0; i++) if (i >= 0 && i < n && !games[view[tab][i]]->icoState) icoWant = view[tab][i];
	if (leave > 0 || t < .2f || st != GRID) return;
	int o = gridSel; if ((hit & PSP_CTRL_LEFT) && o % 4) gridSel--; if ((hit & PSP_CTRL_RIGHT) && o % 4 < 3 && o < n - 1) gridSel++; if ((hit & PSP_CTRL_UP) && o >= 4) gridSel -= 4; if ((hit & PSP_CTRL_DOWN) && o / 4 < (n - 1) / 4) gridSel = o + 4 < n ? o + 4 : n - 1;
	if (o != gridSel) sfx(S_NAV);
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { leave = .01f; sfx(S_BACK); }
	if (hit & PSP_CTRL_CROSS) { next = GRID; start_game(games[view[tab][gridSel]]); }
}
// ---- gallery -------------------------------------------------------------------------------------
static int phSel, vCur = -1, vPrev = -1, vShow, slide, turns, slideDir; static float phY, vA, vZ, vX, vY, vAng, vAngTo, info, slideT, wait_; static struct { float x, y, s; } from;
static void head_foot(float a) {
	grad(0, 0, 480, 30, rgba(34, 32, 38, a), rgba(16, 18, 29, a), rgba(34, 32, 38, a), rgba(16, 18, 29, a)); grad(0, 30, 480, 12, rgba(34, 32, 38, a), rgba(16, 18, 29, a), rgba(34, 32, 38, 0), rgba(16, 18, 29, 0));
	grad(0, 236, 480, 36, K(0), K(0), K(a * .92f), K(a * .92f));
}
static void dots(float x, float y, float a) { int i; for (i = 0; i < 3; i++) sprc(DISC, x + (i - 1) * 10, y, 5, W(a * (.4f + .4f * sinf(clk * 6 - i)))); }
static Thumb *thumb_of(int i) { int k; for (k = 0; k < NTHUMB; k++) if (thumbs[k].state >= 2 && thumbs[k].photo == i) { thumbs[k].seen = frameNo; return &thumbs[k]; } return 0; }
static void cell(int i, float *x, float *y) { *x = 24 + (i % 5) * 88; *y = 46 + (i / 5) * 88 - phY; }
static void media_enter(int m) { if (m) { extern int muSel; if (plTrack >= 0) muSel = plTrack; } else { phY = phSel / 5 > 1 ? (phSel / 5 - 1) * 88 : 0; } }
static void photo_name(int i, float a) { text(F_M, 28, 250, photos[i].path + photos[i].name, W(a), 260); }
static void gallery(int live) {
	int i, n = nPhotos, want = -1, dist = 1 << 20; float a = live ? eio(seg(t, .08f, .34f)) * (1 - leave) : 1; char b[32];
	room(1, 0); if (live && leave > 0) leave = cl(leave + dt / .18f);
	if (live && leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	phY = ap(phY, phSel / 5 > 1 ? (phSel / 5 - 1) * 88 : 0, 14); static int last = -1; static float f; if (last != phSel) { last = phSel; f = 0; } f = ap(f, 1, 18);
	for (i = (int)(phY / 88) * 5; i < n; i++) {
		float x, y; cell(i, &x, &y); if (y > 262) break; if (y < -86) continue;
		float e = cl((y + 60) / 40) * cl((250 - y) / 90), k = live ? eo((t - .05f - .02f * (i % 5)) / .3f) : 1, g = i == phSel ? f : 0, s = 80 + 4 * g, al = a * k * e * (.82f + .18f * g); Thumb *h = thumb_of(i);
		int d = abs(i - phSel); if (!h && d < dist) { dist = d; want = i; }
		if (h && h->state == 2) rimg(&h->im, x - 2 * g, y - 2 * g, s, s, 15, 0, W(al)); else { rrect(x - 2 * g, y - 2 * g, s, s, 15, rgba(40, 43, 54, al * .92f)); spr(I_PHOTO, x + 30, y + 30, 20, 20, W(al * (h ? .4f : .35f + .25f * sinf(clk * 5)))); }
		if (i == phSel) frame(x - 2 * g - 3.5f, y - 2 * g - 3.5f, s + 7, s + 7, 18.5f, a * g);
	}
	if (want < 0) for (i = phSel - 10; i < phSel + 18 && want < 0; i++) if (i >= 0 && i < n && !thumb_of(i)) want = i;
	thumbWant = want; head_foot(a); text(F_B, 28, 9, _(T_GALLERY), W(a), 0); sprintf(b, "%d / %d", phSel + 1, n); textr(F_M, 452, 9, b, W(a * .7f)); photo_name(phSel, a); hints(_(T_OPEN), a);
	if (!live || leave > 0 || t < .2f) return;
	int o = phSel; if ((hit & PSP_CTRL_LEFT) && o) phSel--; if ((hit & PSP_CTRL_RIGHT) && o < n - 1) phSel++; if ((hit & PSP_CTRL_UP) && o >= 5) phSel -= 5; if ((hit & PSP_CTRL_DOWN) && o / 5 < (n - 1) / 5) phSel = o + 5 < n ? o + 5 : n - 1;
	if (o != phSel) sfx(S_NAV);
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { leave = .01f; sfx(S_BACK); return; }
	if (hit & PSP_CTRL_CROSS) { float x, y; cell(phSel, &x, &y); from.x = x + 40; from.y = y + 40; from.s = 80; st = PHOTO; t = 0; leave = 0; vCur = vPrev = -1; vShow = -1; slide = 0; info = 3.2f; wait_ = 0; views[0].use = views[1].use = 0; views[0].photo = views[1].photo = -1; sfx(S_OK); }
}
static void view_reset(void) { vZ = 1; vX = vY = 0; vAng = vAngTo = 0; turns = 0; }
static float fit(const Img *m) { int sw = turns & 1 ? m->h : m->w, sh = turns & 1 ? m->w : m->h; float a = 480.f / sw, b = 272.f / sh, s = a < b ? a : b; return s > 2 ? 2 : s; }
static void viewer(void) {
	int i; float in = eo(t / .3f), a = leave > 0 ? 1 - eio(leave) : 1; if (leave > 0) leave = cl(leave + dt / .22f);
	if (leave >= 1) { views[0].use = views[1].use = 0; vCur = vPrev = -1; st = GALLERY; t = 1; leave = 0; return; }
	if (in < 1 || leave > 0) { float k = t; gallery(0); t = k; } if (st != PHOTO) return;
	grad(0, 0, 480, 272, rgba(0, 0, 0, in * a), rgba(0, 0, 0, in * a), rgba(0, 0, 0, in * a), rgba(0, 0, 0, in * a));
	// pick up a freshly decoded picture
	if (vShow != phSel) { int got = -1, bad = 0; for (i = 0; i < 2; i++) if (views[i].photo == phSel) { if (views[i].state == 2) got = i; if (views[i].state == 3) bad = 1; }
		if (got >= 0 && vPrev < 0) { vPrev = vCur; vCur = got; views[got].use = 1; vA = 0; vShow = phSel; view_reset(); slideT = 0; wait_ = 0; } else if (bad && vPrev < 0) { if (vCur >= 0) { vPrev = vCur; vCur = -1; vA = 0; } vShow = phSel; say(_(T_BADPHOTO)); } else if (got < 0 && !bad) { wait_ += dt; if (vPrev < 0) viewWant = phSel; } }
	if (vPrev >= 0) { vA = cl(vA + dt / .3f); photo(&views[vPrev].im, 240 - slideDir * 40 * eio(vA), 136, fit(&views[vPrev].im), 0, a * (1 - eio(vA))); if (vA >= 1) { views[vPrev].use = 0; vPrev = -1; } } else vA = cl(vA + dt / .3f);
	if (vCur < 0 && vShow != phSel) { Thumb *h = thumb_of(phSel); float s = from.s + (200 - from.s) * in; if (h && h->state == 2) rimg(&h->im, from.x + (240 - from.x) * in - s / 2, from.y + (136 - from.y) * in - s / 2, s, s, s * .19f, 0, W(a * (1 - .55f * in))); }
	if (vCur >= 0) {
		Img *m = &views[vCur].im; float f = fit(m) * vZ, q = eio(vA); vAng = ap(vAng, vAngTo, 14); static float fs; fs = vA < .05f ? f : ap(fs, f, 16);
		photo(m, 240 + slideDir * 40 * (1 - q) + vX, 136 + vY, fs, vAng, a * q);
	}
	if (vCur < 0 && vShow == phSel) spr(BIG_PHOTO, 218, 114, 44, 44, W(a * vA * .35f));
	if (wait_ > .35f && vShow != phSel) dots(240, 136, a * cl((wait_ - .35f) * 4));
	info -= dt; float ia = a * cl(info / .4f) * cl(t / .4f); if (slide && info < .5f) ia = 0;
	if (ia > 0) {
		char b[32]; grad(0, 212, 480, 60, K(0), K(0), K(ia * .86f), K(ia * .86f)); grad(0, 0, 480, 34, K(ia * .6f), K(ia * .6f), K(0), K(0)); text(F_M, 28, 226, photos[phSel].path + photos[phSel].name, W(ia), 330); sprintf(b, "%d / %d", phSel + 1, nPhotos); textr(F_M, 452, 226, b, W(ia * .7f));
		float x = 28; hint(x, 250, B_T, _(T_ROTATE), ia); x += textw(F_S, _(T_ROTATE)) + 34; text(F_S, x, 251, "L/R", W(ia), 0); text(F_S, x + 22, 251, _(T_ZOOM), W(ia * .85f), 0); x += 22 + textw(F_S, _(T_ZOOM)) + 16; text(F_S, x, 251, "START", W(ia), 0); text(F_S, x + 38, 251, _(T_SLIDESHOW), W(ia * .85f), 0); x = 452 - textw(F_S, _(T_BACK)) - 18; hint((int)x, 250, B_O, _(T_BACK), ia);
	}
	if (leave > 0 || t < .25f) return;
	if (hit) info = 3.2f;
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { if (vZ > 1.05f) { vZ = 1; vX = vY = 0; } else { leave = .01f; viewWant = -1; } sfx(S_BACK); return; }
	int go_ = 0; if (vZ < 1.05f) { if (hit & PSP_CTRL_LEFT) go_ = -1; if (hit & PSP_CTRL_RIGHT) go_ = 1; }
	if (hit & PSP_CTRL_START) { slide = !slide; slideT = 0; say(slide ? _(T_SLIDESHOW) : _(T_PAUSED)); }
	if (slide && vShow == phSel) { slideT += dt; if (slideT > 5) { slideT = 0; go_ = 2; } }
	if (go_) { int o = phSel; phSel += go_ > 0 ? 1 : -1; if (go_ == 2 && phSel >= nPhotos) phSel = 0; if (phSel < 0) phSel = 0; if (phSel >= nPhotos) phSel = nPhotos - 1; if (o != phSel) { slideDir = go_ > 0 ? 1 : -1; wait_ = 0; if (go_ != 2) { slide = 0; sfx(S_NAV); } } return; }
	if (vCur < 0) return;
	if (hit & PSP_CTRL_TRIANGLE) { turns++; vAngTo += PI / 2; vZ = 1; vX = vY = 0; sfx(S_TAB); }
	if (hit & PSP_CTRL_CROSS) { vZ = vZ > 1.05f ? 1 : 2; vX = vY = 0; sfx(S_TAB); }
	float z0 = vZ; if (pad & PSP_CTRL_RTRIGGER) vZ *= 1 + 1.6f * dt; if (pad & PSP_CTRL_LTRIGGER) vZ /= 1 + 1.6f * dt; if (vZ < 1) vZ = 1; if (vZ > 5) vZ = 5; vX *= vZ / z0; vY *= vZ / z0; if (vZ != z0) info = 1;
	if (vZ > 1.01f) { // move around while zoomed in
		float s = 260 * dt; if (pad & PSP_CTRL_LEFT) vX += s; if (pad & PSP_CTRL_RIGHT) vX -= s; if (pad & PSP_CTRL_UP) vY += s; if (pad & PSP_CTRL_DOWN) vY -= s;
		Img *m = &views[vCur].im; float f = fit(m) * vZ, w = (turns & 1 ? m->h : m->w) * f, h = (turns & 1 ? m->w : m->h) * f, mx = w > 480 ? (w - 480) / 2 : 0, my = h > 272 ? (h - 272) / 2 : 0; if (vX > mx) vX = mx; if (vX < -mx) vX = -mx; if (vY > my) vY = my; if (vY < -my) vY = -my;
	} else vX = vY = 0;
}
// ---- music ---------------------------------------------------------------------------------------
int muSel; static float muY, artA = 1; static int artCur = -1, artPrev = -1, artFor = -1;
static void music(void) {
	int i, n = nTracks, tr = plTrack, show = tr >= 0 && tr < n ? tr : muSel; float a = eio(seg(t, .08f, .34f)) * (1 - leave); char b[48]; Track *T = &tracks[show];
	if (leave > 0) leave = cl(leave + dt / .18f); if (leave >= 1) { arts[0].use = arts[1].use = 0; artCur = artPrev = -1; artFor = -1; st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	// cover art, crossfaded
	static float hold; static int hs = -1; if (hs != show) { hs = show; hold = 0; } hold += dt;
	if (artFor != show && artPrev < 0 && hold > .2f) { int got = -1, none = 0; for (i = 0; i < 2; i++) if (arts[i].track == show) { if (arts[i].state == 2) got = i; if (arts[i].state == 3) none = 1; } if (got >= 0 || none) { artPrev = artCur; artCur = got; if (got >= 0) arts[got].use = 1; artA = 0; artFor = show; } else artWant = show; }
	artA = cl(artA + dt / .35f); if (artA >= 1 && artPrev >= 0) { arts[artPrev].use = 0; artPrev = -1; }
	float q = eio(artA); room(1, 0); if (artPrev >= 0) full(&arts[artPrev].wash, 1.1f, a * .55f * (1 - q), 200); if (artCur >= 0) full(&arts[artCur].wash, 1.1f, a * .55f * q, 200); grad(0, 0, 480, 272, K(a * .30f), K(a * .12f), K(a * .55f), K(a * .35f));
	// list
	muY = ap(muY, muSel > 3 ? (muSel - 3 < n - 7 ? muSel - 3 : n > 7 ? n - 7 : 0) * 28 : 0, 14); static float sy; sy = ap(sy, muSel * 28, 20); int want = -1;
	float fy = 42 + sy - muY; rrect(25, fy, 270, 27, 10, W(a * .08f)); frame(23, fy - 2, 274, 31, 12, a);
	for (i = (int)(muY / 28); i < n; i++) {
		float y = 42 + i * 28 - muY, k = eo((t - .05f - .02f * (i - (int)(muY / 28))) / .3f), e = cl((y - 16) / 20) * cl((237 - y) / 20), v = a * k * e; if (y > 244) break; Track *u = &tracks[i]; if (!u->meta && want < 0) want = i;
		if (i == tr) eq(36, y + 6, 14, v); else { sprintf(b, "%d", i + 1); textc(F_S, 43, y + 6, b, W(v * .5f)); }
		if (u->artist[0]) { text(F_M, 62, y, u->title, W(v * (i == tr ? 1 : .92f)), 226); text(F_S, 62, y + 13, u->artist, W(v * .55f), 226); } else text(F_M, 62, y + 5, u->title, W(v * .92f), 226);
	}
	if (want < 0) for (i = muSel; i < n && i < muSel + 40; i++) if (!tracks[i].meta) { want = i; break; } if (metaWant < 0) metaWant = want;
	text(F_B, 28, 9, _(T_MUSICAPP), W(a), 0); sprintf(b, _(T_NTRACKS), n); text(F_M, 28 + textw(F_B, _(T_MUSICAPP)) + 14, 9, b, W(a * .6f), 0);
	// player
	float ax = 322, ay = 34, s = 124; rrect(ax - 1, ay, s + 2, s + 3, 27, K(a * .4f)); if (artCur < 0 || artA < 1) { rrect2(ax, ay, s, s, 26, rgba(250, 104, 118, a), rgba(150, 40, 96, a)); spr(BIG_NOTE, ax + 36, ay + 36, 52, 52, W(a * .95f)); }
	if (artPrev >= 0) rimg(&arts[artPrev].im, ax, ay, s, s, 26, 0, W(a * (1 - q))); if (artCur >= 0) rimg(&arts[artCur].im, ax, ay, s, s, 26, 0, W(a * q));
	float tw = textw(F_B, T->title); if (tw > 148) tw = 148; text(F_B, floorf(384 - tw / 2), 163, T->title, W(a), 148); tw = textw(F_S, T->artist); if (tw > 148) tw = 148; text(F_S, floorf(384 - tw / 2), 179, T->artist, W(a * .65f), 148);
	if (tr >= 0) {
		int p = pl_pos(), l = pl_len(); if (l && p > l) p = l; bar(312, 199, 144, l ? (float)p / l : 0, a); mmss(p, b); text(F_S, 312, 205, b, W(a * .65f), 0); mmss(l, b); textr(F_S, 456, 205, b, W(a * .65f));
		icon(I_SHUF, 312, 219, W(a * (plShuffle ? 1 : .32f))); icon(I_PREV, 345, 219, W(a * .8f)); sprc(DISC, 384, 229, 28, W(a)); icon(plPaused ? I_PLAY : I_PAUSE, 374, 219, K(a)); icon(I_NEXT, 403, 219, W(a * .8f)); icon(I_REP, 436, 219, W(a * (plRepeat ? 1 : .32f))); if (plRepeat == 2) { sprc(DISC, 455, 222, 10, W(a)); textc(F_S, 455, 215, "1", K(a)); }
	}
	int same = tr == muSel; float x = 28; const char *act = same && !plPaused ? _(T_PAUSE) : _(T_PLAYSONG); hint(x, 251, B_X, act, a); x += textw(F_S, act) + 32; hint((int)x, 251, B_T, _(T_SHUFFLE), a); x += textw(F_S, _(T_SHUFFLE)) + 32; hint((int)x, 251, B_S, _(T_REPEAT), a); x += textw(F_S, _(T_REPEAT)) + 32; hint((int)x, 251, B_O, _(T_BACK), a);
	if (leave > 0 || t < .2f) return;
	if ((hit & PSP_CTRL_UP) && muSel) { muSel--; sfx(S_NAV); } if ((hit & PSP_CTRL_DOWN) && muSel < n - 1) { muSel++; sfx(S_NAV); }
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { leave = .01f; sfx(S_BACK); return; }
	if (hit & PSP_CTRL_CROSS) { if (same) pl_toggle(); else pl_play(muSel); }
	if (tr >= 0) {
		int d = (hit & PSP_CTRL_RTRIGGER) ? 1 : (hit & PSP_CTRL_LTRIGGER) ? -1 : 0; if (d) pl_next(d); if (hit & PSP_CTRL_LEFT) pl_seek(-10); if (hit & PSP_CTRL_RIGHT) pl_seek(10); if (hit & (PSP_CTRL_START | PSP_CTRL_SELECT)) pl_toggle();
		static int was = -1; if (plTrack != was) { if (was == muSel && plTrack >= 0) muSel = plTrack; was = plTrack; } // the cursor follows the song unless you moved it away
	}
	if (hit & PSP_CTRL_TRIANGLE) { cfg.shuffle = plShuffle = !plShuffle; sfx(S_TAB); cfg_save(); } if (hit & PSP_CTRL_SQUARE) { cfg.repeat = plRepeat = (plRepeat + 1) % 3; sfx(S_TAB); cfg_save(); }
}
// ---- video ---------------------------------------------------------------------------------------
static int vdSel, vdFrom; static float vdGo;
static void hms(int s, char *o) { if (s >= 3600) sprintf(o, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else mmss(s, o); }
static int vd_part(const Video *v) { return v->pos > 5 && v->len > 0 && v->pos < v->len * .97f; } // left somewhere in the middle
static const char *vd_why(int w) { return w == MP4_BIG ? _(T_WHYBIG) : w == MP4_BAD ? _(T_WHYBROKEN) : _(T_WHYFORMAT); }
static float wrapc(int f, float cx, float y, float w, const char *s, u32 c) { // centred, over as many lines as it needs
	while (*s) {
		char l[200]; int n = 0, cut = 0; const char *q = s; while (*q && n < 190) { const char *k = q; if (*q == ' ') cut = n; utf8(&q); memcpy(l + n, k, q - k); l[n + (q - k)] = 0; if (textw(f, l) > w) { if (cut) { n = cut; q = s + cut + 1; } else q = k; break; } n += q - k; }
		l[n] = 0; textc(f, cx, y, l, c); y += f == F_S ? 13 : 16; if (q == s) break; s = q;
	}
	return y;
}
static void video(void) {
	int i, n = nVideos, want = -1; float a = eio(seg(t, .08f, .34f)) * (1 - leave); char b[96], c[48]; Video *v = &videos[vdSel]; if (leave > 0) leave = cl(leave + dt / .18f); if (leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	static float off, sy; room(1, 0); grad(0, 0, 480, 272, K(a * .30f), K(a * .12f), K(a * .55f), K(a * .35f));
	off = ap(off, vdSel > 2 ? (vdSel - 2 < n - 5 ? vdSel - 2 : n > 5 ? n - 5 : 0) * 39 : 0, 14); sy = ap(sy, vdSel * 39, 20); float fy = 40 + sy - off; rrect(25, fy, 276, 38, 13, W(a * .08f)); frame(23, fy - 2, 280, 42, 15, a);
	for (i = (int)(off / 39); i < n; i++) {
		float y = 40 + i * 39 - off, k = eo((t - .05f - .03f * (i - (int)(off / 39))) / .3f), z = a * k * cl((y - 8) / 24) * cl((222 - y) / 16); if (y > 224) break; Video *u = &videos[i]; if (!u->meta && want < 0) want = i; int bad = u->meta && u->why;
		icon(I_FILM, 36, (int)y + 9, W(z * (bad ? .4f : .95f))); text(F_M, 66, y + (u->meta ? 3 : 10), u->title, W(z * (bad ? .5f : 1)), 226); if (!u->meta) continue;
		if (bad) snprintf(b, sizeof b, "%s", u->why == MP4_BAD ? _(T_WHYBROKEN) : _(T_CONVERT)); else hms(u->len, b); text(F_S, 66, y + 18, b, W(z * .55f), 226); if (!bad && vd_part(u)) bar(66 + textw(F_S, b) + 12, y + 24, 60, (float)u->pos / u->len, z * .8f);
	}
	if (vidWant < 0) vidWant = want; text(F_B, 28, 9, _(T_VIDEO), W(a), 0); sprintf(b, _(T_NVIDEOS), n); text(F_M, 28 + textw(F_B, _(T_VIDEO)) + 14, 9, b, W(a * .6f), 0);
	// the chosen film
	int ok = v->meta && !v->why, part = ok && vd_part(v); rrect(319, 39, 130, 76, 19, K(a * .4f)); rrect2(320, 40, 128, 73, 18, rgba(255, 176, 88, a * (v->why ? .45f : 1)), rgba(214, 82, 58, a * (v->why ? .45f : 1))); spr(BIG_FILM, 362, 54, 44, 44, W(a * .95f));
	float y = wrapc(F_B, 384, 122, 150, textw(F_B, v->title) < 290 ? v->title : "", W(a)); if (textw(F_B, v->title) >= 290) { text(F_B, 309, 122, v->title, W(a), 150); y = 138; } y += 4;
	if (v->meta && v->why) { y = wrapc(F_S, 384, y, 150, vd_why(v->why), W(a * .75f)); if (v->why != MP4_BAD) wrapc(F_S, 384, y + 3, 150, _(T_CONVERT), W(a * .75f)); }
	else if (v->meta) {
		hms(v->len, c); snprintf(b, sizeof b, "%s   |   %dx%d", c, v->w, v->h); textc(F_S, 384, y, b, W(a * .7f)); y += 18;
		if (part) { bar(320, y, 128, (float)v->pos / v->len, a); hms(v->pos, c); snprintf(b, sizeof b, _(T_LEFTAT), c); textc(F_S, 384, y + 8, b, W(a * .7f)); y += 24; } else if (v->len > 0 && v->pos >= v->len * .97f) { textc(F_S, 384, y, _(T_WATCHED), W(a * .7f)); y += 15; }
		if (v->mute) wrapc(F_S, 384, y, 150, _(T_NOSOUND), W(a * .7f));
	}
	float x = 28; if (ok) { x = 28; const char *act = part ? _(T_RESUME) : _(T_PLAYSONG); hint(x, 251, B_X, act, a); x += textw(F_S, act) + 32; if (part) { hint((int)x, 251, B_T, _(T_RESTART), a); x += textw(F_S, _(T_RESTART)) + 32; } } hint((int)x, 251, B_O, _(T_BACK), a);
	if (vdGo > 0) { // fade out, then hand over
		vdGo += dt; float e = eio(vdGo / .45f); grad(0, 0, 480, 272, rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e)); if (vdGo < .7f) return;
		sprintf(c, "%08X", vid_go(v, vdFrom)); snprintf(toast, sizeof toast, _(T_VIDEOFAIL), c); toastT = 4; vdGo = 0; musicVol = cfg.music ? 135 : 0; if (wasPlaying) plPaused = 0; sfx(S_BACK); return;
	}
	if (leave > 0 || t < .25f) return;
	if ((hit & PSP_CTRL_UP) && vdSel) { vdSel--; sfx(S_NAV); } if ((hit & PSP_CTRL_DOWN) && vdSel < n - 1) { vdSel++; sfx(S_NAV); }
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { leave = .01f; sfx(S_BACK); return; }
	if (hit & (PSP_CTRL_CROSS | PSP_CTRL_TRIANGLE)) {
		if (!v->meta) return; if (v->why) { say(vd_why(v->why)); sfx(S_BACK); return; } if ((i = vid_ready())) { say(i == 1 ? _(T_NEEDCFW) : _(T_NOPLAYER)); sfx(S_BACK); return; }
		vdFrom = part && !(hit & PSP_CTRL_TRIANGLE) ? v->pos : 0; vdGo = .001f; wasPlaying = plTrack >= 0 && !plPaused; if (wasPlaying) plPaused = 1; musicVol = 0; sfx(S_OK);
	}
}
// ---- web -----------------------------------------------------------------------------------------
static int webSel, webAsk; static float webGo; static char webUrl[300];
static void web_start(int own) { // own: with the PSP's browser, otherwise Tilefinch
	int r = web_ready(own); if (r) { say(r == 1 ? _(T_WLANOFF) : r == 2 ? _(T_NOHELPER) : _(T_NEEDCFW)); sfx(S_BACK); return; }
	webGo = .001f; if (!own) webUrl[0] = 0; wasPlaying = plTrack >= 0 && !plPaused; if (wasPlaying) plPaused = 1; musicVol = 0; sfx(S_OK);
}
static void web(void) {
	int i, tf = tilefinch[0] != 0, n = 2 + tf + nMarks, k0 = 2 + tf; static float kb; kb = ap(kb, gfx_overlay ? 1 : 0, 16); float a = eio(seg(t, .08f, .34f)) * (1 - leave) * (1 - kb); char typed[320]; // the list steps aside for the keyboard
	room(1, 0); if (leave > 0) leave = cl(leave + dt / .18f); if (leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	static float sy, off; float want = webSel > 4 ? (webSel - 4 < n - 6 ? webSel - 4 : n > 6 ? n - 6 : 0) * 29 : 0; off = ap(off, want, 14); sy = ap(sy, webSel * 29, 20);
	float fy = 49 + sy - off; rrect(41, fy + 1, 398, 26, 10, W(a * .07f)); frame(38, fy - 2, 404, 32, 13, a);
	for (i = 0; i < n; i++) {
		float y = 49 + i * 29 - off, k = eo((t - .06f - i * .03f) / .3f), v = a * k * cl((y - 26) / 20) * cl((221 - y) / 16); if (y > 221) break; y += 8 * (1 - k);
		int s = i == 0, ad = i == 1, t_ = tf && i == 2; const char *l = s ? _(T_SEARCHWEB) : ad ? _(T_ADDRESS) : t_ ? "Tilefinch" : marks[i - k0].name, *v2 = s ? searchName : ad ? "http://" : t_ ? _(T_MODERN) : marks[i - k0].url;
		icon(s ? I_SEARCH : ad ? I_CODE : I_GLOBE, 52, (int)y + 4, W(v * .95f)); text(F_M, 84, y + 5, l, W(v), 170); float w = textw(F_S, v2); if (w > 170) w = 170; text(F_S, floorf(428 - w), y + 7, v2, W(v * .6f), 170);
	}
	text(F_L, 30, 12, _(T_WEB), W(a), 0); text(F_S, 28, 236, _(T_OLDWEB), W(a * .5f), 424); hints(_(T_OPEN), a);
	if (webGo > 0) { // fade out, then hand over
		webGo += dt; float e = eio(webGo / .45f); grad(0, 0, 480, 272, rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e)); if (webGo < .7f) return;
		int r = web_go(webUrl[0] ? webUrl : 0); char c[16]; sprintf(c, "%08X", r); snprintf(toast, sizeof toast, _(T_WEBFAIL), c); toastT = 4; webGo = 0; musicVol = cfg.music ? 135 : 0; if (wasPlaying) plPaused = 0; sfx(S_BACK); return;
	}
	i = osk_poll(typed, sizeof typed); if (i == 1) return;
	if (i == 2) { if (webAsk) web_fix_url(typed, webUrl, sizeof webUrl, 1); else web_search_url(typed, webUrl, sizeof webUrl); web_start(1); return; } if (i == 3) return;
	if (leave > 0 || t < .25f) return;
	if ((hit & PSP_CTRL_UP) && webSel) { webSel--; sfx(S_NAV); } if ((hit & PSP_CTRL_DOWN) && webSel < n - 1) { webSel++; sfx(S_NAV); }
	if ((hit & PSP_CTRL_CIRCLE) || homeKey) { leave = .01f; sfx(S_BACK); return; }
	if (hit & PSP_CTRL_CROSS) {
		if (webSel < 2) { if (web_ready(1)) { web_start(1); return; } webAsk = webSel; if (osk_open(webSel ? _(T_ADDRESS) : _(T_SEARCHWEB), "") < 0) sfx(S_BACK); else sfx(S_OK); }
		else if (tf && webSel == 2) web_start(0); else { strcpy(webUrl, marks[webSel - k0].url); web_start(1); }
	}
}
// ---- settings ------------------------------------------------------------------------------------
static void quit(void) { cfg_save(); snd_stop(); sceKernelExitGame(); }
static void settings(void) {
	enum { NS = 7 }; const char *L[NS] = {_(T_LANGUAGE), _(T_SFX), _(T_MUSIC), _(T_SORT), _(T_BOOTANIM), _(T_ABOUT), _(T_EXITXMB)}; const Spr IC[NS] = {I_GLOBE, I_SPK, I_NOTE, I_SORT, I_CLOCK, I_INFO, I_POWER};
	const char *Vl[NS] = {_(T_LANGNAME), cfg.sfx ? _(T_ON) : _(T_OFF), cfg.music ? _(T_ON) : _(T_OFF), cfg.sort ? _(T_BYNAME) : _(T_BYRECENT), cfg.shortBoot ? _(T_SHORT) : _(T_FULL), "Lintang Launcher 1.7.1", ""}; int i;
	float a = eio(seg(t, .08f, .34f)) * (1 - leave); room(1, 0); if (leave > 0) leave = cl(leave + dt / .18f); static float sw; sw = ap(sw, 0, 9);
	if (leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	text(F_L, 30, 12, _(T_SETTINGS), W(a), 0); setY = ap(setY, setSel, 20);
	float fy = 49 + setY * 28; rrect(71, fy + 1, 338, 25, 10, W(a * .07f)); frame(68, fy - 2, 344, 31, 13, a);
	for (i = 0; i < NS; i++) { float k = eo((t - .06f - i * .03f) / .3f), y = 49 + i * 28 + 8 * (1 - k), v = a * k * (1 - sw); icon(IC[i], 82, (int)y + 4, W(a * k * .95f)); text(F_M, 114, y + 5, L[i], W(v), 0); textr(F_M, 398, y + 5, Vl[i], W(v * .66f)); }
	hints(_(T_CHANGE), a);
	if (leave > 0 || t < .2f) return;
	if ((hit & PSP_CTRL_UP) && setSel) { setSel--; sfx(S_NAV); } if ((hit & PSP_CTRL_DOWN) && setSel < NS - 1) { setSel++; sfx(S_NAV); }
	if ((hit & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) || homeKey) { leave = .01f; sfx(S_BACK); cfg_save(); return; }
	if ((hit & PSP_CTRL_CROSS) || ((hit & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) && setSel < 5)) {
		if (setSel == 0) { cfg.lang = (cfg.lang + ((hit & PSP_CTRL_LEFT) ? LANGS - 1 : 1)) % LANGS; sw = 1; cfg_save(); } // the labels fade back in translated
		if (setSel == 1) sfxOn = cfg.sfx = !cfg.sfx; if (setSel == 2) { cfg.music = !cfg.music; musicVol = cfg.music ? 135 : 0; }
		if (setSel == 3) { cfg.sort = !cfg.sort; build(); cur[0] = cur[1] = 0; } if (setSel == 4) cfg.shortBoot = !cfg.shortBoot;
		if (setSel == 5) say(_(T_ABOUTTEXT)); if (setSel == 6) quit(); sfx(S_OK);
	}
}
static void exit_box(void) {
	static float a; a = askExit ? cl(a + dt / .16f) : cl(a - dt / .14f); if (a <= 0) return;
	float e = eo(a), y = 92 + 8 * (1 - e); grad(0, 0, 480, 272, K(.62f * e), K(.62f * e), K(.62f * e), K(.62f * e)); rrect(120, y, 240, 88, 22, rgba(40, 43, 54, e * .97f)); rline(120, y, 240, 88, 22, 1.2f, W(e * .14f));
	textc(F_B, 240, y + 16, _(T_EXITQ), W(e)); float w1 = textw(F_S, _(T_EXIT)) + 18, w2 = textw(F_S, _(T_CANCEL)) + 18; int hx = (int)(240 - (w1 + w2 + 34) / 2); hint(hx, y + 54, B_X, _(T_EXIT), e); hint(hx + (int)w1 + 34, y + 54, B_O, _(T_CANCEL), e);
	if (!askExit || a < 1) return;
	if (hit & PSP_CTRL_CROSS) quit(); if ((hit & PSP_CTRL_CIRCLE) || homeKey) { askExit = 0; sfx(S_BACK); }
}
// ---- boot, prompt, enter -------------------------------------------------------------------------
static float T0; // when the dust appeared
static void to_prompt(void) { st = PROMPT; t = 0; }
static int go_pressed(void) { return homeKey || (hit & (PSP_CTRL_CROSS | PSP_CTRL_START)); }
static char webErr[64], lastFilm[300]; static int fromWeb; // the browser (1) or the film player (2) just handed back to us: skip the opening and return to where it started
static void came_back(void) { // say what went wrong, if anything did
	if (!webErr[0]) return; if (fromWeb == 2 && webErr[0] == 'F') say(vd_why(atoi(webErr + 1))); else snprintf(toast, sizeof toast, fromWeb == 2 ? _(T_VIDEOFAIL) : _(T_WEBFAIL), webErr); toastT = 6; webErr[0] = 0;
}
static void boot(void) {
	if (fromWeb) { T0 = clk - 4; st = ENTER; t = .3f; return; }
	static int played; float o = cfg.shortBoot ? 2.6f : 0, b = t + o;
	if (!played && b >= 1.35f) { played = 1; if (!cfg.shortBoot) sfx(S_BOOT); musicOpen = 40; musicVol = cfg.music ? 95 : 0; }
	float lo = seg(b, .15f, .5f) * (1 - seg(b, 1.25f, 1.6f)); if (lo > 0) { sprc(MARK, 240, 118, 40, W(lo)); textc(F_L, 240, 148, "Lintang", W(lo)); }
	float g = eio(seg(b, 1.6f, 2.9f)) * (1 - eio(seg(b, 3.3f, 4.1f))); // the unfocused teal glow
	if (g > 0) { blend(1); sprc(BOKEH, 214, 168, 330 + 26 * b, rgba(0, 44, 60, g * .75f)); sprc(BOKEH, 292, 128, 250 + 34 * b, rgba(0, 34, 50, g * .7f)); float h = seg(b, 3, 3.3f) * (1 - seg(b, 3.4f, 3.9f)); sprc(BOKEH, 200, 72, 56, rgba(120, 150, 150, h * .34f)); sprc(BOKEH, 204, 118, 46, rgba(120, 150, 150, h * .28f)); sprc(BOKEH, 330, 236, 40, rgba(120, 150, 150, h * .3f)); blend(0); }
	if (b >= 3.05f && T0 == 0) T0 = clk;
	room(eio(seg(b, 3.7f, 5.0f)), seg(b, 4, 5.4f)); if (T0) dust(clk - T0, 1 - .55f * seg(b, 4.3f, 5.8f), seg(b, 3.05f, 3.3f), 0);
	if (b > 5.6f) to_prompt(); else if (t > .3f && (go_pressed() || (hit & PSP_CTRL_CIRCLE))) { if (!T0) T0 = clk - 4; to_prompt(); musicOpen = 40; musicVol = cfg.music ? 95 : 0; }
}
static float dens = .45f, pp;
static void prompt(void) {
	room(1, 0); dens = cl(dens + dt * .09f); dust(clk - T0, dens, 1, 0);
	textc(F_M, 240, 58, kmod ? _(T_PRESS_PS) : _(T_PRESS_X), W(seg(t, .1f, .25f) * .92f));
	pp = t < .9f ? 3.2f : fmodf(t - .9f, 3.4f); button(240, 141, pp, seg(t, .3f, .42f));
	if (t > .25f && go_pressed()) { st = ENTER; t = 0; sfx(S_OK); }
}
static void enter(void) {
	static int s; float f = 1 - seg(t, .1f, .25f); room(1, seg(t, .1f, 1.2f)); dust(clk - T0, 1, 1 - eio(seg(t, .4f, .95f)), eo(t / .9f));
	textc(F_M, 240, 58, kmod ? _(T_PRESS_PS) : _(T_PRESS_X), W(f * .92f)); button(240, 141, .25f + t, f);
	if (scanDone && !s) { s = 1; build(); if (!nv[0] && nv[1]) tab = 1; if (fromWeb) { tab = 2; cur[2] = fromWeb == 2 ? M_VIDEO : M_WEB; scanWant = 7; } reset_focus(); rest = 1; }
	if (s && t > .3f) { hero_pick(); }
	if (s && fromWeb == 2 && scanState[2] < 2 && t < 6) return;
	if (s && t > .85f && (heroCur >= 0 || !curGame() || t > 1.9f)) { st = HOME; ht = 0; rest = 1; infoA = 0; heroA = 1; sfx(S_ENTER); musicOpen = 256; musicVol = cfg.music ? 135 : 0; if (fromWeb == 2 && nVideos) { int i; for (i = 0; i < nVideos; i++) if (!strcmp(videos[i].path, lastFilm)) vdSel = i; ht = 1.2f; st = VIDEO; t = 0; leave = 0; } came_back(); return; }
	if (t > 1.4f) { int i; for (i = 0; i < 3; i++) sprc(DISC, 230 + i * 10, 141, 5, W((.35f + .35f * sinf(clk * 6 - i)) * seg(t, 1.4f, 1.7f))); }
}
static void launching(void) {
	if (next == GRID) { t -= dt; float k = t; t = 1; int h = hit; hit = 0; st = LAUNCH; grid(); hit = h; t = k + dt; st = LAUNCH; } else { home_step(); home_draw(1, eio(t / .8f)); }
	float e = eio(seg(t, .12f, .62f)); grad(0, 0, 480, 272, rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e));
	if (t > .85f) {
		u32 was = go->last; mark_played(go); int r = launch(go); go->last = was; // only comes back if it failed
		say(r == (int)0x8002013A ? _(T_NEEDCFW) : _(T_CANTRUN)); sfx(S_BACK); musicVol = cfg.music ? 135 : 0; if (wasPlaying) plPaused = 0; st = HOME; next = -1; ht = 1.0f; infoA = 0; rest = 0; reset_focus();
	}
}
// ---- main ----------------------------------------------------------------------------------------
static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize n, void *a) { sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, 0)); sceKernelSleepThreadCB(); return 0; }
static void home_module(void) {
	char p[300]; snprintf(p, sizeof p, "%sHOMEKEY.PRX", appDir); if (!have_cfw()) return;
	SceUID m = kuKernelLoadModule(p, 0, 0); u32 arg = (u32)kflag; int s = 0; if (m < 0) return;
	sceKernelDcacheWritebackInvalidateRange((void *)kflag, 64); if (sceKernelStartModule(m, 4, &arg, &s, 0) < 0) return;
	sceKernelDelayThread(40000); volatile u32 *f = (u32 *)((u32)kflag | 0x40000000); if (*f & 0x100) { kmod = 1; sceImposeSetHomePopup(0); }
}
static void input(void) {
	static int old, oldHome; static float rep; SceCtrlData c; sceCtrlPeekBufferPositive(&c, 1); int b = c.Buttons;
	if (c.Lx < 50) b |= PSP_CTRL_LEFT; if (c.Lx > 205) b |= PSP_CTRL_RIGHT; if (c.Ly < 50) b |= PSP_CTRL_UP; if (c.Ly > 205) b |= PSP_CTRL_DOWN;
	pad = b; hit = b & ~old; int d = PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_UP | PSP_CTRL_DOWN;
	if ((b & d) && (b & d) == (old & d)) { rep += dt; if (rep > .36f) { hit |= b & d; rep -= .11f; } } else rep = 0;
	int h = kmod && (*(volatile u32 *)((u32)kflag | 0x40000000) & 1); // without the module HOME opens the system's own exit prompt
	homeKey = h && !oldHome; oldHome = h; old = b;
}
int main(int argc, char **argv) {
	SceUID th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, PSP_THREAD_ATTR_USER, 0); if (th >= 0) sceKernelStartThread(th, 0, 0);
	scePowerSetClockFrequency(333, 333, 166); sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
	gfx_init(); bg.px = malloc(512 * 272 * 4 + 16); if (!bg.px) sceKernelExitGame(); bg.px = (void *)(((u32)bg.px + 15) & ~15); swizzle(bg.px, bin_bg, 2048, 272); sceKernelDcacheWritebackAll();
	if (argc > 1 && (!strcmp(argv[1], "web") || !strcmp(argv[1], "video"))) { fromWeb = argv[1][0] == 'v' ? 2 : 1; if (argc > 3) snprintf(lastFilm, sizeof lastFilm, "%s", argv[3]); if (argc > 2 && strcmp(argv[2], "ok")) snprintf(webErr, sizeof webErr, "%s", argv[2]); }
	dust_init(); games_start(argc > 0 ? argv[0] : 0); sfxOn = cfg.sfx; plShuffle = cfg.shuffle; plRepeat = cfg.repeat; snd_init(); home_module();
	u64 a, b; u32 res = sceRtcGetTickResolution(); sceRtcGetCurrentTick(&a);
	for (;;) {
		sceRtcGetCurrentTick(&b); dt = (float)(u32)(b - a) / res; a = b; if (dt > .05f) dt = .05f; if (dt < .001f) dt = .001f; clk += dt; t += dt; frameNo++;
		input(); int h = hit, hk = homeKey, modal = askExit; if (modal) hit = homeKey = 0;
		gfx_begin();
		switch (st) { case BOOT: boot(); break; case PROMPT: prompt(); break; case ENTER: enter(); break; case HOME: home_step(); home_draw(1, 0); break; case GRID: grid(); break; case SETTINGS: settings(); break; case GALLERY: gallery(1); break; case PHOTO: viewer(); break; case MUSIC: music(); break; case WEB: web(); break; case VIDEO: video(); break; case LAUNCH: launching(); }
		if (modal) { hit = h; homeKey = hk; } exit_box();
		if (toastT > 0) { toastT -= dt; float k = eo((3.2f - toastT) / .25f) * cl(toastT / .3f), w = textw(F_M, toast) + 32, ty = st == PHOTO || st == MUSIC ? 180 : st == WEB || st == VIDEO ? 200 : 232; rrect(240 - w / 2, ty + 8 * (1 - k), w, 28, 14, rgba(44, 47, 58, k * .96f)); textc(F_M, 240, ty + 6 + 8 * (1 - k), toast, W(k)); }
		scePowerTick(0); gfx_end();
	}
	return 0;
}
