OBJS := openplat.o bas_openplat.o system_bdk.o
LIBS := -lrdd-client -lcjson -luv -luriparser

LIBS += -lcms_msg -lbcm_util -lsys_util -lcms_util -lgen_util $(CMS_COMMON_LIBS)
LIBS += -lbcm_zbus_intf -lbcm_dbus_intf
LIBS += -lgio-2.0 -lglib-2.0 -lpcre2-8 -lgmodule-2.0 -lgobject-2.0 -lgthread-2.0 -ldbus-1
LIBS += -lbeeputil

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors 
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/lib/glib-2.0/include \
          -I$(BCM_FSBUILD_DIR)/public/include/glib-2.0 \
          -I$(BCM_FSBUILD_DIR)/public/include/gio-unix-2.0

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
