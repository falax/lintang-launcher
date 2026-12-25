TARGET = homekey
OBJS = homekey.o
CFLAGS = -O2 -G0 -Wall -fno-builtin
BUILD_PRX = 1
PRX_EXPORTS = exports.exp
USE_KERNEL_LIBS = 1
USE_KERNEL_LIBC = 1
LIBS = -lpspctrl_driver
LDFLAGS = -nostartfiles
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
