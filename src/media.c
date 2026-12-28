// Photos and music files: finding them, reading their tags, and turning pictures into textures.
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psprtc.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <malloc.h>
#include <jpeglib.h>
#include "app.h"
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#include "stb_image.h"

Photo *photos; Track *tracks; volatile int nPhotos, nTracks, scanWant, scanState[3], viewWant = -1, artWant = -1, metaWant = -1;
volatile int thumbWant = -1; Thumb thumbs[NTHUMB]; View views[2]; Art arts[2];

// ---- streaming downscaler: rows go in at any size, an averaged and rotated picture comes out ------
typedef struct { int sw, sh, x0, y0, cw, ch, dw, dh, orient, y, row, rows, stride; u32 *acc, *out; short *map, *cnt; } Sink;
static void sink_free(Sink *s) { free(s->acc); free(s->map); free(s->cnt); s->acc = 0; s->map = s->cnt = 0; }
// square > 0: centre crop to a square of that size (keep = share of the short side to use); otherwise fit inside maxw x maxh
static int sink_init(Sink *s, int sw, int sh, int orient, int square, float keep, int maxw, int maxh, Img *im) {
	int i, ow, oh, sq = 0; memset(s, 0, sizeof *s); s->sw = sw; s->sh = sh; s->orient = orient < 1 || orient > 8 ? 1 : orient; s->cw = sw; s->ch = sh;
	if (square) { sq = (int)((sw < sh ? sw : sh) * keep); if (sq < 1) sq = 1; s->cw = s->ch = sq; s->x0 = (sw - sq) / 2; s->y0 = (sh - sq) / 2; s->dw = s->dh = sq < square ? sq : square; }
	else {
		if (s->orient > 4) { i = maxw; maxw = maxh; maxh = i; }
		float k = (float)maxw / sw; if ((float)maxh / sh < k) k = (float)maxh / sh; if (k > 1) k = 1;
		s->dw = (int)(sw * k + .5f); s->dh = (int)(sh * k + .5f); if (s->dw < 1) s->dw = 1; if (s->dh < 1) s->dh = 1;
	}
	ow = s->orient > 4 ? s->dh : s->dw; oh = s->orient > 4 ? s->dw : s->dh; s->stride = (ow + 3) & ~3; if (s->stride < 8) s->stride = 8;
	s->acc = calloc(s->dw * 3, 4); s->map = malloc(sw * 2); s->cnt = calloc(s->dw, 2); s->out = memalign(64, s->stride * oh * 4 + 64);
	if (!s->acc || !s->map || !s->cnt || !s->out) { sink_free(s); free(s->out); s->out = 0; return 0; }
	for (i = 0; i < sw; i++) { int x = i - s->x0; s->map[i] = x < 0 || x >= s->cw ? -1 : (int)((s64)x * s->dw / s->cw); if (s->map[i] >= 0) s->cnt[s->map[i]]++; }
	memset(im, 0, sizeof *im); im->px = s->out; im->w = ow; im->h = oh; im->bw = s->stride; im->lin = 1; for (im->tw = 16; im->tw < ow && im->tw < 512; im->tw *= 2); for (im->th = 16; im->th < oh && im->th < 512; im->th *= 2);
	return 1;
}
static void sink_flush(Sink *s) {
	int x, X, Y, w = s->dw - 1, h = s->dh - 1, y = s->row; if (!s->rows || y >= s->dh) return;
	for (x = 0; x < s->dw; x++) {
		u32 *a = s->acc + x * 3, n = s->cnt[x] * s->rows, half; if (!n) n = 1; half = n / 2;
		u32 c = 0xFF000000 | (a[0] + half) / n | (a[1] + half) / n << 8 | (a[2] + half) / n << 16;
		switch (s->orient) { case 2: X = w - x; Y = y; break; case 3: X = w - x; Y = h - y; break; case 4: X = x; Y = h - y; break; case 5: X = y; Y = x; break; case 6: X = h - y; Y = x; break; case 7: X = h - y; Y = w - x; break; case 8: X = y; Y = w - x; break; default: X = x; Y = y; }
		s->out[Y * s->stride + X] = c;
	}
	memset(s->acc, 0, s->dw * 12); s->rows = 0;
}
static void sink_row(Sink *s, const unsigned char *p, int comps) {
	int y = s->y++ - s->y0, x, r; if (y < 0 || y >= s->ch) return;
	r = (int)((s64)y * s->dh / s->ch); if (r != s->row) { sink_flush(s); s->row = r; }
	for (x = 0; x < s->sw; x++, p += comps) { int m = s->map[x]; if (m < 0) continue; u32 *a = s->acc + m * 3; if (comps == 4) { int al = p[3]; a[0] += (p[0] * al + 18 * (255 - al)) / 255; a[1] += (p[1] * al + 19 * (255 - al)) / 255; a[2] += (p[2] * al + 25 * (255 - al)) / 255; } else { a[0] += p[0]; a[1] += p[1]; a[2] += p[2]; } }
	s->rows++;
}
static void sink_end(Sink *s, Img *im) { sink_flush(s); sceKernelDcacheWritebackRange(s->out, s->stride * im->h * 4); sink_free(s); }

// ---- JPEG: decoded row by row straight from the memory card, using the decoder's own 1/2, 1/4, 1/8 scaling
typedef struct { struct jpeg_source_mgr m; SceUID fd; int left; unsigned char buf[8192]; } JSrc;
typedef struct { struct jpeg_error_mgr m; jmp_buf jb; } JErr;
static void j_nop(j_decompress_ptr c) {}
static boolean j_fill(j_decompress_ptr c) {
	JSrc *s = (JSrc *)c->src; int n = s->left < (int)sizeof s->buf ? s->left : (int)sizeof s->buf; if (n > 0) n = sceIoRead(s->fd, s->buf, n);
	if (n <= 0) { s->buf[0] = 0xFF; s->buf[1] = JPEG_EOI; n = 2; s->left = 0; } else s->left -= n;
	s->m.next_input_byte = s->buf; s->m.bytes_in_buffer = n; return TRUE;
}
static void j_skip(j_decompress_ptr c, long n) { while (n > (long)c->src->bytes_in_buffer) { n -= c->src->bytes_in_buffer; j_fill(c); if (((JSrc *)c->src)->left <= 0 && c->src->bytes_in_buffer <= 2) return; } c->src->next_input_byte += n; c->src->bytes_in_buffer -= n; }
static void j_exit(j_common_ptr c) { longjmp(((JErr *)c->err)->jb, 1); }
static void j_msg(j_common_ptr c) {}
static int ru16(const unsigned char *p, int le) { return le ? p[0] | p[1] << 8 : p[0] << 8 | p[1]; }
static u32 ru32(const unsigned char *p, int le) { return le ? p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24 : (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static int exif(const unsigned char *b, int n, u32 *toff, u32 *tlen) { // b points at "Exif\0\0"; returns the orientation, and where the embedded preview is
	int o = 1, k, i, le; u32 ifd; if (toff) *toff = *tlen = 0; if (n < 14 || memcmp(b, "Exif\0", 5)) return 1;
	b += 6; n -= 6; le = b[0] == 'I'; ifd = ru32(b + 4, le);
	for (k = 0; k < 2 && ifd && ifd + 2 <= (u32)n; k++) {
		int c = ru16(b + ifd, le); if (ifd + 2 + c * 12 + 4 > (u32)n) break;
		for (i = 0; i < c; i++) { const unsigned char *e = b + ifd + 2 + i * 12; int tag = ru16(e, le); if (!k && tag == 0x112) o = ru16(e + 8, le); if (k && toff) { if (tag == 0x201) *toff = ru32(e + 8, le); if (tag == 0x202) *tlen = ru32(e + 8, le); } }
		ifd = ru32(b + ifd + 2 + c * 12, le);
	}
	return o;
}
static int fits(int n) { void *p = malloc(n); free(p); return p != 0; }
static int room_for(int n) { // if memory is short, give up the game backdrops that are not on screen; they reload by themselves
	int i; if (fits(n)) return 1;
	for (i = 0; i < NHERO; i++) if (i != heroCur && i != heroPrev && heroes[i].state != 1) { heroes[i].state = 0; heroes[i].game = -1; free(heroes[i].im.px); heroes[i].im.px = 0; }
	return fits(n);
}
static int jpeg_(SceUID fd, u32 off, int len, int orient, int square, float keep, int maxw, int maxh, Img *im) {
	struct jpeg_decompress_struct c; JErr e; JSrc *s = malloc(sizeof *s); Sink k; unsigned char *volatile row = 0; volatile int have = 0; jpeg_saved_marker_ptr m;
	if (!s) return 0;
	memset(&k, 0, sizeof k); memset(&c, 0, sizeof c); c.err = jpeg_std_error(&e.m); e.m.error_exit = j_exit; e.m.output_message = j_msg;
	if (setjmp(e.jb)) { jpeg_destroy_decompress(&c); free(row); free(s); if (have && k.y > k.sh / 3) { sink_end(&k, im); return 1; } if (have) { sink_free(&k); free(k.out); } im->px = 0; return 0; } // a cut-off file still shows what it has
	jpeg_create_decompress(&c); s->fd = fd; s->left = len; sceIoLseek(fd, off, PSP_SEEK_SET); s->m.init_source = j_nop; s->m.term_source = j_nop; s->m.fill_input_buffer = j_fill; s->m.skip_input_data = j_skip; s->m.resync_to_restart = jpeg_resync_to_restart; s->m.bytes_in_buffer = 0; s->m.next_input_byte = 0; c.src = &s->m;
	if (!orient) jpeg_save_markers(&c, JPEG_APP0 + 1, 0xFFFF);
	jpeg_read_header(&c, TRUE);
	if (!orient) { orient = 1; for (m = c.marker_list; m; m = m->next) if (m->marker == JPEG_APP0 + 1 && m->data_length > 14 && !memcmp(m->data, "Exif", 4)) { orient = exif(m->data, m->data_length, 0, 0); break; } }
	if (c.progressive_mode) { // these need the whole picture in memory at once
		int i, need = 400000; for (i = 0; i < c.num_components; i++) { jpeg_component_info *q = &c.comp_info[i]; need += (int)((c.image_width * q->h_samp_factor / c.max_h_samp_factor + 15) / 8) * ((c.image_height * q->v_samp_factor / c.max_v_samp_factor + 15) / 8) * 128; }
		if (need > 14000000 || !room_for(need + (square ? 0 : maxw * maxh * 4))) longjmp(e.jb, 1);
	}
	int tw = square ? square : maxw, th = square ? square : maxh; if (!square && orient > 4) { int q = tw; tw = th; th = q; }
	c.scale_num = 1; for (c.scale_denom = 8; c.scale_denom > 1; c.scale_denom /= 2) { int w = c.image_width / c.scale_denom, h = c.image_height / c.scale_denom; if (square ? (w >= tw && h >= th) : (w >= tw || h >= th)) break; }
	c.out_color_space = JCS_RGB; c.dct_method = JDCT_IFAST; c.do_fancy_upsampling = FALSE; jpeg_start_decompress(&c);
	row = malloc(c.output_width * 3); if (!row || !sink_init(&k, c.output_width, c.output_height, orient, square, keep, maxw, maxh, im)) longjmp(e.jb, 1);
	have = 1; while (c.output_scanline < c.output_height) { JSAMPROW r = row; jpeg_read_scanlines(&c, &r, 1); sink_row(&k, row, 3); }
	sink_end(&k, im); jpeg_destroy_decompress(&c); free(row); free(s); return 1;
}
static int other(SceUID fd, u32 off, int len, int square, int maxw, int maxh, Img *im) { // PNG and BMP
	int w, h, c, y, ok = 0; Sink k; unsigned char *b, *p = 0; if (len < 32 || len > 5 * 1024 * 1024 || !(b = malloc(len))) return 0;
	sceIoLseek(fd, off, PSP_SEEK_SET); if (sceIoRead(fd, b, len) == len && stbi_info_from_memory(b, len, &w, &h, &c) && (s64)w * h <= 2200000 && room_for(w * h * 9 + 200000)) p = stbi_load_from_memory(b, len, &w, &h, &c, 4);
	free(b); if (p && sink_init(&k, w, h, 1, square, 1, maxw, maxh, im)) { for (y = 0; y < h; y++) sink_row(&k, p + y * w * 4, 4); sink_end(&k, im); ok = 1; }
	stbi_image_free(p); return ok;
}
static int picture_at(const char *path, u32 off, int len, int square, int maxw, int maxh, Img *im) {
	unsigned char h[4]; int ok = 0; SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0); im->px = 0; if (fd < 0) return 0;
	if (!len) len = (int)sceIoLseek(fd, 0, PSP_SEEK_END) - off;
	sceIoLseek(fd, off, PSP_SEEK_SET);
	if (sceIoRead(fd, h, 4) == 4) {
		if (h[0] == 0xFF && h[1] == 0xD8) {
			if (square && len > 200000) { // big photo: the camera's own small preview is much faster to read
				unsigned char *b = malloc(65536); int n; u32 to, tl;
				if (b) {
					sceIoLseek(fd, off, PSP_SEEK_SET); n = sceIoRead(fd, b, 65536); int p = 2, o;
					while (p + 4 < n && b[p] == 0xFF && b[p + 1] != 0xDA) { int l = b[p + 2] << 8 | b[p + 3]; if (b[p + 1] == 0xE1 && p + 4 + 14 < n && !memcmp(b + p + 4, "Exif", 4)) { int m = l - 2; if (p + 4 + m > n) m = n - p - 4; o = exif(b + p + 4, m, &to, &tl); if (to && tl > 200 && tl < 65536) ok = jpeg_(fd, off + p + 10 + to, tl, o < 1 || o > 8 ? 1 : o, square, .86f, 0, 0, im); break; } p += 2 + l; }
					free(b);
				}
			}
			if (!ok) ok = jpeg_(fd, off, len, 0, square, 1, maxw, maxh, im);
		} else ok = other(fd, off, len, square, maxw, maxh, im);
	}
	sceIoClose(fd); return ok;
}
// ---- finding files -------------------------------------------------------------------------------
static int ext(const char *n, const char *e) { int a = strlen(n), b = strlen(e); return a > b && !strcasecmp(n + a - b, e); }
static void walk(const char *dir, int kind, int depth) {
	SceUID d = sceIoDopen(dir); if (d < 0) return;
	SceIoDirent *e = memalign(64, sizeof *e); char *p = malloc(512); if (!e || !p) { free(e); free(p); sceIoDclose(d); return; }
	for (;;) {
		memset(e, 0, sizeof *e); if (sceIoDread(d, e) <= 0) break; const char *n = e->d_name; if (n[0] == '.') continue;
		if (snprintf(p, 512, "%s/%s", dir, n) > 254) continue;
		if (FIO_S_ISDIR(e->d_stat.st_mode)) { if (depth < 2) walk(p, kind, depth + 1); continue; }
		if (!kind && nPhotos < MAXP && (ext(n, ".jpg") || ext(n, ".jpeg") || ext(n, ".png") || ext(n, ".bmp"))) {
			Photo *q = &photos[nPhotos]; time_t t = 0; strcpy(q->path, p); q->name = strrchr(q->path, '/') + 1 - q->path; sceRtcGetTime_t((ScePspDateTime *)&e->d_stat.sce_st_mtime, &t); q->time = (u32)t; nPhotos++;
		}
		int t_ = kind == 2 ? vid_name(n) : 0; if (t_ && nVideos < MAXV) { Video *q = &videos[nVideos]; memset(q, 0, sizeof *q); strcpy(q->path, p); snprintf(q->title, sizeof q->title, "%.*s", (int)(strrchr(n, '.') - n), n); nVideos++; }
		if (kind == 1 && nTracks < MAXT && ext(n, ".mp3")) { Track *q = &tracks[nTracks]; memset(q, 0, sizeof *q); strcpy(q->path, p); q->size = e->d_stat.st_size; snprintf(q->title, sizeof q->title, "%.*s", (int)strlen(n) - 4, n); nTracks++; }
	}
	free(e); free(p); sceIoDclose(d);
}
static int cmpP(const void *a, const void *b) { const Photo *x = a, *y = b; return x->time != y->time ? (x->time > y->time ? -1 : 1) : strcasecmp(x->path, y->path); }
static int cmpT(const void *a, const void *b) { return strcasecmp(((Track *)a)->path, ((Track *)b)->path); }
static void scan(int kind) {
	static const char *R[3][8] = {{"ms0:/PICTURE", "ms0:/PSP/PHOTO", "ms0:/DCIM", "ef0:/PICTURE", "ef0:/PSP/PHOTO", "ef0:/DCIM"}, {"ms0:/MUSIC", "ms0:/PSP/MUSIC", "ef0:/MUSIC", "ef0:/PSP/MUSIC"}, {"ms0:/VIDEO", "ms0:/PSP/VIDEO", "ms0:/MP_ROOT", "ef0:/VIDEO", "ef0:/PSP/VIDEO", "ef0:/MP_ROOT"}}; int i;
	if (kind == 2) { if ((videos = malloc(sizeof(Video) * MAXV))) { for (i = 0; i < 8 && R[2][i]; i++) walk(R[2][i], 2, 0); vid_sorted(); } scanState[2] = 2; return; }
	if (kind ? !(tracks = malloc(sizeof(Track) * MAXT)) : !(photos = malloc(sizeof(Photo) * MAXP))) { scanState[kind] = 2; return; }
	for (i = 0; i < 8 && R[kind][i]; i++) walk(R[kind][i], kind, 0);
	if (kind) { if (nTracks) { tracks = realloc(tracks, sizeof(Track) * nTracks); qsort(tracks, nTracks, sizeof(Track), cmpT); } } else if (nPhotos) { photos = realloc(photos, sizeof(Photo) * nPhotos); qsort(photos, nPhotos, sizeof(Photo), cmpP); }
	scanState[kind] = 2;
}
// ---- ID3v2 tags ----------------------------------------------------------------------------------
static int put8(char *o, int n, int cap, int c) { int l = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4; if (n + l >= cap) return n; if (l == 1) o[n] = c; else if (l == 2) { o[n] = 0xC0 | c >> 6; o[n + 1] = 0x80 | (c & 63); } else if (l == 3) { o[n] = 0xE0 | c >> 12; o[n + 1] = 0x80 | (c >> 6 & 63); o[n + 2] = 0x80 | (c & 63); } else { o[n] = 0xF0 | c >> 18; o[n + 1] = 0x80 | (c >> 12 & 63); o[n + 2] = 0x80 | (c >> 6 & 63); o[n + 3] = 0x80 | (c & 63); } return n + l; }
static void tagtext(const unsigned char *b, int n, char *o, int cap) { // to UTF-8; left empty if the font cannot draw it properly
	int e = b[0], i = 1, k = 0, le = 0, c, bad = 0; const char *r;
	if (e == 1 || e == 2) { if (e == 1 && n >= 3) { le = b[1] == 0xFF; i = 3; } for (; i + 1 < n; i += 2) { c = ru16(b + i, le); if (!c) break; if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) { c = 0x10000 + ((c - 0xD800) << 10) + (ru16(b + i + 2, le) - 0xDC00); i += 2; } k = put8(o, k, cap, c); } }
	else for (; i < n && b[i]; i++) { if (e == 3) { if (k < cap - 1) o[k++] = b[i]; } else k = put8(o, k, cap, b[i]); }
	o[k] = 0; for (r = o; *r;) { c = utf8(&r); if (glyph(c) < 0) bad += c >= 0x2E80 ? 1000 : 1; } if (bad * 3 > k) o[0] = 0;
}
static void read_meta(Track *t) {
	unsigned char h[10], b[260]; SceUID fd = sceIoOpen(t->path, PSP_O_RDONLY, 0); char title[96] = "", artist[64] = "", *s; if (fd < 0) { t->meta = 1; return; }
	if (sceIoRead(fd, h, 10) == 10 && !memcmp(h, "ID3", 3)) {
		int v = h[3], uns = h[5] & 0x80; u32 end = 10 + ((h[6] & 127) << 21 | (h[7] & 127) << 14 | (h[8] & 127) << 7 | (h[9] & 127)), p = 10; t->tag = end;
		if ((h[5] & 0x40) && v >= 3 && sceIoRead(fd, b, 4) == 4) p += v == 3 ? 4 + ru32(b, 0) : (u32)((b[0] & 127) << 21 | (b[1] & 127) << 14 | (b[2] & 127) << 7 | (b[3] & 127));
		while (p + 10 < end) {
			int hl = v == 2 ? 6 : 10, n; u32 len; sceIoLseek(fd, p, PSP_SEEK_SET); if (sceIoRead(fd, h, hl) != hl || !h[0]) break;
			len = v == 2 ? (u32)(h[3] << 16 | h[4] << 8 | h[5]) : v == 3 ? ru32(h + 4, 0) : (u32)((h[4] & 127) << 21 | (h[5] & 127) << 14 | (h[6] & 127) << 7 | (h[7] & 127)); if (!len || p + hl + len > end) break;
			int T = !memcmp(h, v == 2 ? "TT2" : "TIT2", v == 2 ? 3 : 4), A = !memcmp(h, v == 2 ? "TP1" : "TPE1", v == 2 ? 3 : 4), P = !memcmp(h, v == 2 ? "PIC" : "APIC", v == 2 ? 3 : 4);
			if (T || A || (P && !t->artLen)) {
				n = sceIoRead(fd, b, len < 256 ? len : 256);
				if (n > 1 && T) tagtext(b, n, title, sizeof title); if (n > 1 && A) tagtext(b, n, artist, sizeof artist);
				if (P && !uns && n > 8) { int i = v == 2 ? 4 : 1; if (v != 2) { while (i < n && b[i]) i++; i++; } i++; if (b[0] == 1 || b[0] == 2) { while (i + 1 < n && (b[i] || b[i + 1])) i += 2; i += 2; } else { while (i < n && b[i]) i++; i++; } if (i < n) { t->artOff = p + hl + i; t->artLen = len - i; } }
			}
			p += hl + len;
		}
	}
	sceIoClose(fd);
	if (!artist[0] && !title[0] && (s = strstr(t->title, " - "))) { snprintf(artist, sizeof artist, "%.*s", (int)(s - t->title), t->title); snprintf(title, sizeof title, "%s", s + 3); }
	if (title[0]) strcpy(t->title, title); strcpy(t->artist, artist); t->meta = 1;
}
static void load_art(int ti) {
	Track *t = &tracks[ti]; int k = arts[0].state == 2 && arts[0].use ? 1 : 0, ok, i, x, y, n; Art *a = &arts[k]; char p[300]; static const char *C[] = {"cover.jpg", "folder.jpg", "cover.png", "folder.png"};
	if (a->use) return; // both are on screen, try again next time
	if (!t->meta) read_meta(t);
	a->state = 1; a->track = ti; free(a->im.px); a->im.px = 0; ok = t->artLen && picture_at(t->path, t->artOff, t->artLen, 128, 0, 0, &a->im);
	for (i = 0; i < 4 && !ok; i++) { strcpy(p, t->path); char *s = strrchr(p, '/'); strcpy(s + 1, C[i]); SceIoStat st; if (sceIoGetstat(p, &st) >= 0) ok = picture_at(p, 0, 0, 128, 0, 0, &a->im); }
	if (ok) { // a tiny blurred copy becomes the backdrop
		if (!a->wash.px) a->wash.px = memalign(64, 16 * 16 * 4 * 2); u32 *w = a->wash.px, *z = w + 256, *s = a->im.px;
		if (w) {
			for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) z[y * 16 + x] = s[(y * a->im.h / 16) * a->im.bw + x * a->im.w / 16];
			for (n = 0; n < 2; n++) { for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) { int r = 0, g = 0, b = 0, q = 0, i, j; for (j = -2; j <= 2; j++) for (i = -2; i <= 2; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X > 15 || Y > 15) continue; u32 c = z[Y * 16 + X]; r += c & 255; g += c >> 8 & 255; b += c >> 16 & 255; q++; } w[y * 16 + x] = 0xFF000000 | r / q | g / q << 8 | b / q << 16; } if (!n) memcpy(z, w, 1024); }
			a->wash.tw = a->wash.th = a->wash.w = a->wash.h = a->wash.bw = 16; a->wash.lin = 1; sceKernelDcacheWritebackRange(w, 1024);
		}
	}
	a->state = ok ? 2 : 3;
}
static void load_view(int i) {
	int k = views[0].use ? 1 : 0; View *v = &views[k]; if (v->use) return;
	v->state = 1; v->photo = i; free(v->im.px); v->im.px = 0; v->state = picture_at(photos[i].path, 0, 0, 0, 960, 544, &v->im) ? 2 : 3;
}
static void load_thumb(int i) {
	static u32 turn; int k, best = -1; u32 old = ~0u;
	for (k = 0; k < NTHUMB; k++) { if (thumbs[k].state && thumbs[k].photo == i) return; if (thumbs[k].seen < old && thumbs[k].seen + 2 < frameNo) { old = thumbs[k].seen; best = k; } }
	if (best < 0) return;
	turn++; Thumb *h = &thumbs[best]; h->state = 0; free(h->im.px); h->im.px = 0; h->photo = i; h->seen = frameNo; h->state = picture_at(photos[i].path, 0, 0, 80, 0, 0, &h->im) ? 2 : 3;
}
int media_work(void) { // called by the loader thread; one job at a time, most urgent first
	int i;
	if ((i = viewWant) >= 0 && i < nPhotos) { load_view(i); if (viewWant == i) viewWant = -1; return 1; }
	for (i = 0; i < 3; i++) if (scanWant & (1 << i)) { scanWant &= ~(1 << i); if (!scanState[i]) { scanState[i] = 1; scan(i); } return 1; }
	if ((i = artWant) >= 0 && i < nTracks) { load_art(i); if (artWant == i) artWant = -1; return 1; }
	if ((i = metaWant) >= 0 && i < nTracks) { if (!tracks[i].meta) read_meta(&tracks[i]); metaWant = -1; return 1; }
	if ((i = vidWant) >= 0 && i < nVideos) { if (!videos[i].meta) vid_meta(&videos[i]); vidWant = -1; return 1; }
	if ((i = thumbWant) >= 0 && i < nPhotos) { load_thumb(i); if (thumbWant == i) thumbWant = -1; return 1; }
	return 0;
}
