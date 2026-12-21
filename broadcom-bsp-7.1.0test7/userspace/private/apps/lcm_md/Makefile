EXE := lcm_md
EXE2 := lcm_oom

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped
SAVED2 := $(EXE2)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE) $(EXE2)


# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED) $(EXE2)
	cat $< > $@

$(EXE2): $(SAVED2) $(EXE2)
	cat $< > $@

save_binaries:

delete_source:

endif

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE) $(EXE2)


install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
ifneq ($(strip $(BUILD_GENCFG_TOOLS)),)
	install $(mdir)/scripts/lcm_md_baseshell.sh $(INSTALL_DIR)/etc/init.d/lcm_md.sh
else
	install $(mdir)/scripts/lcm_md.sh $(INSTALL_DIR)/etc/init.d
endif
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S84lcm_md; ln -s ../init.d/lcm_md.sh S84lcm_md)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K23lcm_md; ln -s ../init.d/lcm_md.sh K23lcm_md)


install: install_scripts


clean:
	rm -f *.o *.d $(EXE) $(EXE2)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE2)
