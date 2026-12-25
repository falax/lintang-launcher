// Tiny kernel module: the HOME (PS) button is only visible to kernel code, so this
// copies "HOME is held" into a flag that the launcher owns, once per frame.
#include <pspkernel.h>
#include <pspctrl.h>
PSP_MODULE_INFO("LintangHomeKey", PSP_MODULE_KERNEL | PSP_MODULE_SINGLE_START | PSP_MODULE_SINGLE_LOAD, 1, 0);
PSP_NO_CREATE_MAIN_THREAD();
static volatile u32 *flag; static volatile int run = 1; static SceUID th = -1;
static int worker(SceSize n, void *a) {
	SceCtrlData p;
	while (run) {
		if (sceCtrlPeekBufferPositive(&p, 1) > 0) *flag = 0x100 | ((p.Buttons & PSP_CTRL_HOME) ? 1 : 0);
		sceKernelDelayThread(16000);
	}
	return 0;
}
int module_start(SceSize n, void *a) {
	if (n < 4 || !a) return 1;
	u32 p = *(u32 *)a;
	if ((p & 3) || (p & 0x0FFFFFFF) < 0x08800000 || (p & 0x0FFFFFFF) >= 0x0C000000) return 1; // user memory only
	flag = (volatile u32 *)(p | 0x40000000);
	th = sceKernelCreateThread("lintang_home", worker, 0x18, 0x800, 0, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
	return 0;
}
int module_stop(SceSize n, void *a) { run = 0; if (th >= 0) { SceUInt t = 100000; sceKernelWaitThreadEnd(th, &t); } return 0; }
