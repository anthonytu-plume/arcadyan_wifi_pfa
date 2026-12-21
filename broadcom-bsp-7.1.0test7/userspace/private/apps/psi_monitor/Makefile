EXE     := psi_monitor
CTL_EXE := psi_ctl

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

# Check if psi_ctl source exists (only built for internal developer builds)
ifeq ($(wildcard $(mdir)/psi_ctl.c),)
BUILD_PSI_CTL := n
else
BUILD_PSI_CTL ?= y
endif

ifneq ($(filter y 1,$(BUILD_PSI_CTL)),)
EXES := $(EXE) $(CTL_EXE)
else
EXES := $(EXE)
endif

all: $(EXES)

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED)
	cat $< > $@

save_binaries:

delete_source:

endif

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXES)

clean:
	rm -f *.o *.d $(EXE) $(CTL_EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE) $(EXE_INSTALL_DIR)/$(CTL_EXE)
