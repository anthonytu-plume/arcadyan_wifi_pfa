EXE := tr69_md

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED)
	cat $< > $@

save_binaries:

delete_source:

endif


install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


# Note that TR69 component must start before sysmgmt because sysmgmt init may
# go on the Z-Bus to read params from the TR69 Distributed MDM.
install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/tr69_md.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S78tr69_md; ln -s ../init.d/tr69_md.sh S78tr69_md)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K22tr69_md; ln -s ../init.d/tr69_md.sh K22tr69_md)


# first build the exe, then install the startup scripts
install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/init.d/tr69_md.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S78tr69_md
	rm -f $(INSTALL_DIR)/etc/rc3.d/K22tr69_md
