COMPONENT := tr181-wifi
ifneq ($(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
# Earlier than the default order: wlssk --> tr181-wifi --> netmodel must start
# in that sequence on prplOS/SmartMesh.
COMPONENT_ORDER := 74
else
COMPONENT_ORDER := 80
endif
LIB := $(COMPONENT).so

#ARCH:=armhfp
SAVED := $(LIB)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(LIB)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(LIB): $(SAVED)
	cat $< > $@

save_binaries:

delete_source:

endif

install: all
	@echo $(LIB_INSTALL_DIR)
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/lib/amx/$(COMPONENT)
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/acl/admin
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/defaults.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc.d
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/usr/lib/amx/$(COMPONENT) $(LIB)
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/ $(mdir)/odl/*.odl
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/defaults.d/ $(mdir)/odl/defaults.d/*.odl
ifneq ($(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
	install -p -m 755 $(mdir)/odl/prplos/tr181-wifi.odl $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/tr181-wifi.odl
endif
	install -p -m 755 $(mdir)/scripts/$(COMPONENT).sh -D $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/usr/bin/amxrt $(BCM_FSINSTALL_DIR)/usr/bin/$(COMPONENT)
ifneq ($(strip $(BUILD_SMARTMESH_FOR_PRPL)),)
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc.d/S$(COMPONENT_ORDER)$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc.d/K28$(COMPONENT)
else
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc3.d/S75$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc3.d/K28$(COMPONENT)
endif

clean:
	rm -f $(mdir)/src/*.d $(mdir)/src/*.o $(LIB)
	rm -rf $(BCM_FSINSTALL_DIR)/usr/lib/amx/$(COMPONENT)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc.d/S$(COMPONENT_ORDER)$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc.d/K28$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S75$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/K28$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/usr/bin/$(COMPONENT)
