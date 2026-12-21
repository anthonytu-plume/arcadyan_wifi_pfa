EXE := bbcd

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


# bbcd is launched by script only for Openplat case.
# bbcd is launched by smd in BEEP
ifneq ($(strip $(BUILD_OPEN_PLATFORM)),)
install_scripts: install_exe
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install $(mdir)/scripts/bbcd.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S78bbcd; ln -s ../init.d/bbcd.sh S78bbcd)
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f K23bbcd; ln -s ../init.d/bbcd.sh K23bbcd)
else
install_scripts: install_exe
endif


install: install_scripts

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)

