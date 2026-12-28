#include <pspkernel.h>
#include <pspaudio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
extern short bin_nav[], bin_ok[], bin_back[], bin_boot[], bin_enter[], bin_tab[], bin_music[];
extern short bin_nav_end[], bin_ok_end[], bin_back_end[], bin_boot_end[], bin_enter_end[], bin_tab_end[], bin_music_end[];
typedef struct { const short *p; int n, ch; u32 step; } Smp;
typedef struct { const Smp *s; u32 i, frac; } Voice;
static Smp smp[S_N], mus; static Voice vo[5]; static volatile int q[8], qw, qr, run = 1; static SceUID th;
volatile int musicVol = 0, musicOpen = 0, sfxOn = 1, plLevel;
#define N 512
static short __attribute__((aligned(64))) out[2][N * 2];

static int mixer(SceSize a, void *b) {
	int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, N, PSP_AUDIO_FORMAT_STEREO), k = 0, i, j, vol = 0, open = 0, l1 = 0, r1 = 0, l2 = 0, r2 = 0;
	u32 mi = 0, mf = 0, pf = 0; int pv = 0, lev = 0;
	if (ch < 0) return 0;
	while (run) {
		short *o = out[k]; k ^= 1;
		while (qr != qw) {
			int id = q[qr & 7], best = 0; qr++;
			for (j = 0; j < 5; j++) { if (!vo[j].s) { best = j; break; } if (vo[j].i > vo[best].i) best = j; }
			vo[best].i = vo[best].frac = 0; vo[best].s = &smp[id];
		}
		int own = plTrack >= 0, pt = own && !plPaused ? 4096 : 0, used = 0; u32 pstep = (u32)((u64)ringRate * 65536 / 44100); lev = 0;
		int vt = own ? 0 : musicVol * 128, // the ambience steps aside for the listener's own music
			 ot = musicOpen * 128;
		for (i = 0; i < N; i++) {
			int L = 0, R = 0;
			if (vol != vt) vol += vol < vt ? 1 : -1;       // about 0.7 s across the full range
			if (open != ot) open += open < ot ? 1 : -1;
			if (vol > 0) {
				const short *p = mus.p + mi * mus.ch; u32 nx = mi + 1; if (nx >= (u32)mus.n) nx = 0;
				const short *p2 = mus.p + nx * mus.ch; int f = mf >> 2; // 14 bit
				L = p[0] + (((p2[0] - p[0]) * f) >> 14); R = p[mus.ch - 1] + (((p2[mus.ch - 1] - p[mus.ch - 1]) * f) >> 14);
				int c = 900 + ((open >> 1) * (open >> 1) >> 13) + (open >> 3); if (c > 32000) c = 32000;
				l1 += ((L - l1) * (c >> 1)) >> 14; r1 += ((R - r1) * (c >> 1)) >> 14; l2 += ((l1 - l2) * (c >> 1)) >> 14; r2 += ((r1 - r2) * (c >> 1)) >> 14;
				L = (l2 * (vol >> 1)) >> 14; R = (r2 * (vol >> 1)) >> 14;
				mf += mus.step; mi += mf >> 16; mf &= 0xFFFF; if (mi >= (u32)mus.n) mi -= mus.n;
			}
			if (pv != pt) pv += pv < pt ? 1 : -1; // about 0.1 s, so pausing never clicks
			if (pv > 0 && ringW - ringR > 1) {
				u32 k = ringR & (RINGN - 1), k2 = (k + 1) & (RINGN - 1); int f = pf >> 2, l = ring[k * 2] + (((ring[k2 * 2] - ring[k * 2]) * f) >> 14), r = ring[k * 2 + 1] + (((ring[k2 * 2 + 1] - ring[k * 2 + 1]) * f) >> 14);
				L += l * pv >> 12; R += r * pv >> 12; if (!(i & 7)) lev += (l < 0 ? -l : l) + (r < 0 ? -r : r); pf += pstep; ringR += pf >> 16; used += pf >> 16; pf &= 0xFFFF;
			}
			for (j = 0; j < 5; j++) if (vo[j].s) {
				Voice *v = &vo[j]; const short *p = v->s->p + v->i * v->s->ch; L += p[0]; R += p[v->s->ch - 1];
				v->frac += v->s->step; v->i += v->frac >> 16; v->frac &= 0xFFFF; if (v->i >= (u32)v->s->n) v->s = 0;
			}
			o[i * 2] = L > 32767 ? 32767 : L < -32768 ? -32768 : L; o[i * 2 + 1] = R > 32767 ? 32767 : R < -32768 ? -32768 : R;
		}
		if (used) pl_count(used); plLevel = lev / (N / 4);
		sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, o);
	}
	sceAudioChRelease(ch); return 0;
}
static void wav(Smp *s, const char *name) { // optional replacement: SOUND/<name>.wav, 16-bit PCM
	char p[300]; snprintf(p, sizeof p, "%sSOUND/%s.wav", appDir, name);
	FILE *f = fopen(p, "rb"); if (!f) return;
	unsigned char h[8], fmt[16]; int ch = 0, rate = 0, bits = 0;
	fseek(f, 12, SEEK_SET);
	while (fread(h, 1, 8, f) == 8) {
		u32 len = h[4] | h[5] << 8 | h[6] << 16 | (u32)h[7] << 24;
		if (!memcmp(h, "fmt ", 4) && len >= 16) { if (fread(fmt, 1, 16, f) != 16) break; ch = fmt[2]; rate = fmt[4] | fmt[5] << 8 | fmt[6] << 16; bits = fmt[14]; if (fmt[0] != 1) bits = 0; fseek(f, (len - 16 + 1) & ~1u, SEEK_CUR); }
		else if (!memcmp(h, "data", 4)) {
			if (bits != 16 || ch < 1 || ch > 2 || rate < 8000 || rate > 48000 || len > 6 * 1024 * 1024 || len < 64) break;
			short *d = malloc(len); if (!d) break;
			len = fread(d, 1, len, f); s->p = d; s->ch = ch; s->n = len / 2 / ch; s->step = (u32)((u64)rate * 65536 / 44100); break;
		} else fseek(f, (len + 1) & ~1u, SEEK_CUR);
	}
	fclose(f);
}
void snd_init(void) {
#define L(i, nm) smp[i].p = bin_##nm; smp[i].n = bin_##nm##_end - bin_##nm; smp[i].ch = 1; smp[i].step = 65536; wav(&smp[i], #nm)
	L(S_NAV, nav); L(S_OK, ok); L(S_BACK, back); L(S_BOOT, boot); L(S_ENTER, enter); L(S_TAB, tab);
	mus.p = bin_music; mus.ch = 2; mus.n = (bin_music_end - bin_music) / 2; mus.step = 32768; wav(&mus, "music");
	th = sceKernelCreateThread("mixer", mixer, 0x12, 0x4000, PSP_THREAD_ATTR_USER, 0); if (th >= 0) sceKernelStartThread(th, 0, 0);
}
void sfx(int id) { if (sfxOn) { q[qw & 7] = id; qw++; } }
void snd_stop(void) { run = 0; sceKernelWaitThreadEnd(th, 0); }
