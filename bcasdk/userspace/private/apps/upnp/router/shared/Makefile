CFLAGS	+= -I. -I$(SRCBASE)/include -I$(SRCBASE)/include/proto -Wall
#CFLAGS	+= -g -DDEBUG
CFLAGS	+= -s -Os
LDFLAGS += -L.

CFLAGS +=  $(CMS_COMPILE_FLAGS) -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/private/include -I$(BUILD_DIR)/userspace/private/include

OBJS = shutils.o linux_timer.o pcpiwf.o


all: $(OBJS)

$(OBJS): Makefile *.h $(SRCBASE)/include $(SRCBASE)/include/proto

.c.o:
	$(CC) -c $(CFLAGS) $<

clean:
	rm -f *.o

