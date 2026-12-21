EXE := openplat_md
EXE2 := openplat_helper
EXE3 := openplat_oom

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped
SAVED2 := $(EXE2)_$(PROFILE_ARCH_PREBUILT).shipped
SAVED3 := $(EXE3)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE) $(EXE2) $(EXE3)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED) $(EXE2) $(EXE3)
	cat $< > $@

$(EXE2): $(SAVED2)
	cat $< > $@

$(EXE3): $(SAVED3)
	cat $< > $@

save_binaries:

delete_source:

endif

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE) $(EXE2) $(EXE3)


install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
ifneq ($(strip $(BUILD_GENCFG_TOOLS)),)
	install $(mdir)/scripts/openplat_md_baseshell.sh $(INSTALL_DIR)/etc/init.d/openplat_md.sh
else
	install $(mdir)/scripts/openplat_md.sh $(INSTALL_DIR)/etc/init.d
endif
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S84openplat_md; ln -s ../init.d/openplat_md.sh S84openplat_md)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K23openplat_md; ln -s ../init.d/openplat_md.sh K23openplat_md)


install: install_scripts


clean:
	rm -f *.o *.d $(EXE) $(EXE2) $(EXE3)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE2)
	rm -f $(EXE_INSTALL_DIR)/$(EXE3)
