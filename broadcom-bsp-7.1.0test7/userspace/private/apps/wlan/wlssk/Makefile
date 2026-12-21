EXE := wlssk
 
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
 
 
install_scripts:
	@echo "wlssk scripts-install: wlssk.sh"
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/wlssk.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S81wlssk.sh ; ln -s ../init.d/wlssk.sh S81wlssk.sh)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K50wlssk.sh ; ln -s ../init.d/wlssk.sh K50wlssk.sh)

# Install procd-style init script for OpenWrt builds
install_scripts_openwrt:
	@echo "wlssk scripts-install: wlssk.init (OpenWrt procd)"
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install -m 755 $(mdir)/scripts/wlssk.init $(INSTALL_DIR)/etc/init.d/wlssk
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S75wlssk; ln -s ../init.d/wlssk S75wlssk)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K28wlssk; ln -s ../init.d/wlssk K28wlssk)

# Install procd-style init script for prplOS / SmartMesh builds. Starts after
# tr181-wifi (rc.d/S74) since wlssk depends on tr181-wifi's live datamodel.
install_scripts_smartmesh_prpl:
	@echo "wlssk scripts-install: wlssk.init (prplOS rc.d procd)"
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc.d
	install -m 755 $(mdir)/scripts/wlssk.init $(INSTALL_DIR)/etc/init.d/wlssk
	(cd $(INSTALL_DIR)/etc/rc.d; rm -f S75wlssk; ln -s ../init.d/wlssk S75wlssk)
	(cd $(INSTALL_DIR)/etc/rc.d; rm -f K28wlssk; ln -s ../init.d/wlssk K28wlssk)

ifneq ($(strip $(BUILD_BRCM_CMS))$(strip $(BUILD_BRCM_BDK)),)
install: install_exe
else # BASE_SHELL
ifneq ($(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
install: install_exe install_scripts_smartmesh_prpl
else ifeq ($(BUILD_BCMSMESH_OPENWRT),y)
install: install_exe install_scripts_openwrt
else
install: install_exe install_scripts
endif
endif

 
 
clean: 
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE) 
	rm -f $(INSTALL_DIR)/etc/init.d/wlssk.sh
	rm -f $(INSTALL_DIR)/etc/init.d/wlssk
	rm -f $(INSTALL_DIR)/etc/rc3.d/S81wlssk.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/K50wlssk.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S75wlssk
	rm -f $(INSTALL_DIR)/etc/rc3.d/K28wlssk
	rm -f $(INSTALL_DIR)/etc/rc.d/S75wlssk
	rm -f $(INSTALL_DIR)/etc/rc.d/K28wlssk

