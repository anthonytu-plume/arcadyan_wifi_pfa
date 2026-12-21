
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

APP = libnetfilter_conntrack-1.1.1
APP_BASE = libnetfilter_conntrack

.PHONY: check_untar_patch_configure conditional_build check_versions


ifneq ($(strip $(BUILD_LIBNETFILTER_CONNTRACK)),)

conditional_build:
	@if [ ! -e $(APP)/config.log ]; then \
	    echo "Untarring original $(APP) source"; \
	    tar xvf $(APP).tar.xz 2> /dev/null || true; \
	    echo "Building $(APP) to $(INSTALL_DIR)/lib/gpl"; \
	    patch -p1 -b -s -d$(APP) < remove_rpath.patch; \
	    if [ -z $(BRCM_GLIBC) ]; then \
	        patch -p1 -b -s -d$(APP) < musl.patch; \
	    fi; \
	    cd $(APP); \
	    export PKG_CONFIG_LIBDIR=$(PREFIX)/lib; \
	    export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) \
	    --enable-silent-rules \
	    CFLAGS=-s\ -Os\ -Wno-strict-aliasing || exit 1; \
	else \
	    cd $(APP); \
	fi; \
	$(MAKE); \
	$(MAKE) install; \
	test -z $(INSTALL_DIR)/lib/gpl || mkdir -p $(INSTALL_DIR)/lib/gpl ;  \
	cp -af $(PREFIX)/lib/$(APP_BASE).so* $(INSTALL_DIR)/lib/gpl/. ;  \
	echo "Done building $(APP_BASE)"
else ifneq ($(strip $(BCM_COND_HAVE_LIBNETFILTER_CONNTRACK)),)
conditional_build:
	@echo "$(APP_BASE) will be provided externally (not built by BDK build system)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(INSTALL_DIR)/lib/gpl/$(APP_BASE).so* ;
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



