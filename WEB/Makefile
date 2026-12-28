TARGET = web
OBJS = main.o ../src/imports.o
CFLAGS = -O2 -G0 -Wall -Wno-misleading-indentation
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpsphttp -lpspssl -lpsppower
BUILD_PRX = 1
PSP_FW_VERSION = 371
PSP_LARGE_MEMORY = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Lintang Web
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
