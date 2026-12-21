EXE := eyescope

OBJS := eyescope.o

# libnl-genl-3 is required for generic netlink functions (genl_connect, genl_ctrl_resolve, genlmsg_attrdata, etc.)
LIBS := -leyescope -lnl-3 -lnl-genl-3 -pthread

# Add kernel driver headers for pon_drv_eyescope.h
CFLAGS += -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

all: $(EXE)

# Set VPATH so we can compile in a separate dir than source.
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

# Generate and use dependencies.
CFLAGS += -MD -Werror
-include $(OBJS:%.o=%.d)
