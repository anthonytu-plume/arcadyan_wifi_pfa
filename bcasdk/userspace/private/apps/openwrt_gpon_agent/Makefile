EXE := openwrt_gpon_agent

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE)

# Set VPATH because we want to compile in a seperate dir than source.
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
	echo "install openwrt_gpon_agent script"
	install $(mdir)/scripts/openwrt_gpon_agent $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S91openwrt_gpon_agent; ln -s ../init.d/openwrt_gpon_agent S91openwrt_gpon_agent)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K22openwrt_gpon_agent; ln -s ../init.d/openwrt_gpon_agent K22openwrt_gpon_agent)


# first build the exe, then install the startup scripts
install: install_scripts


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/init.d/openwrt_gpon_agent
	rm -f $(INSTALL_DIR)/etc/rc.d/S91openwrt_gpon_agent
	rm -f $(INSTALL_DIR)/etc/rc.d/K22openwrt_gpon_agent
