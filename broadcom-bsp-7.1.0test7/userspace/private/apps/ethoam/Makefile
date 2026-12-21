ifeq ($(strip $(EXES)),)
EXES := ethoamd ethoamctl
endif
ifeq ($(strip $(PREFIX)),)
PREFIX := /usr/local
endif
ifeq ($(strip $(EXE_INSTALL_DIR)),)
EXE_INSTALL_DIR := $(PREFIX)/bin
endif

all: $(EXES)


# Set VPATH so we can compile in a separate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH = $(mdir):$(mdir)/src:$(mdir)/src/daemon:$(mdir)/src/cli


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

# Binary-only release: the shipped executables are copied verbatim.
$(EXES):
	cat $(mdir)/$@_$(PROFILE_ARCH_PREBUILT).shipped > $@

save_binaries:

delete_source:

endif

# first build the executables, then install the application
install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXES)

uninstall:
	for e in $(EXES); do rm -f $(EXE_INSTALL_DIR)/$$e; done

clean:
	rm -f *.o *.d $(EXES)
	-for e in $(EXES); do [ -n "$(BCM_FSBUILD_DIR)" ] && rm -f $(EXE_INSTALL_DIR)/$$e || true; done

.PHONY: all install uninstall clean save_binaries delete_source
