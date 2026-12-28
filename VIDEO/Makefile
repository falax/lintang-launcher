TARGET = video
OBJS = main.o codec.o imports.o data.o ../src/mp4.o ../src/gfx.o
CFLAGS = -O2 -G0 -Wall -Wno-misleading-indentation -ffast-math -fno-strict-aliasing
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspaudio -lpspaudiocodec -lpsppower -lm
BUILD_PRX = 1
PSP_FW_VERSION = 371
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Lintang Video
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
