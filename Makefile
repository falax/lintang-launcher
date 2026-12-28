TARGET = lintang
OBJS = src/main.o src/gfx.o src/snd.o src/games.o src/media.o src/player.o src/web.o src/video.o src/mp4.o src/data.o src/imports.o
CFLAGS = -O2 -G0 -Wall -Wno-misleading-indentation -ffast-math -fno-strict-aliasing
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspaudio -lpsppower -lpspumd -lpsprtc -ljpeg -lpspwlan -lm
BUILD_PRX = 1
PSP_FW_VERSION = 371
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Lintang Launcher
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
