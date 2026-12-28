// The film list: what a file is, whether the PSP can play it, where it was left, and handing it to VIDEO.PBP.
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "app.h"
#include "mp4.h"
Video *videos; volatile int nVideos, vidWant = -1;
static int tail(const char *p, const char *e) { int a = strlen(p), b = strlen(e); return a > b && !strcasecmp(p + a - b, e); }
int vid_name(const char *n) { static const char *E[] = {".mp4", ".m4v", ".mov", ".3gp", ".mkv", ".avi", ".webm", ".wmv", ".ts", ".flv"}; int i; for (i = 0; i < 10; i++) if (tail(n, E[i])) return i < 4 ? 1 : 2; return 0; } // 2: listed only to say it needs converting
static int cmp(const void *a, const void *b) { return strcasecmp(((Video *)a)->title, ((Video *)b)->title); }
void vid_sorted(void) { // after the search: order, and where each film was left
	char p[300], l[400]; int a, b, at, i; if (!nVideos) return; Video *q = realloc(videos, sizeof(Video) * nVideos); if (q) videos = q; qsort(videos, nVideos, sizeof(Video), cmp);
	snprintf(p, sizeof p, "%sVIDEO.TXT", appDir); FILE *f = fopen(p, "r"); if (!f) return;
	while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; at = 0; if (sscanf(l, "%d %d %n", &a, &b, &at) == 2 && at) for (i = 0; i < nVideos; i++) if (!strcmp(videos[i].path, l + at)) { videos[i].pos = a; if (!videos[i].len) videos[i].len = b; } }
	fclose(f);
}
void vid_meta(Video *v) {
	if (vid_name(v->path) == 2) { v->why = MP4_CODEC; v->meta = 1; return; } Mp4 m; mp4_open(&m, v->path, 0); v->why = m.why; if (m.len > 0) v->len = (int)m.len; v->w = m.v.w; v->h = m.v.h; v->mute = m.deaf && !m.hasA; mp4_close(&m); v->meta = 1;
}
int vid_ready(void) { char p[300]; SceIoStat s; if (!have_cfw()) return 1; snprintf(p, sizeof p, "%sVIDEO.PBP", appDir); return sceIoGetstat(p, &s) < 0 ? 2 : 0; }
int vid_go(const Video *v, int from) { // only returns if it could not start
	static char a[900]; char f[300]; int n; snprintf(f, sizeof f, "%sVIDEO.PBP", appDir); n = sprintf(a, "%s", f) + 1; n += sprintf(a + n, "%s", v->path) + 1; n += sprintf(a + n, "%s", selfPath) + 1; n += sprintf(a + n, "%d", from) + 1; return run_homebrew(f, a, n);
}
