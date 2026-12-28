#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include "mp4.h"

static u32 be(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static u64 be64(const u8 *p) { return (u64)be(p) << 32 | be(p + 4); }
#define CC(a, b, c, d) ((u32)(a) << 24 | (b) << 16 | (c) << 8 | (d))
static int rd(Mp4 *m, u64 off, void *b, int n) { return sceIoLseek(m->fd, off, PSP_SEEK_SET) == (SceOff)off && sceIoRead(m->fd, b, n) == n; }
static int box(Mp4 *m, u64 at, u64 end, u32 *type, u64 *body, u64 *next) { // 0 at the end or when the file makes no sense
	u8 h[16]; u64 n; if (at + 8 > end || !rd(m, at, h, 8)) return 0; n = be(h); *type = be(h + 4); *body = at + 8;
	if (n == 1) { if (!rd(m, at + 8, h, 8)) return 0; n = be64(h); *body = at + 16; } else if (n == 0) n = end - at;
	if (n < *body - at || n > end - at) return 0; *next = at + n; return 1;
}
// ---- H.264 sequence parameters: picture size, and whether the PSP's decoder takes it ---------------
typedef struct { const u8 *p; int n, bit; } Bits;
static u32 bits(Bits *b, int n) { u32 v = 0; while (n--) { int i = b->bit >> 3; v = v << 1 | (i < b->n ? b->p[i] >> (7 - (b->bit & 7)) & 1 : 0); b->bit++; } return v; }
static u32 ue(Bits *b) { int z = 0; while (!bits(b, 1)) if (++z > 31) return 0; return z ? (1u << z) - 1 + bits(b, z) : 0; }
static int se(Bits *b) { u32 v = ue(b); return v & 1 ? (int)(v + 1) / 2 : -(int)(v / 2); }
static void hrd(Bits *b) { u32 n = ue(b) + 1; bits(b, 8); while (n-- && b->bit < b->n * 8) { ue(b); ue(b); bits(b, 1); } bits(b, 20); }
static int sps(Trk *t, const u8 *s, int n) { // returns 1 for interlaced
	u8 r[256]; int i, k = 0, z = 0; Bits b; u32 w, h, fo, pt; if (n < 5) return 0;
	for (i = 1; i < n && k < (int)sizeof r; i++) { if (z >= 2 && s[i] == 3) { z = 0; continue; } z = s[i] ? 0 : z + 1; r[k++] = s[i]; }
	b.p = r; b.n = k; b.bit = 0; t->profile = bits(&b, 8); bits(&b, 8); t->level = bits(&b, 8); ue(&b);
	if (t->profile >= 100 || t->profile == 44) {
		int cf = ue(&b); if (cf == 3) bits(&b, 1); ue(&b); ue(&b); bits(&b, 1);
		if (bits(&b, 1)) for (i = 0; i < (cf == 3 ? 12 : 8); i++) if (bits(&b, 1)) { int last = 8, nx = 8, j; for (j = 0; j < (i < 6 ? 16 : 64); j++) { if (nx) nx = (last + se(&b) + 256) & 255; last = nx ? nx : last; } }
	}
	ue(&b); pt = ue(&b); if (pt == 0) ue(&b); else if (pt == 1) { bits(&b, 1); se(&b); se(&b); for (i = ue(&b); i > 0 && b.bit < b.n * 8; i--) se(&b); }
	t->refs = ue(&b); bits(&b, 1); w = (ue(&b) + 1) * 16; h = ue(&b) + 1; fo = bits(&b, 1); h *= 16 * (2 - fo); if (!fo) bits(&b, 1); bits(&b, 1);
	if (bits(&b, 1)) { int l = ue(&b), rr = ue(&b), tp = ue(&b), bt = ue(&b); w -= (l + rr) * 2; h -= (tp + bt) * 2 * (2 - fo); }
	t->w = w; t->h = h; t->reorder = -1;
	if (bits(&b, 1)) { // VUI, only for the reorder depth at its end
		int nal, vcl; if (bits(&b, 1) && bits(&b, 8) == 255) bits(&b, 32); if (bits(&b, 1)) bits(&b, 1); if (bits(&b, 1)) { bits(&b, 4); if (bits(&b, 1)) bits(&b, 24); } if (bits(&b, 1)) { ue(&b); ue(&b); } if (bits(&b, 1)) { bits(&b, 32); bits(&b, 32); bits(&b, 1); }
		if ((nal = bits(&b, 1))) hrd(&b); if ((vcl = bits(&b, 1))) hrd(&b); if (nal || vcl) bits(&b, 1); bits(&b, 1); if (bits(&b, 1)) { bits(&b, 1); ue(&b); ue(&b); ue(&b); ue(&b); t->reorder = ue(&b); }
	}
	return !fo;
}
// ---- boxes -----------------------------------------------------------------------------------------
static int inter; // interlaced, noted while reading avcC
static u32 descr(const u8 **p, const u8 *e) { u32 n = 0; int i; for (i = 0; i < 4 && *p < e; i++) { u8 c = *(*p)++; n = n << 7 | (c & 127); if (!(c & 128)) break; } return n; }
static void aac(Trk *t, const u8 *p, int n) { // esds: find the AudioSpecificConfig
	static const int R[13] = {96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350}; const u8 *e = p + n; int tag, i; Bits b;
	p += 4; while (p + 2 < e) {
		tag = *p++; u32 l = descr(&p, e);
		if (tag == 3) { if (p + 3 > e) return; int f = p[2]; p += 3 + (f & 0x80 ? 2 : 0) + (f & 0x20 ? 1 : 0) + (f & 0x40 ? p[3] + 1 : 0); }
		else if (tag == 4) { if (p + 13 > e) return; if (p[0] != 0x40 && p[0] != 0x67) { t->codec = CC('?', '?', '?', '?'); return; } p += 13; }
		else if (tag == 5) { b.p = p; b.n = e - p < (int)l ? e - p : (int)l; b.bit = 0; t->aot = bits(&b, 5); i = bits(&b, 4); t->rate = i == 15 ? (int)bits(&b, 24) : i < 13 ? R[i] : 0; t->ch = bits(&b, 4); if (t->aot == 5 || t->aot == 29) t->aot = 2; return; } // the PSP decodes the plain AAC part of HE-AAC
		else p += l;
	}
}
static void stsd(Mp4 *m, Trk *t, u64 at, u64 end) {
	u32 ty, n; u64 b, nx, c; u8 *q; if (!box(m, at + 8, end, &ty, &b, &nx)) return; t->codec = ty; int vid = ty == CC('a', 'v', 'c', '1') || ty == CC('a', 'v', 'c', '3'), aud = ty == CC('m', 'p', '4', 'a'); if (!vid && !aud) return;
	u8 h[36]; if (aud) { if (!rd(m, b, h, 28)) return; t->ch = h[16] << 8 | h[17]; t->rate = h[24] << 8 | h[25]; int v = h[8] << 8 | h[9]; c = b + 28 + (v == 1 ? 16 : v == 2 ? 36 : 0); } else c = b + 78;
	for (; box(m, c, nx, &ty, &b, &at); c = at) {
		if (aud && ty == CC('w', 'a', 'v', 'e')) { at = b; continue; } // QuickTime wraps it once more
		if (!(vid && ty == CC('a', 'v', 'c', 'C')) && !(aud && ty == CC('e', 's', 'd', 's'))) continue;
		n = (u32)(at - b); if (n < 8 || n > 65536 || !(q = malloc(n + 8))) return; memset(q + n, 0, 8); if (!rd(m, b, q, n)) { free(q); return; }
		if (aud) aac(t, q, n); else {
			u32 p = 6, l; t->profile = q[1]; t->level = q[3]; t->nalLen = (q[4] & 3) + 1; l = q[6] << 8 | q[7]; p = 8;
			if ((q[5] & 31) && p + l + 3 <= n) { free(t->sps); t->sps = memalign(64, l + 64); t->spsLen = l; if (t->sps) memcpy(t->sps, q + p, l); inter = sps(t, q + p, l); p += l; for (l = (q[5] & 31) - 1; l && p + 2 < n; l--) p += 2 + (q[p] << 8 | q[p + 1]); if (p + 3 <= n && q[p]) { l = q[p + 1] << 8 | q[p + 2]; if (p + 3 + l <= n) { free(t->pps); t->pps = memalign(64, l + 64); t->ppsLen = l; if (t->pps) memcpy(t->pps, q + p + 3, l); } } }
		}
		free(q); return;
	}
}
static int tab(Mp4 *m, Tab *t, u64 b, u64 e, int skip, int each) { // skip: bytes before the entry count
	u8 h[4]; if (!rd(m, b + skip, h, 4)) return 0; t->n = be(h); if ((u64)t->n * each > e - b - skip - 4) return 0; free(t->p); t->p = 0; if (!t->n) return 1;
	if (!(t->p = malloc(t->n * each))) { m->why = MP4_MEMORY; return 0; } return rd(m, b + skip + 4, t->p, t->n * each);
}
static void trak(Mp4 *m, u64 at, u64 end, int full, u32 mscale) {
	u32 ty, hd = 0; u64 b, nx, st[5][2]; u8 h[92]; int d = 0, i; Trk t; s64 empty = 0, media = 0; memset(&t, 0, sizeof t); st[0][0] = at; st[0][1] = end; inter = 0; int il = 0;
	while (d >= 0) {
		if (!box(m, st[d][0], st[d][1], &ty, &b, &nx)) { d--; continue; }
		st[d][0] = nx;
		if ((ty == CC('m', 'd', 'i', 'a') || ty == CC('m', 'i', 'n', 'f') || ty == CC('s', 't', 'b', 'l') || ty == CC('e', 'd', 't', 's')) && d < 4) { d++; st[d][0] = b; st[d][1] = nx; continue; }
		if (ty == CC('t', 'k', 'h', 'd')) { if (rd(m, b, h, 84)) { u8 *p = h + (h[0] ? 52 : 40); int A = be(p), B = be(p + 4), C = be(p + 12), D = be(p + 16); t.rot = B > 0 && C < 0 ? 90 : B < 0 && C > 0 ? 270 : A < 0 && D < 0 ? 180 : 0; } }
		else if (ty == CC('e', 'l', 's', 't')) { if (rd(m, b, h, 8)) { int v = h[0], n = be(h + 4), sz = v ? 20 : 12; for (i = 0; i < n && i < 8; i++) { if (!rd(m, b + 8 + i * sz, h, sz)) break; s64 dur = v ? (s64)be64(h) : be(h), mt = v ? (s64)be64(h + 8) : (s64)(int)be(h + 4); if (mt < 0) empty += dur; else { media = mt; break; } } } }
		else if (ty == CC('m', 'd', 'h', 'd')) { if (rd(m, b, h, 36)) { if (h[0]) { t.scale = be(h + 20); t.dur = be64(h + 24); } else { t.scale = be(h + 12); t.dur = be(h + 16); } } }
		else if (ty == CC('h', 'd', 'l', 'r')) { if (rd(m, b, h, 12) && (!hd || be(h + 8) == CC('v', 'i', 'd', 'e') || be(h + 8) == CC('s', 'o', 'u', 'n'))) hd = be(h + 8); }
		else if (ty == CC('s', 't', 's', 'd')) { stsd(m, &t, b, nx); il = inter; }
		else if (ty == CC('s', 't', 's', 'z')) { if (rd(m, b, h, 12)) { t.szFix = be(h + 4); t.n = be(h + 8); if (full && !t.szFix) tab(m, &t.stsz, b, nx, 8, 4); } }
		else if (full) {
			if (ty == CC('s', 't', 't', 's')) tab(m, &t.stts, b, nx, 4, 8); if (ty == CC('c', 't', 't', 's')) tab(m, &t.ctts, b, nx, 4, 8); if (ty == CC('s', 't', 's', 'c')) tab(m, &t.stsc, b, nx, 4, 12);
			if (ty == CC('s', 't', 's', 's')) tab(m, &t.stss, b, nx, 4, 4); if (ty == CC('s', 't', 'c', 'o')) tab(m, &t.stco, b, nx, 4, 4); if (ty == CC('c', 'o', '6', '4')) { t.co64 = 1; tab(m, &t.stco, b, nx, 4, 8); }
		}
	}
	if (t.scale <= 0) t.scale = 1000; t.shift = media - (mscale ? empty * t.scale / mscale : 0);
	int v = hd == CC('v', 'i', 'd', 'e') && !m->hasV && t.n, a = hd == CC('s', 'o', 'u', 'n') && !m->hasA && t.n && t.codec == CC('m', 'p', '4', 'a') && t.aot == 2 && t.rate >= 8000 && t.rate <= 48000 && (t.ch == 1 || t.ch == 2);
	if (v) { m->v = t; m->hasV = 1; if (!t.sps || !t.pps) m->why = MP4_CODEC; else if (il) m->why = MP4_INTERLACED; else if (t.profile != 66 && t.profile != 77 && t.profile != 88) m->why = MP4_PROFILE; else if (t.w > 720 || t.h > 480 || t.w < 16 || t.h < 16) m->why = MP4_BIG; else if (t.refs > 3 || t.reorder > 1) m->why = MP4_REFS; }
	else if (a) { m->a = t; m->hasA = 1; }
	else { if (hd == CC('s', 'o', 'u', 'n')) m->deaf = 1; free(t.sps); free(t.pps); Tab *q[6] = {&t.stts, &t.ctts, &t.stsc, &t.stsz, &t.stco, &t.stss}; for (i = 0; i < 6; i++) free(q[i]->p); }
}
static int sane(Trk *t) { // tables have to agree before anything trusts them
	u32 i, s = 0; if (!t->stts.n || !t->stsc.n || !t->stco.n || (!t->szFix && t->stsz.n < t->n) || be(t->stsc.p) != 1) return 0;
	for (i = 0; i < t->stts.n; i++) { u32 c = be(t->stts.p + i * 8); if (c > t->n - s) { s = t->n; break; } s += c; } if (s < t->n) t->n = s;
	if (t->ctts.n) { for (i = s = 0; i < t->ctts.n && s < t->n; i++) { u32 c = be(t->ctts.p + i * 8); if (c > t->n - s) c = t->n - s; s += c; } if (s < t->n) t->ctts.n = 0; }
	for (i = 0; i < t->stsc.n; i++) if (!be(t->stsc.p + i * 12 + 4) || (i && be(t->stsc.p + i * 12) <= be(t->stsc.p + i * 12 - 12))) return 0;
	t->maxSize = t->szFix; for (i = 0; !t->szFix && i < t->n; i++) { u32 z = be(t->stsz.p + i * 4); if (z > t->maxSize) t->maxSize = z; }
	return t->n > 0;
}
int mp4_open(Mp4 *m, const char *path, int full) {
	u32 ty, sc = 0; u64 at = 0, b, nx, e, c; u8 h[32]; int moov = 0; memset(m, 0, sizeof *m); m->fd = sceIoOpen(path, PSP_O_RDONLY, 0); if (m->fd < 0) { m->why = MP4_BAD; return m->why; }
	m->size = sceIoLseek(m->fd, 0, PSP_SEEK_END);
	while (!moov && box(m, at, m->size, &ty, &b, &nx)) {
		if (ty == CC('m', 'o', 'o', 'f')) m->frag = 1;
		if (ty == CC('m', 'o', 'o', 'v')) {
			moov = 1; e = nx;
			for (c = b; box(m, c, e, &ty, &b, &nx); c = nx) {
				if (ty == CC('m', 'v', 'h', 'd') && rd(m, b, h, 32)) { sc = be(h + (h[0] ? 20 : 12)); u64 d = h[0] ? be64(h + 24) : be(h + 16); m->len = sc ? (float)((double)d / sc) : 0; }
				if (ty == CC('m', 'v', 'e', 'x')) m->frag = 1;
				if (ty == CC('t', 'r', 'a', 'k')) trak(m, b, nx, full, sc);
			}
			break;
		}
		at = nx;
	}
	if (m->frag) m->why = MP4_FRAG; else if (!moov) m->why = MP4_BAD; else if (!m->hasV && !m->why) m->why = MP4_NOVIDEO;
	if (m->hasV && m->len <= 0) m->len = (float)((double)m->v.dur / m->v.scale);
	if (full && !m->why) { if (!sane(&m->v)) m->why = MP4_BAD; else if (m->hasA && !sane(&m->a)) m->hasA = 0; }
	return m->why;
}
void mp4_close(Mp4 *m) {
	int i, k; if (m->fd >= 0) sceIoClose(m->fd); m->fd = -1;
	for (k = 0; k < 2; k++) { Trk *t = k ? &m->a : &m->v; Tab *q[6] = {&t->stts, &t->ctts, &t->stsc, &t->stsz, &t->stco, &t->stss}; for (i = 0; i < 6; i++) free(q[i]->p); free(t->sps); free(t->pps); memset(t, 0, sizeof *t); }
}
// ---- walking through samples -------------------------------------------------------------------------
static u32 size_of(const Trk *t, u32 i) { return t->szFix ? t->szFix : be(t->stsz.p + i * 4); }
static u64 chunk_off(const Trk *t, u32 c) { return c >= t->stco.n ? ~0ull : t->co64 ? be64(t->stco.p + c * 8) : be(t->stco.p + c * 4); }
void cur_set(const Trk *t, Cur *c, u32 i) {
	u32 s, n; memset(c, 0, sizeof *c); if (i > t->n) i = t->n; c->i = i;
	for (s = i; c->tI < t->stts.n; c->tI++) { n = be(t->stts.p + c->tI * 8); u32 d = be(t->stts.p + c->tI * 8 + 4); if (s < n) { c->dts += (u64)s * d; c->tLeft = n - s; break; } s -= n; c->dts += (u64)n * d; }
	for (s = i; c->cI < t->ctts.n; c->cI++) { n = be(t->ctts.p + c->cI * 8); if (s < n) { c->cLeft = n - s; break; } s -= n; }
	for (s = i; c->sI < t->stsc.n; c->sI++) { // runs of equally filled chunks
		const u8 *p = t->stsc.p + c->sI * 12; u32 per = be(p + 4), first = be(p) - 1, last = c->sI + 1 < t->stsc.n ? be(p + 12) - 1 : 0xFFFFFFFF;
		if (last == 0xFFFFFFFF || (u64)s < (u64)(last - first) * per) { c->chunk = first + s / per; s %= per; c->left = per - s; break; } s -= (last - first) * per;
	}
	c->off = chunk_off(t, c->chunk); for (n = 0; n < s; n++) c->off += size_of(t, i - s + n);
}
int cur_get(const Trk *t, const Cur *c, u64 *off, u32 *size, s64 *us) {
	if (c->i >= t->n || c->off >> 62) return 0; *off = c->off; *size = size_of(t, c->i);
	s64 p = (s64)c->dts - t->shift + (c->cI < t->ctts.n ? (int)be(t->ctts.p + c->cI * 8 + 4) : 0); *us = p * 1000000 / t->scale; return 1;
}
void cur_next(const Trk *t, Cur *c) {
	if (c->i >= t->n) return; u32 z = size_of(t, c->i); c->i++;
	if (c->tI < t->stts.n) { c->dts += be(t->stts.p + c->tI * 8 + 4); if (!--c->tLeft) while (++c->tI < t->stts.n && !(c->tLeft = be(t->stts.p + c->tI * 8))); }
	if (c->cI < t->ctts.n && !--c->cLeft) while (++c->cI < t->ctts.n && !(c->cLeft = be(t->ctts.p + c->cI * 8)));
	c->off += z; if (--c->left) return;
	c->chunk++; if (c->sI + 1 < t->stsc.n && c->chunk + 1 >= be(t->stsc.p + c->sI * 12 + 12)) c->sI++; c->left = be(t->stsc.p + c->sI * 12 + 4); c->off = chunk_off(t, c->chunk);
}
static u32 key_at(const Trk *t, u32 i) { u32 lo = 0, hi = t->stss.n; while (lo < hi) { u32 k = (lo + hi) / 2; if (be(t->stss.p + k * 4) - 1 <= i) lo = k + 1; else hi = k; } return lo; } // how many are at or before i
u32 mp4_key_before(const Trk *t, u32 i) { u32 k; if (!t->stss.n) return i; k = key_at(t, i); return k ? be(t->stss.p + (k - 1) * 4) - 1 : 0; }
u32 mp4_key_after(const Trk *t, u32 i) { u32 k; if (!t->stss.n) return i + 1 < t->n ? i + 1 : i; k = key_at(t, i); return k < t->stss.n ? be(t->stss.p + k * 4) - 1 : 0xFFFFFFFF; }
u32 mp4_at(const Trk *t, s64 us) {
	s64 want = us * t->scale / 1000000 + t->shift; u64 d = 0; u32 i, s = 0; if (want <= 0) return 0;
	for (i = 0; i < t->stts.n; i++) { u32 n = be(t->stts.p + i * 8), e = be(t->stts.p + i * 8 + 4); if (d + (u64)n * e > (u64)want && e) return s + (u32)(((u64)want - d) / e) < t->n ? s + (u32)(((u64)want - d) / e) : t->n - 1; d += (u64)n * e; s += n; }
	return t->n ? t->n - 1 : 0;
}
