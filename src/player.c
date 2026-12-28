// MP3 player: a decoder thread keeps a ring buffer full, the mixer in snd.c empties it.
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspsdk.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_SIMD
#define MINIMP3_ONLY_MP3
#include "minimp3.h"

short ring[RINGN * 2]; volatile u32 ringW, ringR; volatile int ringRate = 44100;
volatile int plTrack = -1, plPaused, plShuffle, plRepeat = 1; static volatile int cmdOpen = -1, cmdSeek = -1, eof, fails; static volatile u32 base; static volatile int lenSec;
static SceUID fd = -1; static u32 start, fileEnd, filePos; static float byteRate; static unsigned char buf[16384]; static int have, first; static mp3dec_t dec; static short pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];

static void fill(void) {
	int n; if (have > (int)sizeof buf - 4096 || filePos >= fileEnd) return;
	n = sizeof buf - have; if ((u32)n > fileEnd - filePos) n = fileEnd - filePos;
	int r = sceIoRead(fd, buf + have, n);
	if (r <= 0) { // the card went away, for example after sleep: reopen once and carry on from the same place
		sceIoClose(fd); fd = plTrack >= 0 ? sceIoOpen(tracks[plTrack].path, PSP_O_RDONLY, 0) : -1; r = 0;
		if (fd >= 0) { sceIoLseek(fd, filePos, PSP_SEEK_SET); r = sceIoRead(fd, buf + have, n); } if (r <= 0) { fileEnd = filePos; return; }
	}
	have += r; filePos += r;
}
static void jump(u32 off) { if (off > fileEnd) off = fileEnd; filePos = off; sceIoLseek(fd, off, PSP_SEEK_SET); have = 0; mp3dec_init(&dec); eof = 0; }
static void close_(void) { if (fd >= 0) sceIoClose(fd); fd = -1; }
static int pick(int d, int byUser) { // next track, or -1 at the end of the list
	if (nTracks < 1) return -1;
	if (!byUser && plRepeat == 2) return plTrack;
	if (plShuffle && nTracks > 1) { static u32 s; int i; s = s * 1664525u + sceKernelGetSystemTimeLow(); do { s = s * 1664525u + 1013904223u; i = (s >> 8) % nTracks; } while (i == plTrack); return i; }
	int i = plTrack + d; if (i < 0) i = byUser || plRepeat ? nTracks - 1 : -1; if (i >= nTracks) i = byUser || plRepeat ? 0 : -1; return i;
}
static void open_(int i) {
	unsigned char h[10]; close_(); ringR = ringW; have = 0; base = 0; lenSec = 0; first = 1; eof = 0; byteRate = 16000; plTrack = i; plPaused = 0;
	if ((fd = sceIoOpen(tracks[i].path, PSP_O_RDONLY, 0)) < 0) { eof = 1; fails++; return; }
	fileEnd = (u32)sceIoLseek(fd, 0, PSP_SEEK_END); start = 0; sceIoLseek(fd, 0, PSP_SEEK_SET);
	if (sceIoRead(fd, h, 10) == 10 && !memcmp(h, "ID3", 3)) start = 10 + ((h[6] & 127) << 21 | (h[7] & 127) << 14 | (h[8] & 127) << 7 | (h[9] & 127));
	jump(start);
}
static void measure(const mp3dec_frame_info_t *f, const unsigned char *b, int n) { // length from the VBR header, or from the bitrate
	int i, k = f->frame_offset; u32 frames = 0; first = 0;
	for (i = k + 4; i < k + 48 && i + 12 < n; i++) if (!memcmp(b + i, "Xing", 4) || !memcmp(b + i, "Info", 4)) { if (b[i + 7] & 1) frames = (u32)b[i + 8] << 24 | b[i + 9] << 16 | b[i + 10] << 8 | b[i + 11]; break; }
	if (frames) { float s = (float)frames * (f->hz < 32000 ? 576 : 1152) / f->hz; if (s > 1) { lenSec = (int)s; byteRate = (fileEnd - start) / s; return; } }
	if (f->bitrate_kbps > 0) { byteRate = f->bitrate_kbps * 125.f; lenSec = (int)((fileEnd - start) / byteRate); }
}
static int thread(SceSize a, void *p) {
	pspSdkDisableFPUExceptions(); // odd files must not be able to stop the program
	for (;;) {
		int c = cmdOpen; if (c >= 0) { cmdOpen = -1; cmdSeek = -1; open_(c); }
		if ((c = cmdSeek) >= 0) { cmdSeek = -1; if (fd >= 0) { ringR = ringW; jump(start + (u32)(c * byteRate)); base = (u32)c * ringRate; ringR = ringW; } }
		if (plTrack < 0 || (plPaused && ringW - ringR > RINGN / 2)) { sceKernelDelayThread(20000); continue; }
		if (eof) {
			if (ringW - ringR < 3) { if (fails > 6) { fails = 0; c = -1; } else c = pick(1, 0); if (c < 0) { close_(); plTrack = -1; } else open_(c); } else sceKernelDelayThread(10000);
			continue;
		}
		if (RINGN - (ringW - ringR) < 1152 + 64) { sceKernelDelayThread(12000); continue; }
		fill(); mp3dec_frame_info_t f; int n = mp3dec_decode_frame(&dec, buf, have, pcm, &f), i;
		if (!f.frame_bytes) { if (filePos >= fileEnd || have >= (int)sizeof buf) { if (have >= (int)sizeof buf && filePos < fileEnd) { have = 0; continue; } if (first) fails++; eof = 1; } continue; }
		if (n > 0) {
			if (first) { measure(&f, buf, have); fails = 0; if (f.hz != ringRate) { while (ringW - ringR > 2 && cmdOpen < 0) sceKernelDelayThread(5000); ringRate = f.hz; } }
			for (i = 0; i < n; i++) { u32 k = (ringW + i) & (RINGN - 1); ring[k * 2] = pcm[i * f.channels]; ring[k * 2 + 1] = pcm[i * f.channels + f.channels - 1]; } ringW += n;
		}
		have -= f.frame_bytes; memmove(buf, buf + f.frame_bytes, have);
	}
	return 0;
}
void pl_count(int n) { base += n; } // the mixer reports what was really heard
int pl_pos(void) { return base / (ringRate ? ringRate : 44100); }
int pl_len(void) { return lenSec; }
void pl_play(int i) { static int up; if (i < 0 || i >= nTracks) return; if (!up) { up = 1; SceUID t = sceKernelCreateThread("mp3", thread, 0x28, 0xC000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, 0); if (t >= 0) sceKernelStartThread(t, 0, 0); } fails = 0; cmdOpen = i; }
void pl_toggle(void) { if (plTrack >= 0) plPaused = !plPaused; }
void pl_next(int d) { int i; if (plTrack < 0) return; if (d < 0 && pl_pos() > 3) { cmdSeek = 0; return; } i = pick(d, 1); if (i >= 0) pl_play(i); }
void pl_seek(int d) { if (plTrack < 0 || !lenSec) return; int s = pl_pos() + d; if (s < 0) s = 0; if (s > lenSec - 1) s = lenSec - 1; cmdSeek = s; }
