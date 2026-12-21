
ifndef DEBUG
#export DEBUG=1
endif

VPATH.h=.:..:$(SRCBASE)/include:$(SRCBASE)/router/shared

vpath %.c .:..:$(SRCBASE)/router/shared
vpath %.h $(VPATH.h)


ifeq ($(DEBUG),1)
CFLAGS += -g -DDEBUG -UNDEBUG -DBCMDBG
else
CFLAGS += -s -Os -DNDEBUG
endif
CFLAGS += -I$(subst :, -I,$(VPATH.h)) 
CFLAGS += -I$(SRCBASE)/include/proto
CFLAGS += -Wall -Wunused 
CFLAGS +=  $(CMS_COMPILE_FLAGS) -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/private/include -I$(BUILD_DIR)/userspace/private/include
CFLAGS +=  -I$(BCM_FSBUILD_DIR)/shared/opensource/include/$(BRCM_BOARD) -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

#CFLAGS += --trace-includes

SOURCES = linux_main.c linux_net.c linux_igd.c \
		  igd.c dev2.c igd_desc.c wancommon.c wanppp.c wanipc.c layer3.c wandsllinkconfig.c

SOURCES.OBJ := $(SOURCES)
SOURCES.OBJ := $(patsubst %.c,%.o,$(SOURCES.OBJ))

all : $(SOURCES.OBJ)

$(SOURCES.OBJ): Makefile ../*.h $(SRCBASE)/include $(SRCBASE)/include/proto 

.c.o: $(SOURCES.OBJ)
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o

