// MP4 reader shared by the launcher (length, size, can it play?) and the player (every sample).
#pragma once
#include <psptypes.h>
enum { MP4_OK, MP4_BAD, MP4_FRAG, MP4_NOVIDEO, MP4_CODEC, MP4_PROFILE, MP4_BIG, MP4_REFS, MP4_INTERLACED, MP4_MEMORY }; // why a file cannot play
typedef struct { u8 *p; u32 n; } Tab; // table straight from the file, big endian
typedef struct {
	int id, scale, codec; u64 dur; s64 shift; // shift: media ticks taken off every time stamp (edit list)
	int w, h, rot, profile, level, refs, reorder, nalLen; u8 *sps, *pps; int spsLen, ppsLen; // video
	int rate, ch, aot;                                                                       // audio
	Tab stts, ctts, stsc, stsz, stco, stss; int co64; u32 szFix, n, maxSize;
} Trk;
typedef struct { int fd; u64 size; Trk v, a; int hasV, hasA, deaf, why, frag; float len; } Mp4; // len: seconds
typedef struct { u32 i, tI, tLeft, cI, cLeft, chunk, left, sI; u64 dts, off; } Cur;       // walks through the samples of one track

int mp4_open(Mp4 *m, const char *path, int full); // full: also load the sample tables
void mp4_close(Mp4 *m);
void cur_set(const Trk *t, Cur *c, u32 i);
int cur_get(const Trk *t, const Cur *c, u64 *off, u32 *size, s64 *ptsUs); // 0 at the end
void cur_next(const Trk *t, Cur *c);
u32 mp4_key_before(const Trk *t, u32 i); u32 mp4_key_after(const Trk *t, u32 i); // sample numbers a decoder can start from
u32 mp4_at(const Trk *t, s64 us);        // sample being decoded at that time
