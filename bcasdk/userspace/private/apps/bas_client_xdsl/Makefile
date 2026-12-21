OBJS := \
	xdsl.o \
	xdsl_bobj.o \
	basic_path.o \
	xdsl_misc.o \
	xdsldrv.o \
	datafill_meta_field_names.o \
	basd_xdsl_json_datafill_meta.o \
	basd_xdsl_json_datafill_identification.o \
	basd_xdsl_json_datafill_lines.o \
	basd_xdsl_json_datafill_bondinggroup.o \
	xdsl_data.o \
	bas_client_xdsl_notif.o \
	bas_client_xdsl_service.o \
	bas_client_xdsl.o

LIBS := -lrdd-client -lcjson -luv -luriparser -lxdslctl -lsys_util -lgen_util -lbcm_util -lbcm_boardctl -lbcm_flashutil

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors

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
