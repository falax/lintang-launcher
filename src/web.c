// Web: the on-screen keyboard, bookmarks, and handing over to a browser.
#include <pspkernel.h>
#include <psputility.h>
#include <psputility_osk.h>
#include <pspwlan.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "app.h"
#include "lang.h"

Mark marks[MAXMARK]; int nMarks; char tilefinch[64]; static int osk; static unsigned short tDesc[64], tOut[200], tIn[8]; static SceUtilityOskData od; static SceUtilityOskParams op;
static void wide(const char *s, unsigned short *o, int cap) { int i = 0; while (*s && i < cap - 1) { int c = utf8(&s); o[i++] = c < 0x10000 ? c : '?'; } o[i] = 0; }
static void osk_draw(void) { if (osk == 1 && sceUtilityOskGetStatus() == PSP_UTILITY_DIALOG_VISIBLE) sceUtilityOskUpdate(1); }
int osk_open(const char *desc, const char *start) {
	if (osk) return 0;
	memset(&od, 0, sizeof od); memset(&op, 0, sizeof op); wide(desc, tDesc, 64); wide(start, tIn, 8); memset(tOut, 0, sizeof tOut);
	od.language = PSP_UTILITY_OSK_LANGUAGE_DEFAULT; od.inputtype = PSP_UTILITY_OSK_INPUTTYPE_ALL; od.lines = 1; od.desc = tDesc; od.intext = tIn; od.outtext = tOut; od.outtextlength = 128; od.outtextlimit = 100;
	op.base.size = sizeof op; sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &op.base.language); sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_BUTTON_SWAP, &op.base.buttonSwap);
	op.base.graphicsThread = 17; op.base.accessThread = 19; op.base.fontThread = 18; op.base.soundThread = 16; op.datacount = 1; op.data = &od;
	int r = sceUtilityOskInitStart(&op); if (r < 0) return r;
	osk = 1; gfx_overlay = osk_draw; return 0;
}
int osk_poll(char *out, int cap) { // 0 not open, 1 still typing, 2 done, 3 cancelled
	int s, i, n = 0; if (!osk) return 0;
	s = sceUtilityOskGetStatus(); if (s == PSP_UTILITY_DIALOG_QUIT) { sceUtilityOskShutdownStart(); osk = 2; return 1; }
	if (!(s == PSP_UTILITY_DIALOG_NONE || s < 0)) return 1;
	if (osk == 1 && s == PSP_UTILITY_DIALOG_NONE && op.base.result == 0 && !tOut[0]) { static int w; if (++w < 120) return 1; w = 0; }
	osk = 0; gfx_overlay = 0; if (od.result == PSP_UTILITY_OSK_RESULT_CANCELLED || !tOut[0]) return 3;
	for (i = 0; tOut[i]; i++) { int c = tOut[i]; if (n + 4 >= cap) break; if (c < 0x80) out[n++] = c; else if (c < 0x800) { out[n++] = 0xC0 | c >> 6; out[n++] = 0x80 | (c & 63); } else { out[n++] = 0xE0 | c >> 12; out[n++] = 0x80 | (c >> 6 & 63); out[n++] = 0x80 | (c & 63); } }
	out[n] = 0; return 2;
}
static int ok(int c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '.' || c == '_'; }
#define TREX "http://www.trexfind.com/"
char searchUrl[200], searchName[40]; // where searches go; WEB.TXT can change it, because these services come and go
static int enc(const char *q, char *o, int n, int cap, int plus) { for (; *q && n + 4 < cap; q++) { if (*q == ' ' && plus) o[n++] = '+'; else if (ok(*q)) o[n++] = *q; else n += sprintf(o + n, "%%%02X", (unsigned char)*q); } o[n] = 0; return n; }
void web_search_url(const char *q, char *o, int cap) { enc(q, o, snprintf(o, cap, "%s", searchUrl), cap, 1); }
static void clean(const char *s, char *o, int cap) { int n = 0; for (; *s && n + 4 < cap; s++) { unsigned char c = *s; if (c == ' ') { if (s[1] && s[1] != ' ') n += sprintf(o + n, "%%20"); } else if (c < 0x21 || c > 0x7E) n += sprintf(o + n, "%%%02X", c); else o[n++] = c; } o[n] = 0; }
void web_fix_url(const char *s, char *o, int cap, int typed) { // http:// opens as it is. The PSP cannot do modern https, so TrexFind's reader fetches those pages
	char a[300]; while (*s == ' ') s++; int plain = !strncasecmp(s, "http://", 7), sec = !strncasecmp(s, "https://", 8); const char *h = s + (plain ? 7 : sec ? 8 : 0);
	if (!strncasecmp(h, "www.", 4)) h += 4; if (!strncasecmp(h, "trexfind.com", 12) || !strncasecmp(h, "frogfind.", 9) || !strncasecmp(h, "wiby.", 5)) { plain = 1; sec = 0; } // made for old browsers
	h = s + (!strncasecmp(s, "http://", 7) ? 7 : !strncasecmp(s, "https://", 8) ? 8 : 0);
	if (sec || (typed && !plain)) { snprintf(a, sizeof a, "https://%s", h); int n = strlen(a); while (n && a[n - 1] == ' ') a[--n] = 0; enc(a, o, snprintf(o, cap, TREX "read.php?url="), cap, 0); }
	else { snprintf(a, sizeof a, "http://%s", h); clean(a, o, cap); }
}
static int there(const char *p) { SceIoStat s; return sceIoGetstat(p, &s) >= 0; }
void web_setup(void) {
	static const char *D[][2] = {{"TrexFind", TREX}, {"TrexFind News", TREX "news.php"}, {"FrogFind.de", "http://frogfind.de/"}, {"Wiby", "http://wiby.me/"}}; char p[300], l[400], *b; int i; FILE *f;
	nMarks = 0; strcpy(searchUrl, TREX "search.php?q="); strcpy(searchName, "TrexFind"); for (i = 0; i < 4; i++) { strcpy(marks[i].name, D[i][0]); strcpy(marks[i].url, D[i][1]); nMarks++; }
	snprintf(p, sizeof p, "%sWEB.TXT", appDir); if ((f = fopen(p, "r"))) { // own bookmarks, one per line: name | address
		while (fgets(l, sizeof l, f) && nMarks < MAXMARK) {
			l[strcspn(l, "\r\n")] = 0; char *q = l + strspn(l, " \t\xEF\xBB\xBF"); if (*q == '#' || !(b = strchr(q, '|'))) continue; *b++ = 0; char *e = q + strlen(q); while (e > q && e[-1] == ' ') *--e = 0; if (!*q || !b[strspn(b, " ")]) continue;
			if (!strcasecmp(q, "search")) { // search | http://example.com/?q=
				b += strspn(b, " "); if (strncasecmp(b, "http://", 7)) continue; clean(b, searchUrl, sizeof searchUrl); snprintf(searchName, sizeof searchName, "%s", searchUrl + 7); searchName[strcspn(searchName, "/?")] = 0; continue;
			}
			snprintf(marks[nMarks].name, sizeof marks[0].name, "%s", q); web_fix_url(b, marks[nMarks].url, sizeof marks[0].url, 0); nMarks++;
		}
		fclose(f);
	}
	tilefinch[0] = 0; if (there("ms0:/PSP/GAME/TILEFINCH/EBOOT.PBP")) strcpy(tilefinch, "ms0:/PSP/GAME/TILEFINCH/EBOOT.PBP"); else if (there("ef0:/PSP/GAME/TILEFINCH/EBOOT.PBP")) strcpy(tilefinch, "ef0:/PSP/GAME/TILEFINCH/EBOOT.PBP");
}
int web_ready(int own) { // 0 fine, 1 Wi-Fi switch off, 2 helper missing, 3 no custom firmware
	char p[300]; if (!have_cfw()) return 3; if (sceWlanGetSwitchState() <= 0) return 1;
	snprintf(p, sizeof p, "%sWEB.PBP", appDir); return own && !there(p) ? 2 : 0;
}
int web_go(const char *url) { // url 0: Tilefinch. Only returns if it could not start
	static char a[900]; char f[300]; int n; if (!url) { n = sprintf(a, "%s", tilefinch) + 1; return run_homebrew(tilefinch, a, n); }
	snprintf(f, sizeof f, "%sWEB.PBP", appDir); n = sprintf(a, "%s", f) + 1; n += sprintf(a + n, "%.290s", url) + 1; n += sprintf(a + n, "%s", selfPath) + 1; return run_homebrew(f, a, n);
}
