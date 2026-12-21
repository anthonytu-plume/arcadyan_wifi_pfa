EXE := xdslctl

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


install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/adslctl
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/adsl
ifneq ($(strip $(BRCM_PHY_BONDING)),)
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/xdslctl0
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/xdslctl1
endif


clean:
	rm -f *.d *.o $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(EXE_INSTALL_DIR)/adslctl
	rm -f $(EXE_INSTALL_DIR)/adsl
	rm -f $(EXE_INSTALL_DIR)/xdslctl0
	rm -f $(EXE_INSTALL_DIR)/xdslctl1
