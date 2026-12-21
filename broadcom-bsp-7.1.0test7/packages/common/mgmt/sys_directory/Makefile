EXE := sys_directory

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


install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/sys_directory.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S70sys_directory; ln -s ../init.d/sys_directory.sh S70sys_directory)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K29sys_directory; ln -s ../init.d/sys_directory.sh K29sys_directory)


# first build the exe, then install the startup scripts
install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/init.d/sys_directory.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S70sys_directory
	rm -f $(INSTALL_DIR)/etc/rc3.d/K29sys_directory
