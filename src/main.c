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
enum { BOOT, PROMPT, ENTER, HOME, GRID, SETTINGS, LAUNCH };
static int st = BOOT, pad, hit, homeKey, tab, topFocus, area, askExit, setSel; // area: 0 tiles, 1 play button, 2 top bar
static float t, dt = 1 / 60.f, clk, ht, rest, press, toastT; static char toast[160];
static volatile u32 __attribute__((aligned(64))) kflag[16]; static int kmod;
static Img bg = {0, 512, 512, 480, 272, 512, 0};
static int view[2][MAXG], nv[2], cur[2]; static float foc[ROWMAX + 1], heroA = 1, infoA, nameA, tabA;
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
static void frame(float x, float y, float w, float h, float a) { // focus outline with a glint that travels round it
	nine(RO6, 6, x, y, w, h, W(a * .92f)); float per = 2 * (w + h), p = fmodf(clk * 150, per * 2.2f); if (p > per) return;
	float gx, gy; if (p < w) { gx = x + p; gy = y + 1; } else if (p < w + h) { gx = x + w - 1; gy = y + p - w; } else if (p < 2 * w + h) { gx = x + w - (p - w - h); gy = y + h - 1; } else { gx = x + 1; gy = y + h - (p - 2 * w - h); }
	blend(1); sprc(GLOW, gx, gy, 24, W(a * .55f)); blend(0);
}
static int rowN(void) { int n = nv[tab] < ROWMAX ? nv[tab] : ROWMAX; return n + 1; } // last tile opens the library
static Game *curGame(void) { return cur[tab] < rowN() - 1 ? games[view[tab][cur[tab]]] : 0; }
static int sortKind; static int cmp(const void *a, const void *b) { Game *x = games[*(int *)a], *y = games[*(int *)b]; if (!sortKind && x->last != y->last) return x->last > y->last ? -1 : 1; return strcasecmp(x->name, y->name); }
static void build(void) { int i; nv[0] = nv[1] = 0; for (i = 0; i < nGames; i++) { int k = games[i]->type == G_HB; view[k][nv[k]++] = i; } sortKind = cfg.sort; qsort(view[0], nv[0], sizeof(int), cmp); qsort(view[1], nv[1], sizeof(int), cmp); }
static void reset_focus(void) { int i; for (i = 0; i <= ROWMAX; i++) foc[i] = i == cur[tab]; }
static void tile(Game *g, float x, float y, float w, float h, float crop, float a) {
	if (g && g->icoState == 1) rimg(&g->ico, x, y, w, h, 5, crop, W(a));
	else { nine(RR6, 6, x, y, w, h, rgba(38, 41, 52, a * .92f)); Spr s = !g ? I_GRID : g->type == G_HB ? I_CODE : I_DISC; if (g && !g->icoState) a *= .35f + .25f * sinf(clk * 5); float d = 20 + 20 * cl((h - 36) / 61); spr(s, x + (w - d) / 2, y + (h - d) / 2, d, d, W(a * .9f)); }
}
static void size_str(u64 b, char *o) { if (b >= 1u << 30) sprintf(o, "%d%c%02d GB", (int)(b >> 30), cfg.lang == L_EN || cfg.lang == L_JA ? '.' : ',', (int)(((b & ((1 << 30) - 1)) * 100) >> 30)); else if (b >= 1 << 20) sprintf(o, "%d MB", (int)(b >> 20)); else sprintf(o, "%d KB", (int)(b >> 10)); }
static void when_str(u32 l, char *o) {
	ScePspDateTime d; time_t n = 0; if (!l) { strcpy(o, _(T_NEVER)); return; }
	sceRtcGetCurrentClockLocalTime(&d); sceRtcGetTime_t(&d, &n); int k = (int)((u32)n / 86400) - (int)(l / 86400);
	if (k <= 0) strcpy(o, _(T_TODAY)); else if (k == 1) strcpy(o, _(T_YESTERDAY)); else if (k < 60) sprintf(o, _(T_DAYS), k); else sprintf(o, _(T_MONTHS), k / 30);
}
static void topbar(float a) {
	const char *N[2] = {_(T_GAMES), _(T_HOMEBREW)}; int i; float x = 42; char b[16]; ScePspDateTime d;
	for (i = 0; i < 2; i++) { int f = i == tab; float w = textw(F_B, N[i]); if (area == 2 && topFocus == i && st == HOME) frame(x - 8, 5, w + 16, 22, a); text(f ? F_B : F_M, x, 8, N[i], W(a * (f ? 1 : .62f)), 0); x += w + 24; }
	sceRtcGetCurrentClockLocalTime(&d); sprintf(b, "%02d:%02d", d.hour, d.minute); textr(F_M, 462, 8, b, W(a * .95f));
	int p = scePowerIsBatteryExist() ? scePowerGetBatteryLifePercent() : -1;
	if (p >= 0) { icon(BATT, 402, 11, W(a * .85f)); spr(WHITE, 404, 14, 13.4f * cl(p / 100.f), 5.4f, p < 15 ? rgba(255, 96, 80, a) : W(a * .9f)); if (scePowerIsBatteryCharging()) icon(I_BOLT, 382, 7, W(a * .8f)); }
	if (area == 2 && topFocus == 2 && st == HOME) sprc(DISC, 362, 17, 26, W(a)); icon(I_GEAR, 352, 7, area == 2 && topFocus == 2 && st == HOME ? K(a) : W(a * .9f));
}
static void hint(float x, float y, Spr s, const char *l, float a) { icon(s, x, y + 1, W(a * .85f)); text(F_S, x + 18, y + 1, l, W(a * .85f), 0); }

static void hints(const char *act, float a) { float x = 452 - textw(F_S, _(T_BACK)) - 18; hint((int)x, 251, B_O, _(T_BACK), a); hint((int)(x - textw(F_S, act) - 34), 251, B_X, act, a); }

// ---- home ----------------------------------------------------------------------------------------
static void hero_pick(void) { // PS5-style: the picture follows shortly after the cursor stops
	Game *g = curGame(); int i, w = g ? view[tab][cur[tab]] : -2;
	if (rest < .16f) return;
	if (!g) { if (heroCur >= 0 && heroPrev < 0) { heroPrev = heroCur; heroCur = -1; heroA = 0; } return; } // library: back to the plain room
	if (heroCur >= 0 && heroes[heroCur].game == w) return;
	for (i = 0; i < NHERO; i++) if (heroes[i].state == 2 && heroes[i].game == w) { if (heroA < 1 && heroPrev >= 0) return; heroPrev = heroCur; heroCur = i; heroA = 0; return; }
	heroWant = w;
}
static void home_draw(float a, float zoomOut) {
	int i, n = rowN(); float X[ROWMAX + 1], Wd[ROWMAX + 1], anchor = 0, L = 0, grow = eio(seg(ht, .8f, 1.12f)), bgA = eio(seg(ht, .22f, .55f)); Game *g = curGame();
	float z = 1.09f - .09f * eo(ht / 1.5f) + zoomOut * .12f;
	if (ht < .6f) room(a, 0); else if (heroCur < 0 || bgA < 1) room(a, 0);
	if (heroPrev >= 0 && heroA < 1) full(&heroes[heroPrev].im, z, a * bgA * (heroCur < 0 ? 1 - eio(heroA) : 1), 255);
	if (heroCur >= 0) full(&heroes[heroCur].im, z, a * bgA * eio(heroA), 255);
	float sh = a * bgA * (heroCur < 0 ? (heroPrev >= 0 ? 1 - .7f * heroA : .3f) : 1); // shading so text stays readable on any picture
	grad(0, 0, 480, 96, K(sh * .72f), K(sh * .62f), K(0), K(0)); grad(0, 60, 330, 212, K(sh * .48f), K(0), K(sh * .86f), K(0)); grad(0, 176, 480, 96, K(0), K(0), K(sh * .72f), K(sh * .55f));
	for (i = 0; i < n; i++) { float f = foc[i] * grow; Wd[i] = 36 + 61 * f; X[i] = L; anchor += foc[i] * L; L += Wd[i] + 5; }
	float slide = 200 * (1 - eo(ht / .72f)), ry = 36 + 7 * (1 - grow), da = area == 0 ? 1 : .75f;
	for (i = 0; i < n; i++) {
		float k = eo((ht - .05f - i * .04f) / .32f), x = 42 + X[i] - anchor + slide * (1 + i * .03f), w = Wd[i], h = 36 + 61 * foc[i] * grow, s = .3f + .7f * k; if (x > 490 || x + w < -10 || k <= 0) continue;
		if (i == cur[tab] && area == 0) s *= 1 - .05f * press;
		float aa = a * k * da * (.86f + .14f * foc[i]), cx = x + w / 2, cy = ry + h / 2; Game *q = i < n - 1 ? games[view[tab][i]] : 0;
		nine(RR6, 6, cx - w * s / 2 - 1, cy - h * s / 2, w * s + 2, h * s + 2, K(aa * .35f)); tile(q, cx - w * s / 2, cy - h * s / 2, w * s, h * s, 1, aa);
		if (i == cur[tab] && area == 0) frame(x - 3, ry - 3, w + 6, h + 6, a * grow * foc[i]);
	}
	float ta = a * seg(ht, .9f, 1.2f); topbar(ta);
	const char *nm = g ? g->name : _(T_LIBRARY); text(F_M, 42 + 97 + 7, 36 + 41, nm, W(a * nameA * seg(ht, 1.2f, 1.4f)), 300);
	float ia = a * eio(infoA) * eio(seg(ht, 1.3f, 1.55f)), yo = 6 * (1 - eo(infoA)); char b[4][48]; int k;
	if (ia > 0 && g) {
		snprintf(b[0], 48, "%s%s%s", (g->type == G_ISO ? _(T_PSPGAME) : g->type == G_UMD ? "UMD" : g->type == G_PSN ? "PSN" : g->type == G_PS1 ? "PS1" : _(T_HOMEBREW)), g->id[0] ? "  |  " : "", g->id); text(F_S, 42, 141 + yo, b[0], W(ia * .8f), 0);
		text(F_L, 41, 154 + yo, g->name, W(ia), 396);
		float pf = area == 1 ? 1 : 0; float pw = 48 + textw(F_B, _(T_PLAY)); if (pw < 104) pw = 104; float px = 42 + (pw - 20 - textw(F_B, _(T_PLAY))) / 2; nine(RR12, 12, 42, 187 + yo, pw, 26, pf ? W(ia) : rgba(90, 94, 108, ia * .62f)); if (pf) nine(RO12, 12, 39, 184 + yo, pw + 6, 32, W(ia)); u32 c = pf ? rgba(16, 17, 22, ia) : W(ia); icon(B_X, (int)px, 193 + (int)yo, c); text(F_B, (int)px + 20, 191 + yo, _(T_PLAY), c, 0);
		const char *H[3] = {_(T_LASTPLAYED), _(T_SIZE), _(T_LOCATION)}; when_str(g->last, b[1]); if (g->type == G_UMD) strcpy(b[2], _(T_DISC)); else size_str(g->size, b[2]);
		if (g->type == G_UMD) strcpy(b[3], _(T_UMDDRIVE)); else snprintf(b[3], 48, "%s", strncmp(g->path, "ef0", 3) ? _(T_MS) : _(T_INTERNAL));
		static const float CW[3] = {118, 92, 118}; float x = 42; for (k = 0; k < 3; k++) { float ca = ia * eo((infoA * 1.5f - k * .2f)), cy = 226 + yo * (1 + k); nine(RR6, 6, x, cy, CW[k], 36, rgba(66, 70, 84, ca * .42f)); text(F_S, x + 9, cy + 3, H[k], W(ca * .62f), 0); text(F_M, x + 9, cy + 16, b[k + 1], W(ca), CW[k] - 14); x += CW[k] + 6; }
	} else if (ia > 0) {
		char c[64]; text(F_L, 41, 154 + yo, nv[tab] ? _(T_LIBRARY) : tab ? _(T_NOHB) : _(T_NOGAMES), W(ia), 0);
		if (nv[tab]) { sprintf(c, tab ? _(T_NHB) : _(T_NGAMES), nv[tab]); text(F_M, 42, 185 + yo, c, W(ia * .8f), 0); hint(42, 212 + yo, B_X, _(T_OPENALL), ia); }
		else { text(F_M, 42, 185 + yo, tab ? _(T_COPYHB) : _(T_COPYISO), W(ia * .8f), 0); }
	}
}
static void move(int d) { int n = rowN(), c = cur[tab] + d; if (c < 0 || c >= n) return; cur[tab] = c; rest = 0; infoA = 0; nameA = 0; sfx(S_NAV); }
static void set_tab(int k) { if (k == tab) return; tab = k; area = area == 2 ? 2 : 0; reset_focus(); rest = 0; infoA = nameA = 0; ht = 1.15f; tabA = 0; sfx(S_TAB); }
static void start_game(Game *g) { go = g; st = LAUNCH; t = 0; sfx(S_OK); musicVol = 0; }
static void home_step(void) {
	int i; float s = 0; ht += dt; rest += dt; press = ap(press, (pad & PSP_CTRL_CROSS) ? 1 : 0, 25);
	for (i = 0; i <= ROWMAX; i++) { foc[i] = ap(foc[i], i == cur[tab], 17); if (foc[i] < .001f) foc[i] = 0; s += foc[i]; } if (s > 0) for (i = 0; i <= ROWMAX; i++) foc[i] /= s;
	heroA = cl(heroA + dt / .28f); if (heroA >= 1) heroPrev = -1;
	hero_pick(); nameA = ap(nameA, 1, 20); Game *g = curGame(); int ready = !g || (heroCur >= 0 && heroes[heroCur].game == view[tab][cur[tab]]); if (rest > .24f && (ready || rest > 1.2f)) infoA = cl(infoA + dt / .26f);
	int c = cur[tab]; icoWant = -1; for (i = 0; i < ROWMAX && icoWant < 0; i++) { int k; for (k = -1; k <= 1; k += 2) { int j = c + i * k; if (j >= 0 && j < nv[tab] && !games[view[tab][j]]->icoState) { icoWant = view[tab][j]; break; } } }
	if (ht < .9f || st != HOME) return;
	if (homeKey) { askExit = 1; sfx(S_TAB); return; }
	if (hit & PSP_CTRL_LTRIGGER) set_tab(0); if (hit & PSP_CTRL_RTRIGGER) set_tab(1);
	if (hit & PSP_CTRL_START) { st = SETTINGS; t = 0; leave = 0; sfx(S_OK); return; }
	if (area == 2) {
		if ((hit & PSP_CTRL_LEFT) && topFocus > 0) { topFocus--; sfx(S_NAV); } if ((hit & PSP_CTRL_RIGHT) && topFocus < 2) { topFocus++; sfx(S_NAV); }
		if (hit & (PSP_CTRL_DOWN | PSP_CTRL_CIRCLE)) { area = 0; sfx(S_NAV); }
		if (hit & PSP_CTRL_CROSS) { if (topFocus == 2) { st = SETTINGS; t = 0; leave = 0; sfx(S_OK); } else set_tab(topFocus); }
		return;
	}
	if (hit & PSP_CTRL_LEFT) move(-1); if (hit & PSP_CTRL_RIGHT) move(1);
	if (hit & PSP_CTRL_UP) { if (area) area = 0; else { area = 2; topFocus = tab; } sfx(S_NAV); }
	if ((hit & PSP_CTRL_DOWN) && !area && curGame()) { area = 1; sfx(S_NAV); }
	if ((hit & PSP_CTRL_CIRCLE) && area) { area = 0; sfx(S_BACK); }
	if (area && !curGame()) area = 0;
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
		float e = cl((y + 34) / 40) * cl((250 - y) / 30); tile(games[view[tab][i]], x - 2.5f * f, y - 1.5f * f, w, h, 0, a * k * e * (.8f + .2f * f)); if (i == gridSel) frame(x - 5.5f, y - 4.5f, w + 6, h + 6, a * f);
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
// ---- settings ------------------------------------------------------------------------------------
static void quit(void) { cfg_save(); snd_stop(); sceKernelExitGame(); }
static void settings(void) {
	enum { NS = 7 }; const char *L[NS] = {_(T_LANGUAGE), _(T_SFX), _(T_MUSIC), _(T_SORT), _(T_BOOTANIM), _(T_ABOUT), _(T_EXITXMB)}; const Spr IC[NS] = {I_GLOBE, I_SPK, I_NOTE, I_SORT, I_CLOCK, I_INFO, I_POWER};
	const char *Vl[NS] = {_(T_LANGNAME), cfg.sfx ? _(T_ON) : _(T_OFF), cfg.music ? _(T_ON) : _(T_OFF), cfg.sort ? _(T_BYNAME) : _(T_BYRECENT), cfg.shortBoot ? _(T_SHORT) : _(T_FULL), "Lintang Launcher 1.3", ""}; int i;
	float a = eio(seg(t, .08f, .34f)) * (1 - leave); room(1, 0); if (leave > 0) leave = cl(leave + dt / .18f); static float sw; sw = ap(sw, 0, 9);
	if (leave >= 1) { st = HOME; ht = 1.2f; infoA = 0; rest = 0; reset_focus(); return; }
	text(F_L, 30, 12, _(T_SETTINGS), W(a), 0); setY = ap(setY, setSel, 20);
	float fy = 49 + setY * 28; grad(70, fy, 340, 27, W(a * .10f), W(a * .02f), W(a * .10f), W(a * .02f)); frame(68, fy - 2, 344, 31, a);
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
	float e = eo(a), y = 92 + 8 * (1 - e); grad(0, 0, 480, 272, K(.62f * e), K(.62f * e), K(.62f * e), K(.62f * e)); nine(RR12, 12, 120, y, 240, 88, rgba(40, 43, 54, e * .97f)); nine(RO12, 12, 120, y, 240, 88, W(e * .12f));
	textc(F_B, 240, y + 16, _(T_EXITQ), W(e)); float w1 = textw(F_S, _(T_EXIT)) + 18, w2 = textw(F_S, _(T_CANCEL)) + 18; int hx = (int)(240 - (w1 + w2 + 34) / 2); hint(hx, y + 54, B_X, _(T_EXIT), e); hint(hx + (int)w1 + 34, y + 54, B_O, _(T_CANCEL), e);
	if (!askExit || a < 1) return;
	if (hit & PSP_CTRL_CROSS) quit(); if ((hit & PSP_CTRL_CIRCLE) || homeKey) { askExit = 0; sfx(S_BACK); }
}
// ---- boot, prompt, enter -------------------------------------------------------------------------
static float T0; // when the dust appeared
static void to_prompt(void) { st = PROMPT; t = 0; }
static int go_pressed(void) { return homeKey || (hit & (PSP_CTRL_CROSS | PSP_CTRL_START)); }
static void boot(void) {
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
	if (scanDone && !s) { s = 1; build(); if (!nv[0] && nv[1]) tab = 1; reset_focus(); rest = 1; }
	if (s && t > .3f) { hero_pick(); }
	if (s && t > .85f && (heroCur >= 0 || !curGame() || t > 1.9f)) { st = HOME; ht = 0; rest = 1; infoA = 0; heroA = 1; sfx(S_ENTER); musicOpen = 256; musicVol = cfg.music ? 135 : 0; return; }
	if (t > 1.4f) { int i; for (i = 0; i < 3; i++) sprc(DISC, 230 + i * 10, 141, 5, W((.35f + .35f * sinf(clk * 6 - i)) * seg(t, 1.4f, 1.7f))); }
}
static void launching(void) {
	if (next == GRID) { t -= dt; float k = t; t = 1; int h = hit; hit = 0; st = LAUNCH; grid(); hit = h; t = k + dt; st = LAUNCH; } else { home_step(); home_draw(1, eio(t / .8f)); }
	float e = eio(seg(t, .12f, .62f)); grad(0, 0, 480, 272, rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e), rgba(0, 0, 0, e));
	if (t > .85f) {
		u32 was = go->last; mark_played(go); int r = launch(go); go->last = was; // only comes back if it failed
		say(r == (int)0x8002013A ? _(T_NEEDCFW) : _(T_CANTRUN)); sfx(S_BACK); musicVol = cfg.music ? 135 : 0; st = HOME; next = -1; ht = 1.0f; infoA = 0; rest = 0; reset_focus();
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
	dust_init(); games_start(argc > 0 ? argv[0] : 0); sfxOn = cfg.sfx; snd_init(); home_module();
	u64 a, b; u32 res = sceRtcGetTickResolution(); sceRtcGetCurrentTick(&a);
	for (;;) {
		sceRtcGetCurrentTick(&b); dt = (float)(u32)(b - a) / res; a = b; if (dt > .05f) dt = .05f; if (dt < .001f) dt = .001f; clk += dt; t += dt;
		input(); int h = hit, hk = homeKey, modal = askExit; if (modal) hit = homeKey = 0;
		gfx_begin();
		switch (st) { case BOOT: boot(); break; case PROMPT: prompt(); break; case ENTER: enter(); break; case HOME: home_step(); home_draw(1, 0); break; case GRID: grid(); break; case SETTINGS: settings(); break; case LAUNCH: launching(); }
		if (modal) { hit = h; homeKey = hk; } exit_box();
		if (toastT > 0) { toastT -= dt; float k = eo((3.2f - toastT) / .25f) * cl(toastT / .3f), w = textw(F_M, toast) + 32; nine(RR12, 12, 240 - w / 2, 232 + 8 * (1 - k), w, 28, rgba(44, 47, 58, k * .96f)); textc(F_M, 240, 238 + 8 * (1 - k), toast, W(k)); }
		scePowerTick(0); gfx_end();
	}
	return 0;
}
