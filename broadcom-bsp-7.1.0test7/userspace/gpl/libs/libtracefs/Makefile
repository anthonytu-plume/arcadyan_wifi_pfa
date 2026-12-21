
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

APP = libtracefs-1.8.1
APP_BASE = libtracefs


.PHONY: check_untar_patch_configure conditional_build check_versions

ifneq ($(strip $(BUILD_LIBTRACEFS)),)

conditional_build:
	@if [ ! -e $(APP) ]; then \
	    echo "Untarring original $(APP) source"; \
	    tar xkf $(APP).tar.gz 2> /dev/null || true; \
	    echo "Building $(APP) to $(INSTALL_DIR)/lib/gpl"; \
	fi; \
	if [ ! -e .patch_done ]; then \
	    echo "Apply $(APP_BASE).patch"; \
	    patch -b -s -p0 -d$(APP) < $(APP_BASE).patch; \
	    touch .patch_done; \
	fi; \
	export EXTRA_CFLAGS=-s\ -Os\ -Wno-strict-aliasing; \
	cd $(APP); \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig; \
	$(MAKE) ; \
	$(MAKE) prefix=$(PREFIX) pkgconfig_dir=$(PREFIX)/lib/pkgconfig install; \
	test -z $(INSTALL_DIR)/lib/gpl || mkdir -p $(INSTALL_DIR)/lib/gpl ;  \
	cp -af $(PREFIX)/lib/$(APP_BASE).so* $(INSTALL_DIR)/lib/gpl/. ;  \
	echo "Done building $(APP_BASE)"

else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	@if [ -e .patch_done ]; then \
		patch -b -s -p0 -R -d$(APP) < $(APP_BASE).patch; \
		rm .patch_done; \
	fi
	rm -f $(INSTALL_DIR)/lib/gpl/$(APP_BASE).so* ;
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

