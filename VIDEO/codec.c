// The PSP's own H.264 and AAC decoders (Media Engine), fed with samples straight from an MP4 file.
// The order of the firmware calls, the structures and the numbers follow Tilefinch by Steven Janovitz (MIT licence),
// which in turn learned them from PMPlayer Advance.
#include <pspkernel.h>
#include <pspmpeg.h>
#include <pspaudiocodec.h>
#include <psputility_avmodules.h>
#include <malloc.h>
#include <string.h>
#include "video.h"
typedef struct { void *sps; int spsLen; void *pps; int ppsLen, prefix; void *nal; int nalLen, mode; } Nal;
typedef struct { int u0, u1, w, h, u4[6]; } Info;
typedef struct { void *buf[8]; int u[3]; } Yuv;
typedef struct { int u0[4]; Info *info; int u1[6]; Yuv *yuv; int u2[12]; } Detail;
typedef struct { int h, w, m0, m1; void *buf[8]; } Csc;
typedef struct { u32 arg[12], ret1, ret2; } KCall;
int kuKernelLoadModule(const char *path, int flags, void *opt); int kuKernelCall(void *f, KCall *a); u32 sctrlHENFindFunction(const char *mod, const char *lib, u32 nid);
int mem_size(int mode) __asm__("sceMpegQueryMemSize"); // takes the mode here, unlike the SDK's version
int sceMpegGetAvcNalAu(SceMpeg *m, Nal *n, SceMpegAu *au); int sceMpegAvcDecodeDetail2(SceMpeg *m, Detail **d); int sceMpegBaseCscAvc(void *dst, void *dst2, int stride, Csc *c);

static SceMpeg mpeg; static SceMpegRingbuffer ring; static void *work, *ddr; static SceMpegAu *au; static int made, primed, npic; static Detail *det;
static unsigned long __attribute__((aligned(64))) ac[80]; static int aacOn;
static int boot_me(int type) { // the Media Engine runs a different program for large pictures
	static const u32 N[] = {0x5DFF5C50, 0x99E4DBFA, 0x3A2E60BB, 0x051C1601, 0x8988AD49, 0xD857CF93, 0xC287AD90, 0x47DB48C2}; // 6.60 first, then older firmware
	int i, r; u32 f = 0; KCall a; for (i = 0; i < 8 && !f; i++) f = sctrlHENFindFunction("sceMeCodecWrapper", "sceMeCore_driver", N[i]);
	if (!f) return -1; memset(&a, 0, sizeof a); a.arg[0] = type; r = kuKernelCall((void *)f, &a); return r < 0 ? r : (int)a.ret1;
}
int codec_open(const Trk *v, const Trk *a, int *what) { // what: the step it stopped at
	int r, s = 0, wide = v->w > 480 || v->h > 272, mode = wide ? 5 : 4, n;
	*what = 1; lg("avcodec"); r = sceUtilityLoadAvModule(PSP_AV_MODULE_AVCODEC); if (r < 0 && r != (int)0x80110F01) return r;
	*what = 2; lg("mpeg_vsh"); r = kuKernelLoadModule("flash0:/kd/mpeg_vsh.prx", 0, 0); if (r != (int)0x80020139) { if (r < 0) return r; *what = 3; r = sceKernelStartModule(r, 0, 0, &s, 0); if (r < 0) return r; }
	*what = 4; lg("me boot %d", wide ? 1 : 3); r = boot_me(wide ? 1 : 3); if (r < 0) return r;
	*what = 5; lg("mpeg init"); if ((r = sceMpegInit()) < 0) return r;
	*what = 6; n = mem_size(mode); if (n <= 0) return n ? n : -1;
	*what = 7; ddr = memalign(4 << 20, 2 << 20); work = memalign(64, (n + 63) & ~63); au = memalign(64, 64); if (!ddr || !work || !au) return -1;
	*what = 8; lg("create mode %d mem %d", mode, n); memset(&ring, 0, sizeof ring); if ((r = sceMpegCreate(&mpeg, work, n, &ring, 512, mode, (int)ddr)) < 0) return r; made = 1;
	*what = 9; memset(au, 0xFF, 64); sceKernelDcacheWritebackInvalidateRange(au, 64); if ((r = sceMpegInitAu(&mpeg, (u8 *)ddr + 0x10000, au)) < 0) return r; sceKernelDcacheWritebackInvalidateRange(au, 64);
	if (a) { // no sound is better than no picture, so problems here do not stop the film
		lg("aac %d", a->rate); memset(ac, 0, sizeof ac); sceKernelDcacheWritebackInvalidateRange(ac, sizeof ac);
		if ((r = sceAudiocodecCheckNeedMem(ac, PSP_CODEC_AAC)) >= 0 && ac[4] && (ac[3] = (unsigned long)memalign(64, (ac[4] + 63) & ~63))) { ac[10] = a->rate; sceKernelDcacheWritebackInvalidateRange(ac, sizeof ac); r = sceAudiocodecInit(ac, PSP_CODEC_AAC); sceKernelDcacheWritebackInvalidateRange(ac, sizeof ac); aacOn = r >= 0; }
		if (!aacOn) lg("aac failed %08X", r);
	}
	*what = 0; lg("ready, free %d", sceKernelTotalFreeMemSize()); return 0;
}
int codec_has_audio(void) { return aacOn; }
static int pics(int n) {
	det = 0; npic = 0; if (n <= 0) return 0; if (n > 16) return -2; int r = sceMpegAvcDecodeDetail2(&mpeg, &det); if (r < 0) return r; if (!det) return -3;
	sceKernelDcacheWritebackInvalidateRange((void *)((u32)det & ~63), 192); if (!det->info || !det->yuv) return -3;
	sceKernelDcacheWritebackInvalidateAll(); return npic = n;
}
int codec_video(const Trk *v, u8 *data, int len) { // one access unit in; returns how many pictures came out, below 0 if it was refused
	static Nal __attribute__((aligned(64))) n; int r; SceInt32 out = 0; n.sps = v->sps; n.spsLen = v->spsLen; n.pps = v->pps; n.ppsLen = v->ppsLen; n.prefix = v->nalLen; n.nal = data; n.nalLen = len; n.mode = primed ? 0 : 3;
	npic = 0; sceKernelDcacheWritebackInvalidateAll(); if ((r = sceMpegGetAvcNalAu(&mpeg, &n, au)) < 0) return r; primed = 1; sceKernelDcacheWritebackRange(au, 64);
	r = sceMpegAvcDecode(&mpeg, au, 512, 0, &out); if (r < 0) return r; return pics(out);
}
int codec_drain(void) { SceInt32 out = 0; int r = sceMpegAvcDecodeStop(&mpeg, 512, 0, &out); return r < 0 ? r : pics(out); }
int codec_picture(int i, u32 *dst, int stride, int bytes) { // colour conversion, done by the Media Engine side too
	static Csc __attribute__((aligned(64))) c; int k; if (i >= npic || !det) return -1; c.w = (det->info[i].w + 15) >> 4; c.h = (det->info[i].h + 15) >> 4; c.m0 = c.m1 = 0;
	if (c.w * 16 > stride || c.h * 16 * stride * 4 > bytes) return -4; // never write past the picture
	for (k = 0; k < 8; k++) if (!(c.buf[k] = det->yuv[i].buf[k])) return -5;
	sceKernelDcacheWritebackInvalidateRange(dst, bytes); sceKernelDcacheWritebackRange(&c, 64); k = sceMpegBaseCscAvc(dst, 0, stride, &c); if (k >= 0) sceKernelDcacheInvalidateRange(dst, bytes); return k;
}
int codec_audio(u8 *data, int len, short *pcm) { // pcm: 1024 stereo samples, 64-byte aligned
	int r, k; for (k = 0; k < 8; k++) {
		ac[6] = (unsigned long)data; ac[7] = len; ac[8] = (unsigned long)pcm; ac[9] = 4096; sceKernelDcacheWritebackRange(data, (len + 63) & ~63); sceKernelDcacheWritebackRange(ac, sizeof ac); sceKernelDcacheWritebackInvalidateRange(pcm, 4096);
		r = sceAudiocodecDecode(ac, PSP_CODEC_AAC); sceKernelDcacheWritebackInvalidateRange(ac, sizeof ac); sceKernelDcacheInvalidateRange(pcm, 4096); if (r != (int)0x80000021) return r; sceKernelDelayThread(1000); // engine busy
	}
	return r;
}
void codec_close(void) { if (made) { made = 0; sceMpegDelete(&mpeg); sceMpegFinish(); } }
