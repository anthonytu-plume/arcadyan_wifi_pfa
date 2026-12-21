OBJS := bas_tr143.o telemetry.o service.o system_bdk.o

LIBS := -lrdd-client -lcjson -luv -luriparser
LIBS += $(MDM_CORE_LIBS) -lmdm_cbk_sysmgmt -lmdm_cli -lcms_msg $(CMS_COMMON_LIBS) 

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) \
          $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

CFLAGS += -MD
-include $(OBJS:.o=.d)
