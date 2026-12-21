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

APP_VER=1.3.0
APP_BIN= fscryptctl
APP = $(APP_BIN)-$(APP_VER)
APP_TAR = $(APP).tar.gz

.PHONY: conditional_build check_versions


ifneq ($(strip $(BRCM_BUILD_FSCRYPT)),)
conditional_build: $(APP_BIN)
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

# Depend on tar file
# Use $(APP_BIN)/configure to mark tar progress is completed
$(APP_BIN)/configure: $(APP_TAR)
	if [ ! -e $(APP_BIN) ]; then \
	    mkdir $(APP_BIN); cd $(APP_BIN); \
	    tar --strip-components=1 -xkf ../$(APP_TAR); \
	    cd ..; \
	    touch -c $(APP_BIN)/configure; \
	    echo "Applying patches to $(APP_BIN)"; \
	    if [ -f $(APP_BIN).patch ]; then \
	        patch -p0 < $(APP_BIN).patch; \
	    fi; \
	fi;
	@echo "$(APP) is untarred"

# Depend on $(APP_BIN)/configure so that tar progress should be done only once
$(APP_BIN)/Makefile: $(APP_BIN)/configure
	if [ -e $(APP_BIN) ]; then \
	    cd $(APP_BIN); \
	    # fscryptctl uses its own Makefile, no autotools configure \
	    touch Makefile; \
	    cd ..; \
	fi;
	@echo "$(APP) is configured"

# Depend on $(APP_BIN)/Makefile so that configure progress should be done only once
check_config: $(APP_BIN)/Makefile

# Depend on check_config so that make progress can continue where it is stopped before
$(APP_BIN): check_config
	$(MAKE) -C $(APP_BIN) CC="$(CC)" CFLAGS="$(BCM_LD_FLAGS)" LDFLAGS="$(BCM_LD_FLAGS)" ;
	install -m 755 $(APP_BIN)/$(APP_BIN)  $(INSTALL_DIR)/bin/$(APP_BIN)
	$(STRIP) $(INSTALL_DIR)/bin/$(APP_BIN)
	@echo "Done building $(APP)"
	

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(INSTALL_DIR)/bin/$(APP_BIN)
	rm -rf $(APP_BIN)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean

shell:
	bash -i
