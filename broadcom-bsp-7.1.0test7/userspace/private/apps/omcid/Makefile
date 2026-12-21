EXE := omcid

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

endif


ifneq ($(strip $(BUILD_BRCM_CMS)),)
CMS_SETTINGS_INSTALL := omci_eid_file_install
CMS_SETTINGS_CLEAN := omci_eid_file_clean
else
CMS_SETTINGS_INSTALL :=
CMS_SETTINGS_CLEAN :=
endif


omci_eid_file_install:
	@echo "running omci_eid_file_install for $(EID_FILE)"
	@mkdir -p $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d
	@if [ -e $(mdir)/scripts/$(EID_FILE).custom ]; then \
		echo installing $(EID_FILE).custom to $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d/$(EID_FILE); \
		install -m 644 scripts/$(EID_FILE).custom $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d/$(EID_FILE); \
	else \
	  echo installing $(EID_FILE) to $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d/; \
	  install -m 644 $(mdir)/scripts/$(EID_FILE) $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d; \
	fi


omci_eid_file_clean:
	rm -f $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d/$(EID_FILE)


install: all $(CMS_SETTINGS_INSTALL)
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


clean: $(CMS_SETTINGS_CLEAN)
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
