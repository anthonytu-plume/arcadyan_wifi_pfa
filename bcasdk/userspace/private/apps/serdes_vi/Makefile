EXE   := serdes_vi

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

ifeq ($(filter-out 6813 6837 68880,${BRCM_CHIP}),)
SERDES = d6s
endif

ifeq ($(filter-out 68375 68565 68565B0,${BRCM_CHIP}),)
SERDES = merlin_wan
endif

ifeq ($(filter-out 68850,${BRCM_CHIP}),)
SERDES = aether
endif

VI_SCRIPTS_CHIP := $(BRCM_CHIP)
ifeq ($(strip ${BRCM_CHIP}),68565B0)
VI_SCRIPTS_CHIP := 68565
endif

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)
	mkdir -p $(INSTALL_DIR)/etc/vi_jobs
	mkdir -p $(INSTALL_DIR)/etc/vi_scripts
	install -m 444 $(mdir)/vi_jobs/$(SERDES)/*.job $(INSTALL_DIR)/etc/vi_jobs
	install -m 444 $(mdir)/vi_scripts/$(VI_SCRIPTS_CHIP)/*.vi $(INSTALL_DIR)/etc/vi_scripts
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/serdes_vi.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S44serdes_vi; ln -s ../init.d/serdes_vi.sh S44serdes_vi)


clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(INSTALL_DIR)/etc/init.d/serdes_vi.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S44serdes_vi
	rm -f $(INSTALL_DIR)/etc/vi_jobs/*.job
	rm -f $(INSTALL_DIR)/etc/vi_scripts/*.vi
