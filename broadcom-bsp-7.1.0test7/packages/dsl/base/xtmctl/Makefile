EXE := xtmctl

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
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/xtm
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/dumpmem
	ln -sf $(EXE) $(EXE_INSTALL_DIR)/setmem


clean:
	rm -f *.d *.o $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
	rm -f $(EXE_INSTALL_DIR)/xtm
	rm -f $(EXE_INSTALL_DIR)/dumpmem
	rm -f $(EXE_INSTALL_DIR)/setmem

