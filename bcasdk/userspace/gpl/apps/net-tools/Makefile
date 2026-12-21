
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

APP := net-tools-2.10

.PHONY: conditional_build

$(APP)/.buildtarg_untar: $(APP).tar.gz
	@echo "Untarring original $(APP) source";
	tar zxvf $(APP).tar.gz 2> /dev/null || true;
	$(Q)touch $@

$(APP)/.buildtarg_patch: $(APP)/.buildtarg_untar $(wildcard $(APP).patch) 
	if [ -e $(APP).patch ]; then \
	    echo "Applying patches to $(APP)"; \
	    patch -p1 -b -s -f -d$(APP) < $(APP).patch; \
	    if [ $$? -ne 0 ]; then \
	         exit 1; \
	    fi; \
	else \
	    echo "No patch file for $(APP), not patching"; \
	fi
	touch $@

$(APP)/.buildtarg_configure: $(APP)/.buildtarg_patch
	@echo "Running configure on $(APP)";
	@echo "building to $(INSTALL_DIR)";
	touch $@

ifneq ($(strip $(BUILD_NETTOOLS)),)
conditional_build: $(APP)/.buildtarg_configure
	cd $(APP); $(MAKE)
	mkdir -p $(INSTALL_DIR)/usr/bin; install -m 755 $(APP)/netstat $(INSTALL_DIR)/usr/bin

else
conditional_build:
	@echo "skipping $(APP) (not configured)"

endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -rf $(APP)
	rm -f $(INSTALL_DIR)/usr/bin/netstat

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

