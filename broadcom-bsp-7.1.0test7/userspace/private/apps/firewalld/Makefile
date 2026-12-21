EXE := firewalld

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
	install $(mdir)/scripts/firewalld.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S83firewalld; ln -s ../init.d/firewalld.sh S83firewalld)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K24firewalld; ln -s ../init.d/firewalld.sh K24firewalld)


install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/init.d/firewalld.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S83firewalld
	rm -f $(INSTALL_DIR)/etc/rc3.d/K24firewalld
