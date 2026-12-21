

all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

APP := wireguard-tools
VERSION := 1.0.20210914
COMMIT := 13f4ac4cb7
APPDIR := $(APP)-$(VERSION)
APPTGT := wg

.PHONY: conditional_build $(APPTGT)

ifeq ($(strip $(BRCM_BUILD_WIREGUARD)),y)
conditional_build: $(APPTGT)

$(APPDIR)/.untar_and_patched: $(APPDIR).tar.xz
	rm -rf $(APPDIR)
	tar -xf $(APPDIR).tar.xz
	@echo "Applying patches to $(APPDIR)"
	patch -p1 -b -s -d$(APPDIR) < $(APPDIR)_$(COMMIT).patch
	touch $@
	@echo "$(APPDIR) is untarred and patched"

$(APPTGT): $(APPDIR)/.untar_and_patched
	$(MAKE) -C $(APPDIR)/src $@
	@install -v -d $(INSTALL_DIR)/bin
	@install -v -m 0755 $(APPDIR)/src/$@ $(INSTALL_DIR)/bin/$@
	@echo "$@ is built and installed"

else
conditional_build: sanity_check
	@echo "skipping $(APPDIR) (not configured)"
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -rf $(APPDIR)
	rm -f $(INSTALL_DIR)/bin/$(APPTGT)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean
