EXE_SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped
LIB_BAS_CLIENT_SAVED := $(LIB_BAS_CLIENT)_$(PROFILE_ARCH_PREBUILT).shipped
LIB_SENTINEL_SAVED := $(LIB_SENTINEL)_$(PROFILE_ARCH_PREBUILT).shipped
RG_CLIENT_SAVED := $(RG_CLIENT)_$(PROFILE_ARCH_PREBUILT).shipped
WIFI_CLIENT_SAVED := $(WIFI_CLIENT)_$(PROFILE_ARCH_PREBUILT).shipped
WIFI_HAL_SAVED := $(WIFI_HAL)_$(PROFILE_ARCH_PREBUILT).shipped

HEARDER_SAVED := include_saved

export EXE_SAVED LIB_BAS_CLIENT_SAVED LIB_SENTINEL_SAVED RG_CLIENT_SAVED WIFI_CLIENT_SAVED WIFI_HAL_SAVED HEARDER_SAVED


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

all: $(EXE) $(LIB_BAS_CLIENT) $(LIB_SENTINEL) $(RG_CLIENT) $(WIFI_CLIENT) $(WIFI_HAL)

$(EXE): $(EXE_SAVED) $(LIB_BAS_CLIENT) $(LIB_SENTINEL) $(RG_CLIENT)
	cat $< > $@

$(LIB_BAS_CLIENT): $(LIB_BAS_CLIENT_SAVED)
	cat $< > $@

$(LIB_SENTINEL): $(LIB_SENTINEL_SAVED)
	cat $< > $@

$(RG_CLIENT): $(RG_CLIENT_SAVED)
	cat $< > $@

$(WIFI_CLIENT): $(WIFI_CLIENT_SAVED)
	cat $< > $@

$(WIFI_HAL): $(WIFI_HAL_SAVED)
	cat $< > $@

clean:
	rm -f $(EXE) $(LIB_BAS_CLIENT) $(LIB_SENTINEL) $(RG_CLIENT) $(WIFI_CLIENT) $(WIFI_HAL)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(RG_CLIENT)
	rm -f $(EXE_INSTALL_DIR)/$(WIFI_CLIENT)
	rm -f $(EXE_INSTALL_DIR)/$(WIFI_HAL)
	rm -f $(LIB_PRIVATE_DIR)/$(LIB_BAS_CLIENT)
	rm -f $(LIB_PRIVATE_DIR)/$(LIB_SENTINEL)

save_binaries:

delete_source:

install_wifi:

install_scripts:
ifneq ($(strip $(BUILD_OPEN_PLATFORM)),)
ifneq ($(strip $(BUILD_GENCFG_TOOLS)),)
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/basd_baseshell.sh $(INSTALL_DIR)/etc/init.d/
	install $(mdir)/scripts/rgclient_baseshell_openplat.sh $(INSTALL_DIR)/etc/
	install $(mdir)/scripts/bas_baseshell_openplat.sh $(INSTALL_DIR)/etc/
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S85basd.sh; ln -s ../init.d/basd_baseshell.sh S85basd.sh)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K24basd.sh; ln -s ../init.d/basd_baseshell.sh K24basd.sh)
endif
endif

install_exe: all install_scripts
	mkdir -p $(EXE_INSTALL_DIR)
	mkdir -p $(LIB_PRIVATE_DIR)
	mkdir -p $(HEADER_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(RG_CLIENT)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(WIFI_CLIENT)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(WIFI_HAL)
	install -p -m 755 -t $(LIB_PRIVATE_DIR) $(LIB_BAS_CLIENT)
	install -p -m 755 -t $(LIB_PRIVATE_DIR) $(LIB_SENTINEL)
	cp $(HEARDER_SAVED)/*.h $(HEADER_INSTALL_DIR)

install: install_exe

endif
