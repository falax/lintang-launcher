// Lintang's video player. A program of its own, like the web helper: it gets all the memory, and if a film upsets the
// decoder the launcher is not affected. argv: [0] this file, [1] film, [2] launcher to return to, [3] second to start at
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <pspgu.h>
#include <psppower.h>
#include <pspsdk.h>
#include <pspimpose_driver.h>
#include <psploadexec_kernel.h>
#include <math.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/app.h"
#include "../src/lang.h"
#include "video.h"
PSP_MODULE_INFO("LintangVideo", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1); PSP_HEAP_THRESHOLD_SIZE_KB(3072); // the rest is for the system's codec modules and our threads
int sctrlKernelLoadExecVSHWithApitype(int apitype, const char *file, struct SceKernelLoadExecVSHParam *param); int kuKernelLoadModule(const char *path, int flags, void *opt);
#define X(id, ...) {__VA_ARGS__},
const char *const TR[T_COUNT][LANGS] = {STRINGS(X)};
#undef X
Cfg cfg; static char film[300], back[256] = "ms0:/PSP/GAME/LINTANG/EBOOT.PBP", self[256], dir[256], why[64] = "ok"; static Mp4 mp; static int startAt;
static u32 now(void) { return sceKernelGetSystemTimeLow(); }
void lg(const char *f, ...) { // a short report next to the program, so a problem on someone else's PSP can be understood
	static int first = 1; char b[200], p[300]; int n; va_list v; va_start(v, f); n = vsnprintf(b, sizeof b - 2, f, v); va_end(v); if (n > (int)sizeof b - 3) n = sizeof b - 3; b[n++] = '\n';
	snprintf(p, sizeof p, "%sVIDEO.LOG", dir); int fd = sceIoOpen(p, PSP_O_WRONLY | PSP_O_CREAT | (first ? PSP_O_TRUNC : PSP_O_APPEND), 0777); first = 0; if (fd >= 0) { sceIoWrite(fd, b, n); sceIoClose(fd); }
}
// ---- reading ------------------------------------------------------------------------------------------
typedef struct { u8 *b; int cap, n; u64 at; } Win; static Win wv, wa; static volatile int ioBad;
static int fetch(Win *w, u64 off, u32 size, u8 *dst) {
	if (off < w->at || off + size > w->at + w->n) {
		u64 a = off & ~2047ull; if (size + 2048 > (u32)w->cap) { sceIoLseek(mp.fd, off, PSP_SEEK_SET); return sceIoRead(mp.fd, dst, size) == (int)size; }
		w->n = 0; sceIoLseek(mp.fd, a, PSP_SEEK_SET); int r = sceIoRead(mp.fd, w->b, w->cap); if (r < 0) { ioBad = 1; return 0; } w->at = a; w->n = r; if (off + size > a + r) return 0;
	}
	memcpy(dst, w->b + (off - w->at), size); return 1;
}
// ---- decoded pictures and sound, waiting for their moment ---------------------------------------------
#define NFMAX 10
#define NB 64
static struct { u32 *px; int ms, ep; } fq[NFMAX]; static int NF, stride, fbytes; static volatile u32 fw, fr; // the picture on screen is fr - 1 and stays untouched
static struct { int ms, ep; } aq[NB]; static short *pcm; static volatile u32 aw, ar;
static volatile int epoch = 1, seekReq = -1, seekFwd, ready, paused = 1, quit, opened, failed, stage, eofV, eofA, hasA, aMs, aLive, clkMs, nShown, nDrop, nLate; static volatile u32 aT, beat;
static u8 *vbuf, *abuf; static Cur cv, ca; static int queue[40], nq, stale, npend, ipend, skipMs, audSkip, refused, drained, aBad; static u32 tDec, nDec;
static void q_add(int ms) { int i; if (nq >= 40) memmove(queue, queue + 1, --nq * sizeof *queue); for (i = nq++; i > stale && queue[i - 1] > ms; i--) queue[i] = queue[i - 1]; queue[i] = ms; }
static int q_pop(void) { int r; if (!nq) return -1; r = stale ? -1 : queue[0]; memmove(queue, queue + 1, --nq * sizeof *queue); if (stale) stale--; return r; } // pictures come out in display order
static void do_seek(void) {
	int want = seekReq, fwd = seekFwd, k, ms; u64 o; u32 z; s64 us; u32 i = mp4_at(&mp.v, (s64)want * 1000), key = mp4_key_before(&mp.v, i), nx;
	cur_set(&mp.v, &cv, key); ms = cur_get(&mp.v, &cv, &o, &z, &us) ? (int)(us / 1000) : 0; skipMs = ms;
	if (fwd && ms <= clkMs + 500) { nx = mp4_key_after(&mp.v, i); if (nx != 0xFFFFFFFF) { cur_set(&mp.v, &cv, nx); if (cur_get(&mp.v, &cv, &o, &z, &us) && us / 1000 < want + 15000) skipMs = ms = (int)(us / 1000); else { cur_set(&mp.v, &cv, key); skipMs = want; } } else skipMs = want; }
	else if (want - ms > 8000) skipMs = want; // key frames far apart: decode up to the right place instead
	if (hasA) { k = mp4_at(&mp.a, (s64)skipMs * 1000); cur_set(&mp.a, &ca, k > 2 ? k - 2 : 0); }
	audSkip = skipMs; stale = nq; npend = 0; eofV = eofA = drained = 0; ready = 0; refused = 0; sceKernelDcacheWritebackInvalidateAll(); epoch++; if (seekReq == want) seekReq = -1;
}
static int step_audio(void) {
	u64 o; u32 z; s64 us; int r; if (!hasA || eofA || aw - ar >= NB - 4) return 0; // the hardware still reads the last blocks it was given
	if (!cur_get(&mp.a, &ca, &o, &z, &us) || z > 8192 || !fetch(&wa, o, z, abuf)) { eofA = 1; return 1; } cur_next(&mp.a, &ca); stage = 1; short *d = pcm + (aw % NB) * 2048; r = codec_audio(abuf, z, d); stage = 0;
	if (r < 0) { if (!aBad++) lg("aac frame %08X", r); memset(d, 0, 4096); sceKernelDcacheWritebackRange(d, 4096); }
	if (us / 1000 < audSkip) return 1; aq[aw % NB].ms = (int)(us / 1000); aq[aw % NB].ep = epoch; aw++; return 1;
}
static int step_video(void) {
	int r, ms; if (ipend < npend) { // pictures the decoder has finished
		if (fw - fr >= (u32)NF - 1) return 0; ms = q_pop(); r = ipend++;
		if (ms < 0 || ms < skipMs - 1) return 1; if (ready && !paused && ms < clkMs - 120 && nLate < 8) { nLate++; nDrop++; return 1; } nLate = 0; // too late to show: save the work
		stage = 3; r = codec_picture(r, fq[fw % NF].px, stride, fbytes); stage = 0; if (r < 0) { lg("picture %08X", r); if (++refused > 5) { snprintf(why, sizeof why, "P%08X", r); failed = 1; } return 1; }
		fq[fw % NF].ms = ms; fq[fw % NF].ep = epoch; fw++; return 1;
	}
	if (eofV || fw - fr >= (u32)NF - 1) return 0;
	u64 o; u32 z; s64 us; if (!cur_get(&mp.v, &cv, &o, &z, &us) || !fetch(&wv, o, z, vbuf)) { // the end, or the file stops early
		if (!drained) { drained = 1; stage = 4; r = codec_drain(); stage = 0; npend = r > 0 ? r : 0; ipend = 0; return 1; } eofV = 1; return 1;
	}
	cur_next(&mp.v, &cv); if (!z) return 1; q_add((int)(us / 1000)); u32 t = now(); stage = 2; r = codec_video(&mp.v, vbuf, z); stage = 0; tDec += now() - t; nDec++; ipend = npend = 0;
	if (r < 0) { int i; for (i = nq - 1; i >= stale; i--) if (queue[i] == (int)(us / 1000)) { memmove(queue + i, queue + i + 1, (--nq - i) * sizeof *queue); break; } if (refused < 3) lg("refused %08X at %d ms, %u bytes", r, (int)(us / 1000), (unsigned)z); if (++refused >= 12) { snprintf(why, sizeof why, "D%08X", r); failed = 1; } return 1; }
	if (r > 0) refused = 0; npend = r;
	static int least = 99, seen; if (drained) return 1; // a decoder that threw its old pictures away after a jump would leave the labels late: put them right again
	int left = nq - r; if (left < least) least = left; if (++seen >= 24) { static int base = -2; if (base < 0) base = base == -2 ? -1 : least; /* the first round only fills the decoder */ else if (least > base && !stale) { int d = least - base; memmove(queue, queue + d, (nq - d) * sizeof *queue); nq -= d; } seen = 0; least = 99; }
	return 1;
}
static int worker(SceSize n, void *a) {
	int r, w; pspSdkDisableFPUExceptions(); r = codec_open(&mp.v, mp.hasA ? &mp.a : 0, &w); if (r < 0) { snprintf(why, sizeof why, "%d-%08X", w, r); lg("stopped at step %s", why); failed = 1; return 0; }
	hasA = mp.hasA && codec_has_audio(); // whatever is left after the codecs goes to waiting pictures
	int vb = mp.v.maxSize + 128, i; stride = mp.v.w > 512 ? 768 : 512; fbytes = stride * ((mp.v.h + 15) & ~15) * 4; vbuf = memalign(64, vb); abuf = memalign(64, 8256); wv.b = memalign(64, wv.cap = 128 * 1024); wa.b = memalign(64, wa.cap = 24 * 1024); pcm = memalign(64, NB * 4096);
	if (vbuf && abuf && wv.b && wa.b && pcm) for (NF = 0; NF < NFMAX; NF++) { void *spare = malloc(300000); if (!spare) break; fq[NF].px = memalign(64, fbytes); free(spare); if (!fq[NF].px) break; }
	lg("%dx%d profile %d level %d refs %d reorder %d, %u samples, audio %d Hz %d ch, %d buffers", mp.v.w, mp.v.h, mp.v.profile, mp.v.level, mp.v.refs, mp.v.reorder, (unsigned)mp.v.n, mp.hasA ? mp.a.rate : 0, mp.a.ch, NF); if (NF < 3) { strcpy(why, "MEM"); failed = 1; return 0; }
	for (i = 0; i < NF; i++) memset(fq[i].px, 0, fbytes); seekReq = startAt * 1000; do_seek(); opened = 1;
	while (!quit && !failed) {
		beat = now(); if (seekReq >= 0) { do_seek(); continue; }
		int did = 0; if (aw - ar < 12) did = step_audio(); if (step_video()) did = 1; if (!did && !step_audio()) sceKernelDelayThread(2000);
	}
	return 0;
}
static int speaker(SceSize n, void *a) { // hands finished sound to the hardware; everything else follows its clock
	int on = 0; while (!quit) {
		while (ar != aw && aq[ar % NB].ep != epoch) ar++;
		if (!opened || !hasA || paused || !ready || ar == aw) { if (ar == aw && ready) aLive = 0; sceKernelDelayThread(3000); continue; }
		if (!on) { int r = sceAudioSRCChReserve(1024, mp.a.rate, 2); if (r < 0) { lg("sound %08X", r); hasA = 0; aLive = 0; continue; } on = 1; }
		int k = ar % NB, ms = aq[k].ms; sceAudioSRCOutputBlocking(PSP_AUDIO_VOLUME_MAX, pcm + k * 2048); aMs = ms; aT = now(); aLive = 1; ar++;
	}
	if (on) { while (sceAudioOutput2GetRestSample() > 0) sceKernelDelayThread(2000); sceAudioSRCChRelease(); } return 0;
}
// ---- where each film was left -----------------------------------------------------------------------------
static void remember(int sec) { // VIDEO.TXT: second length path, newest first
	char p[300], t[320], l[400], *old = 0; int n = 0, k = 1; snprintf(p, sizeof p, "%sVIDEO.TXT", dir); snprintf(t, sizeof t, "%s.new", p); FILE *f = fopen(p, "r"); if (f) { fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); if (n > 0 && n < 100000 && (old = malloc(n + 1))) old[n = fread(old, 1, n, f)] = 0; fclose(f); }
	if (!(f = fopen(t, "w"))) { free(old); return; } fprintf(f, "%d %d %s\n", sec, (int)mp.len, film); char *s = old, *e;
	while (s && *s && k < 100) { if ((e = strchr(s, '\n'))) *e = 0; int a, b, at = 0; if (sscanf(s, "%d %d %n", &a, &b, &at) == 2 && at && strcmp(s + at, film)) { snprintf(l, sizeof l, "%s", s); fprintf(f, "%s\n", l); k++; } s = e ? e + 1 : 0; }
	int bad = ferror(f); if (fclose(f) || bad) { remove(t); free(old); return; } remove(p); rename(t, p); free(old);
}
static void leave_to(const char *file, const char *a1, const char *a2, const char *a3) {
	struct SceKernelLoadExecVSHParam p; static char a[900]; int n = 0; n += sprintf(a, "%s", file) + 1; n += sprintf(a + n, "%s", a1) + 1; n += sprintf(a + n, "%s", a2) + 1; n += sprintf(a + n, "%s", a3) + 1;
	memset(&p, 0, sizeof p); p.size = sizeof p; p.args = n; p.argp = a; p.key = "game"; sctrlKernelLoadExecVSHWithApitype(strncmp(file, "ef0", 3) ? 0x141 : 0x152, file, &p); sceKernelExitGame();
}
static int closer(SceSize n, void *a) { codec_close(); return 0; }
// ---- system events ----------------------------------------------------------------------------------------
static volatile int woke; static int power_cb(int a, int flags, void *c) { if (flags & PSP_POWER_CB_SUSPENDING) paused = 1; if (flags & PSP_POWER_CB_RESUME_COMPLETE) woke = 1; return 0; }
static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize n, void *a) { sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, 0)); scePowerRegisterCallback(-1, sceKernelCreateCallback("power", power_cb, 0)); sceKernelSleepThreadCB(); return 0; }
static volatile u32 __attribute__((aligned(64))) kflag[16]; static int kmod;
static void home_module(void) {
	char p[300]; snprintf(p, sizeof p, "%sHOMEKEY.PRX", dir); int m = kuKernelLoadModule(p, 0, 0), s = 0; u32 arg = (u32)kflag; if (m < 0) return;
	sceKernelDcacheWritebackInvalidateRange((void *)kflag, 64); if (sceKernelStartModule(m, 4, &arg, &s, 0) < 0) return; sceKernelDelayThread(40000); if (*(volatile u32 *)((u32)kflag | 0x40000000) & 0x100) { kmod = 1; sceImposeSetHomePopup(0); }
}
// ---- the screen ---------------------------------------------------------------------------------------------
static float dt; static float cl(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; } static float ap(float v, float to, float r) { return v + (to - v) * (1 - expf(-r * dt)); }
static u32 W(float a) { return rgba(255, 255, 255, a); } static u32 K(float a) { return rgba(8, 9, 13, a); }
static void hms(int s, char *o) { if (s < 0) s = 0; if (mp.len >= 3600) sprintf(o, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else sprintf(o, "%d:%02d", s / 60, s % 60); }
static float hint(float x, Spr s, const char *l, float a) { icon(s, (int)x, 252, W(a * .85f)); text(F_S, (int)x + 18, 252, l, W(a * .85f), 0); return x + textw(F_S, l) + 34; }
int main(int argc, char **argv) {
	SceUID th = sceKernelCreateThread("cb", cb_thread, 0x11, 0x1000, PSP_THREAD_ATTR_USER, 0), tw, ts; if (th >= 0) sceKernelStartThread(th, 0, 0); int i; char b[64], title[200], *s;
	if (argc > 0) snprintf(self, sizeof self, "%s", argv[0]); if (argc > 1) snprintf(film, sizeof film, "%s", argv[1]); if (argc > 2) snprintf(back, sizeof back, "%s", argv[2]); if (argc > 3) startAt = atoi(argv[3]);
	strcpy(dir, self); if ((s = strrchr(dir, '/'))) s[1] = 0; else dir[0] = 0;
	snprintf(title, sizeof title, "%sLINTANG.TXT", dir); FILE *f = fopen(title, "r"); if (f) { char l[400]; while (fgets(l, sizeof l, f)) if (sscanf(l, "lang=%d", &i) == 1 && i >= 0 && i < LANGS) cfg.lang = i; fclose(f); }
	s = strrchr(film, '/'); snprintf(title, sizeof title, "%s", s ? s + 1 : film); if ((s = strrchr(title, '.'))) *s = 0;
	scePowerSetClockFrequency(333, 333, 166); sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG); gfx_init(); lg("Lintang video, firmware %08X, free %d", sceKernelDevkitVersion(), sceKernelTotalFreeMemSize());
	i = mp4_open(&mp, film, 1); if (i) { snprintf(why, sizeof why, "F%d", i); lg("file %s", why); failed = 1; } if (startAt > (int)mp.len - 5) startAt = 0; clkMs = startAt * 1000; home_module();
	tw = sceKernelCreateThread("decode", worker, 0x1A, 0x10000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, 0); ts = sceKernelCreateThread("sound", speaker, 0x12, 0x2000, PSP_THREAD_ATTR_USER, 0);
	if (!failed) { beat = now(); sceKernelStartThread(tw, 0, 0); sceKernelStartThread(ts, 0, 0); }
	int old = 0, oldHome = 1, shown = 0, ep = 0, zoom = 0, done = 0, want = -1, dir_ = 0, cur = -1; float osd = 1, osdT = 3, rep = 0, wantT = 0, wait = 0, zf = 0, pf = 0, fade = 0; u32 last = now(); double run = startAt * 1000; paused = 0;
	Img im; memset(&im, 0, sizeof im); im.lin = 1;
	for (;;) {
		u32 n = now(); dt = (n - last) / 1e6f; last = n; if (dt > .1f) dt = .1f;
		SceCtrlData c; sceCtrlPeekBufferPositive(&c, 1); int p = c.Buttons, hit; if (c.Lx < 50) p |= PSP_CTRL_LEFT; if (c.Lx > 205) p |= PSP_CTRL_RIGHT; hit = p & ~old;
		int d = PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER; if ((p & d) && (p & d) == (old & d)) { rep += dt; if (rep > .4f) { hit |= p & d; rep -= .12f; } } else rep = 0; old = p; int h = kmod && (*(volatile u32 *)((u32)kflag | 0x40000000) & 1), home = h && !oldHome; oldHome = h;
		// --- what time is it in the film? sound leads; without it a plain clock does
		if (seekReq < 0 && shown && ep == epoch) {
			if (!ready && (fw - fr >= 2 || eofV) && (!hasA || eofA || aw - ar >= 6)) ready = 1;
			if (ready && !paused) { if (hasA && aLive) { int e = (int)(now() - aT) / 1000, len = 1024000 / mp.a.rate + 4; if (e < 0) e = 0; double t = aMs + (e > len ? len : e); run = t; } else if (!hasA || (eofA && ar == aw)) run += dt * 1000; clkMs = (int)run; }
		}
		// --- next picture
		while (fr != fw && fq[fr % NF].ep != epoch) fr++;
		if (seekReq < 0 && fr != fw && ep != epoch) { cur = fr % NF; ep = epoch; run = clkMs = fq[cur].ms; aLive = 0; fr++; shown = 1; nShown++; }
		if (shown && ready && !paused) while (fr != fw && fq[fr % NF].ep == epoch && fq[fr % NF].ms <= clkMs + 8) { cur = fr % NF; fr++; nShown++; }
		if (opened && shown && ep == epoch && eofV && fr == fw && seekReq < 0 && want < 0 && (!hasA || (eofA && ar == aw) || clkMs > mp.len * 1000 + 1500)) done = 1;
		if (ioBad && !failed) { strcpy(why, "IO"); failed = 1; }
		wait = (!shown || ep != epoch || (!ready && !paused) || (fr == fw && !eofV && !paused)) && !failed ? wait + dt : 0;
		if (!failed && stage && (int)(now() - beat) > 12000000) { snprintf(why, sizeof why, "STOP%d", stage); lg("decoder stuck in %d", stage); failed = 2; } // the main thread is still alive even then
		if (!failed && !opened && (int)(now() - beat) > 25000000) { strcpy(why, "START"); failed = 2; }
		// --- buttons
		if (hit || home) { osdT = 3; }
		if (opened && !failed) {
			if (hit & (PSP_CTRL_CROSS | PSP_CTRL_START)) { paused = !paused; if (paused) remember((int)(clkMs / 1000)); }
			if (hit & PSP_CTRL_SQUARE) zoom = !zoom;
			int j = (hit & PSP_CTRL_RIGHT) ? 10 : (hit & PSP_CTRL_LEFT) ? -10 : (hit & PSP_CTRL_RTRIGGER) ? 60 : (hit & PSP_CTRL_LTRIGGER) ? -60 : 0;
			if (j) { if (want < 0) want = clkMs / 1000; int from = clkMs / 1000; want += j; if (want > (int)mp.len - 3) want = (int)mp.len - 3; if (want < 0) want = 0; dir_ = want >= from; wantT = .35f; }
			if (want >= 0 && (wantT -= dt) <= 0 && !(p & d)) { seekFwd = dir_; seekReq = want * 1000; want = -1; }
		}
		if (woke) { sprintf(b, "%d", clkMs / 1000); quit = 1; sceKernelDelayThread(1500000); leave_to(self, film, back, b); } // files and decoder do not survive sleep: start over at the same spot
		if ((hit & PSP_CTRL_CIRCLE) || home || done || failed) break;
		// --- draw
		osdT -= dt; osd = ap(osd, osdT > 0 || paused || want >= 0 || !shown ? 1 : 0, 12); if (osd < .01f) osd = 0; zf = ap(zf, zoom, 12); pf = ap(pf, paused, 14); if (shown) fade = cl(fade + dt / .3f); int len = (int)mp.len, at = want >= 0 ? want : seekReq >= 0 ? seekReq / 1000 : clkMs / 1000;
		gfx_begin();
		if (shown) {
			im.px = fq[cur].px; im.w = mp.v.w; im.h = mp.v.h; im.bw = stride; int side = mp.v.rot % 180; float iw = side ? im.h : im.w, ih = side ? im.w : im.h, a = 480 / iw, bb = 272 / ih, fit = a < bb ? a : bb, fill = a < bb ? bb : a;
			sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGB); photo(&im, 240, 136, fit + (fill - fit) * zf, mp.v.rot * 3.14159265f / 180, fade); sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
		}
		if (osd > 0) {
			grad(0, 0, 480, 60, K(osd * .8f), K(osd * .8f), K(0), K(0)); grad(0, 178, 480, 94, K(0), K(0), K(osd * .92f), K(osd * .92f)); text(F_B, 24, 12, title, W(osd), 432);
			float f = len > 0 ? cl((float)at / len) : 0, y = 226; rrect(24, y, 432, 4, 2, W(osd * .26f)); if (f > .008f) rrect(24, y, 432 * f, 4, 2, W(osd * .95f)); sprc(DISC, 24 + 432 * f, y + 2, want >= 0 ? 15 : 11, W(osd));
			hms(at, b); text(F_M, 24, 232, b, W(osd), 0); hms(len, b); textr(F_M, 456, 232, b, W(osd * .7f));
			if (want >= 0) { hms(want, b); float x = 24 + 432 * f, w = textw(F_B, b) + 20; if (x < 24 + w / 2) x = 24 + w / 2; if (x > 456 - w / 2) x = 456 - w / 2; rrect(x - w / 2, 192, w, 24, 12, rgba(66, 70, 84, .85f * osd)); textc(F_B, x, 195, b, W(osd)); }
			float x = 456 - (textw(F_S, _(T_BACK)) + textw(F_S, _(T_SCREEN)) + textw(F_S, paused ? _(T_PLAYSONG) : _(T_PAUSE)) + 34 * 3 - 16); x = hint(x, B_X, paused ? _(T_PLAYSONG) : _(T_PAUSE), osd); x = hint(x, B_S, _(T_SCREEN), osd); hint(x, B_O, _(T_BACK), osd); text(F_S, 24, 252, _(T_SEEKHINT), W(osd * .6f), 0);
		}
		if (pf > .02f && shown) { rrect(208, 104, 64, 64, 32, rgba(20, 22, 30, .6f * pf)); icon(I_PAUSE, 230, 126, W(pf)); }
		if (wait > .5f) { float a = cl((wait - .5f) / .3f); for (i = 0; i < 3; i++) sprc(DISC, 228 + i * 12, 136, 6, W((.4f + .35f * sinf(now() / 1.6e5f - i)) * a)); }
		scePowerTick(0); gfx_end();
	}
	// --- goodbye
	int stuck = failed == 2, sec = clkMs / 1000; paused = 1; quit = 1; gfx_begin(); gfx_end(); gfx_begin(); gfx_end(); SceUInt tmo = 1500000; sceKernelWaitThreadEnd(ts, &tmo); tmo = 1500000; if (!stuck && sceKernelWaitThreadEnd(tw, &tmo) < 0) stuck = 1;
	if (shown) remember(done || sec > mp.len * .97f ? (int)mp.len : sec);
	lg("end %s at %d s, shown %d dropped %d, decode %d us", why, sec, nShown, nDrop, nDec ? (int)(tDec / nDec) : 0);
	if (!stuck) { th = sceKernelCreateThread("closer", closer, 0x20, 0x4000, PSP_THREAD_ATTR_USER, 0); tmo = 1500000; if (th >= 0) { sceKernelStartThread(th, 0, 0); if (sceKernelWaitThreadEnd(th, &tmo) < 0) lg("close stuck"); } }
	mp4_close(&mp); leave_to(back, "video", why, film); return 0;
}
