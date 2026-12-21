COMPONENT := deviceinfo
COMPONENT_ORDER := 80
LIB := $(COMPONENT).so

#ARCH:=armhfp
SAVED := $(LIB)_$(ARCH).shipped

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
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/bin
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/acl/admin
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/defaults.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/usr/lib/amx/$(COMPONENT) $(LIB)
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/ $(mdir)/odl/*.odl
	install -p -m 755 -t $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)/defaults.d/ $(mdir)/odl/defaults.d/*.odl
	install -p -m 755 ../../scripts/$(COMPONENT).sh -D $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/usr/bin/amxrt $(BCM_FSINSTALL_DIR)/usr/bin/$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc3.d/S75$(COMPONENT)
	ln -sfr $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT) $(BCM_FSINSTALL_DIR)/etc/rc3.d/K28$(COMPONENT)

clean:
	rm -f ../../src/*.d ../../src/*.o $(LIB)
	rm -rf $(BCM_FSINSTALL_DIR)/usr/lib/amx/$(COMPONENT)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/amx/$(COMPONENT)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/init.d/$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S75$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/K28$(COMPONENT)
	rm -f $(BCM_FSINSTALL_DIR)/usr/bin/$(COMPONENT)
