OBJS := bas_rg.o system.o database.o telemetry.o

LIBS := -lrdd-client -lcjson -luv -luriparser

LIBS += -lcms_msg -lbcm_util -lsys_util -lcms_util -lgen_util $(CMS_COMMON_LIBS)
LIBS += -lsqlite3

all: $(EXE)

CFLAGS += -DEXTERNAL_CJSON -Werror -Wfatal-errors

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

$(EXE): $(OBJS)
	$(CC) $(BCM_LD_FLAGS) -o $@ $(OBJS) \
          $(BCM_RPATH_LINK_OPTION) $(BCM_LIB_PATH) $(LIBS)

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)

install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/$(EXE)_baseshell_openplat.sh $(INSTALL_DIR)/etc/
	install $(mdir)/scripts/$(EXE)_baseshell.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S88bas_rg; ln -s ../init.d/$(EXE)_baseshell.sh S88bas_rg)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K27bas_rg; ln -s ../init.d/$(EXE)_baseshell.sh K27bas_rg)

install: install_scripts

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

CFLAGS += -MD
-include $(OBJS:.o=.d)
