#pragma once
#include "../src/mp4.h"
void lg(const char *f, ...);
int codec_open(const Trk *v, const Trk *a, int *what); int codec_has_audio(void); int codec_video(const Trk *v, u8 *data, int len); int codec_drain(void);
int codec_picture(int i, u32 *dst, int stride, int bytes); int codec_audio(u8 *data, int len, short *pcm); void codec_close(void);
