OBJS := epon_main.o
OBJS += bas_epon.o epon_telemetry.o epon_event.o
OBJS += optTrx_event.o

LIBS := -lrdd-client -lcjson -luv -luriparser
LIBS += -lm -pthread -leponctl -lsys_util -lbcm_util -lgen_util


all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON
CFLAGS += -Werror -Wfatal-errors

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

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
