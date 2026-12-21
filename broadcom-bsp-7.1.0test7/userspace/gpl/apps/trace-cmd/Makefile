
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

PREFIX = $(BCM_FSBUILD_DIR)/gpl

include $(BUILD_DIR)/make.common

APP = trace-cmd-v3.3

clean:
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	rm -rf $(APP)

#.PHONY: check_untar_patch_configure conditional_build


check_untar_patch_configure: sanity_check
	@if [ ! -e $(APP) ]; then \
		echo "Untarring original $(APP) source"; \
		(tar xkf $(APP).tar.gz 2> /dev/null); \
		echo "Applying patches to $(APP)";  \
		patch -p1 -b -s -d$(APP) < $(APP).patch; \
	fi;
	
ifneq ($(strip $(BUILD_TRACE_CMD)),)

conditional_build: check_untar_patch_configure
	cd $(APP); \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig; \
	export CFLAGS=-s\ -Os\ -Wno-strict-aliasing; \
	$(MAKE) trace-cmd; \
	$(INSTALL) -m 755 tracecmd/trace-cmd  $(INSTALL_DIR)/bin/trace-cmd; \
	echo "Done building $(APP)"
else
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif
