OBJS := openplat.o bas_openplat.o system.o
LIBS := -lrdd-client -lcjson -luv -luriparser

LIBS += -lcms_msg -lbcm_util -lsys_util -lcms_util -lgen_util $(CMS_COMMON_LIBS)
LIBS += -lbeeputil

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

$(EXE): $(OBJS)
#	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) -Wl,-rpath,$(CMS_LIB_RPATH) $(CMS_LIB_PATH) $(LIBS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) \
		  $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/bas_openplat_baseshell_openplat.sh $(INSTALL_DIR)/etc/
	install $(mdir)/scripts/bas_openplat_baseshell.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S86bas_openplat; ln -s ../init.d/bas_openplat_baseshell.sh S86bas_openplat)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K25bas_openplat; ln -s ../init.d/bas_openplat_baseshell.sh K25bas_openplat)

install: install_scripts

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

CFLAGS += -MD
-include $(OBJS:.o=.d)
