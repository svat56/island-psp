TARGET = island
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -std=gnu99
LIBS = -lpspdisplay -lpspge -lpspctrl
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Island Treasure
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
