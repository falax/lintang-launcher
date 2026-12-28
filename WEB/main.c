// Lintang's web helper. Sony's browser needs far more memory than the launcher can spare, so it gets a small
// program of its own: go online, show the browser, then return to the launcher that started it.
// argv: [0] this file, [1] address to open, [2] launcher to go back to
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <psputility.h>
#include <psputility_htmlviewer.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_resolver.h>
#include <pspnet_apctl.h>
#include <psphttp.h>
#include <pspssl.h>
#include <psppower.h>
#include <psploadexec_kernel.h>
#include <stdio.h>
#include <string.h>
PSP_MODULE_INFO("LintangWeb", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(256);
int sctrlKernelLoadExecVSHWithApitype(int apitype, const char *file, struct SceKernelLoadExecVSHParam *param);

static unsigned int __attribute__((aligned(16))) list[8192];
static char back[256] = "ms0:/PSP/GAME/LINTANG/EBOOT.PBP", url[300] = "http://www.trexfind.com/", why[64] = "ok"; static int up; // how much of the network was started
static const int MOD[] = {PSP_NET_MODULE_COMMON, PSP_NET_MODULE_INET, PSP_NET_MODULE_PARSEURI, PSP_NET_MODULE_PARSEHTTP, PSP_NET_MODULE_HTTP, PSP_NET_MODULE_SSL};

static void frame(int busy) {
	static int f; int i; f++;
	sceGuStart(GU_DIRECT, list); sceGuClearColor(0xFF000000); sceGuClear(GU_COLOR_BUFFER_BIT);
	if (busy) for (i = 0; i < 3; i++) { // three quiet dots while things start up
		struct { u32 c; short x, y, z; } *v = sceGuGetMemory(2 * 12); int p = (f * 6 - i * 40) & 255, l = 60 + (p < 128 ? p : 255 - p);
		v[0].c = v[1].c = 0xFF000000 | l | l << 8 | l << 16; v[0].x = 226 + i * 12; v[0].y = 134; v[1].x = 230 + i * 12; v[1].y = 138; v[0].z = v[1].z = 0;
		sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
	}
	sceGuFinish(); sceGuSync(0, 0);
}
static void flip(void) { sceDisplayWaitVblankStart(); sceGuSwapBuffers(); }
static int fail(const char *what, int code) { snprintf(why, sizeof why, "%s %08X", what, code); return 0; }
static int online(void) {
	int i, r;
	for (i = 0; i < 6; i++) { r = sceUtilityLoadNetModule(MOD[i]); if (r < 0 && i < 2) return fail(i ? "module inet" : "module net", r); frame(1); flip(); }
	if ((r = sceNetInit(0x20000, 0x2A, 0, 0x2A, 0)) < 0) return fail("net", r);
	up = 1; if ((r = sceNetInetInit()) < 0) return fail("inet", r);
	up = 2; if ((r = sceNetResolverInit()) < 0) return fail("resolver", r);
	up = 3; if ((r = sceNetApctlInit(0x1800, 0x30)) < 0) return fail("apctl", r);
	up = 4; // secure pages are a bonus: without them plain pages still open
	if (sceSslInit(0x28000) >= 0) up = 5;
	if (sceHttpInit(0x25800) >= 0) { if (up == 5 && sceHttpsInit(0, 0, 0, 0) >= 0) { up = 7; sceHttpsLoadDefaultCert(0, 0); } else up = up == 5 ? 6 : 8; sceHttpLoadSystemCookie(); }
	return 1;
}
static void offline(void) {
	int i; if (up >= 6) { sceHttpSaveSystemCookie(); if (up == 7) sceHttpsEnd(); sceHttpEnd(); } if (up >= 5 && up != 8) sceSslEnd();
	if (up >= 4) sceNetApctlTerm(); if (up >= 3) sceNetResolverTerm(); if (up >= 2) sceNetInetTerm(); if (up >= 1) sceNetTerm();
	for (i = 5; i >= 0; i--) sceUtilityUnloadNetModule(MOD[i]);
}
static void browse(void) {
	static pspUtilityHtmlViewerParam p; int pool = (int)sceKernelMaxFreeMemSize() - 0x480000 - 0x100000, r = -1, s, shown = 0, waited = 0; SceUID m; // the system takes about 4 MB on top of the pool
	if (pool > 20 * 1024 * 1024) pool = 20 * 1024 * 1024;
	sceIoMkdir("ms0:/PICTURE", 0777);
	for (; pool >= 4 * 1024 * 1024; pool -= 1024 * 1024) { // big pages like memory, but starting matters more
		pool &= ~0xFFF; if ((m = sceKernelAllocPartitionMemory(PSP_MEMORY_PARTITION_USER, "browser", PSP_SMEM_Low, pool, 0)) < 0) { r = m; continue; }
		memset(&p, 0, sizeof p); p.base.size = sizeof p; sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &p.base.language); sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_BUTTON_SWAP, &p.base.buttonSwap);
		p.base.graphicsThread = 17; p.base.accessThread = 19; p.base.fontThread = 18; p.base.soundThread = 16;
		p.memaddr = sceKernelGetBlockHeadAddr(m); p.memsize = pool; p.initialurl = url; p.homeurl = url; p.numtabs = 1; p.cookiemode = PSP_UTILITY_HTMLVIEWER_COOKIEMODE_DEFAULT; p.textsize = PSP_UTILITY_HTMLVIEWER_TEXTSIZE_NORMAL;
		p.displaymode = PSP_UTILITY_HTMLVIEWER_DISPLAYMODE_SMART_FIT; p.options = PSP_UTILITY_HTMLVIEWER_DISABLE_STARTUP_LIMITS; p.interfacemode = PSP_UTILITY_HTMLVIEWER_INTERFACEMODE_FULL; p.connectmode = PSP_UTILITY_HTMLVIEWER_CONNECTMODE_MANUAL_ONCE; p.dldirname = "/PICTURE";
		if ((r = sceUtilityHtmlViewerInitStart(&p)) >= 0) break;
		sceKernelFreePartitionMemory(m);
	}
	if (r < 0) { fail("browser", r); return; }
	for (;;) {
		s = sceUtilityHtmlViewerGetStatus(); frame(s != PSP_UTILITY_DIALOG_VISIBLE);
		if (s == PSP_UTILITY_DIALOG_VISIBLE) { shown = 1; sceUtilityHtmlViewerUpdate(1); } else if (s == PSP_UTILITY_DIALOG_QUIT) sceUtilityHtmlViewerShutdownStart(); else if (s < 0) { fail("status", s); break; }
		else if (s == PSP_UTILITY_DIALOG_NONE && (shown || ++waited > 300)) { if (!shown) fail("result", p.base.result); break; }
		scePowerTick(0); flip();
	}
}
static void home(void) { // back to Lintang, telling it how things went
	struct SceKernelLoadExecVSHParam p; static char a[400]; int n = 0; n += snprintf(a, 256, "%s", back) + 1; n += sprintf(a + n, "web") + 1; n += sprintf(a + n, "%s", why) + 1;
	memset(&p, 0, sizeof p); p.size = sizeof p; p.args = n; p.argp = a; p.key = "game"; sctrlKernelLoadExecVSHWithApitype(strncmp(back, "ef0", 3) ? 0x141 : 0x152, back, &p); sceKernelExitGame();
}
static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize n, void *a) { sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, 0)); sceKernelSleepThreadCB(); return 0; }
int main(int argc, char **argv) {
	SceUID t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, PSP_THREAD_ATTR_USER, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
	if (argc > 1) snprintf(url, sizeof url, "%s", argv[1]); if (argc > 2) snprintf(back, sizeof back, "%s", argv[2]);
	scePowerSetClockFrequency(333, 333, 166);
	sceGuInit(); sceGuStart(GU_DIRECT, list); sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512); sceGuDispBuffer(480, 272, (void *)0x88000, 512); sceGuDepthBuffer((void *)0x110000, 512);
	sceGuOffset(2048 - 240, 2048 - 136); sceGuViewport(2048, 2048, 480, 272); sceGuDepthRange(0xC350, 0x2710); sceGuScissor(0, 0, 480, 272); sceGuEnable(GU_SCISSOR_TEST); sceGuDisable(GU_DEPTH_TEST);
	sceGuFinish(); sceGuSync(0, 0); sceDisplayWaitVblankStart(); sceGuDisplay(GU_TRUE); frame(1); flip();
	if (online()) browse();
	offline(); home(); return 0;
}
