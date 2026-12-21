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

install_exe: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)


# bbcd_lcm is launched by script only for LCM case.
ifneq ($(strip $(BUILD_LCM)),)
install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/$(EXE).sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S85bbcd; ln -s ../init.d/$(EXE).sh S85bbcd)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K24bbcd; ln -s ../init.d/$(EXE).sh K24bbcd)
else
install_scripts: install_exe
endif


install: install_scripts

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
