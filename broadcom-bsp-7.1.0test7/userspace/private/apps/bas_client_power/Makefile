
# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

OBJS := power_main.o power_telemetry.o power_event.o bas_power.o bas_cpu.o bas_network.o power_vendor.o

ifneq ($(strip $(BRCM_DRIVER_WIRELESS)),)
OBJS += bas_wifi.o

# RDK_BUILD missing BRCM_WLAN flag
ifneq ($(strip $(RDK_BUILD)),)
CFLAGS += -DBRCM_WLAN
endif

endif

LIBS := -lrdd-client -lcjson -luv -luriparser
LIBS += -lm -pthread -lsys_util -lbcm_util -lgen_util

CFLAGS += -DEXTERNAL_CJSON
CFLAGS += -Werror -Wfatal-errors


all: $(EXE)

$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

CFLAGS += -MD
-include $(OBJS:.o=.d)
