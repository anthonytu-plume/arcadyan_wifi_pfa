ifndef DEBUG
#export DEBUG=1
endif

SIZE = $(CROSS_COMPILE)size
RANLIB = $(CROSS_COMPILE)ranlib

VPATH.h=.:..:$(SRCBASE)/include:$(SRCBASE)/router/shared

vpath %.c .:..:$(SRCBASE)/router/shared
vpath %.h $(VPATH.h)

ifeq ($(DEBUG),1)
CFLAGS += -g -DDEBUG -UNDEBUG -DBCMDBG
else
CFLAGS += -s -Os -DNDEBUG
endif
CFLAGS += -I$(subst :, -I,$(VPATH.h))
CFLAGS += -Wall -Wunused 
#CFLAGS += --trace-includes
CFLAGS +=  $(CMS_COMPILE_FLAGS) -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/private/include -I$(BUILD_DIR)/userspace/private/include

SOURCES = linux_osl.c upnp.c ssdp.c http.c gena.c soap.c service.c device.c uio.c

SOURCES.OBJ := $(SOURCES)
SOURCES.OBJ := $(patsubst %.c,%.o,$(SOURCES.OBJ))

vpath %.c .:..:
vpath %.h .:..:$(SRCBASE)/include

TARGET = libupnp.a
LIBS = 

all : $(TARGET)


$(SOURCES.OBJ): Makefile $(SRCBASE)/include $(SRCBASE)/include/proto 

$(TARGET) : $(SOURCES.OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ -c $<
	$(AR) -rcs $(TARGET) $(SOURCES.OBJ) 
	$(RANLIB) $(TARGET)
	$(SIZE)  $(TARGET)

clean: 
	rm -f *.o *.a



timertest: $(OBJDIR)/linux_timer.o $(OBJDIR)/timertest.o
	$(CC) $(OBJDIR)/linux_timer.o $(OBJDIR)/timertest.o -o timertest
