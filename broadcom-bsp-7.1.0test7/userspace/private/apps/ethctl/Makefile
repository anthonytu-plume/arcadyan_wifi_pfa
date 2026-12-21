EXE := ethctl

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE)

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)
CFLAGS += -DCURDIR=\"$(CURDIR)\" -DUSER=\"$(USER)\" 
CFLAGS += -DBUILD_TAG=\"$(BRCM_VERSION).$(BRCM_RELEASE).$(BRCM_EXTRAVERSION)\"
CFLAGS += -DHOSTNAME=\"$(shell hostname)\" -DBUILD_PROFILE=\"$(PROFILE)\"

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc
-include $(mdir)/../../../../version.make

else

$(EXE): $(SAVED)
	cat $< > $@

endif

CFLAGS += -Wno-fatal-errors

install: all
	mkdir -p $(EXE_INSTALL_DIR)
	install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE)
	install -p -m 755 -t $(INSTALL_DIR)/bin ../phy_scripts.sh

clean:
	rm -f *.o *.d $(EXE)
	rm -f $(EXE_INSTALL_DIR)/$(EXE)
