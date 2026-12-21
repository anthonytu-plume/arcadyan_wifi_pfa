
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

APP = flex-2.6.4
APP_BASE = libfl

.PHONY: check_untar_patch_configure conditional_build check_versions


ifneq ($(strip $(BUILD_FLEX)),)

conditional_build:
	@if [ ! -e $(APP)/config.log ]; then \
	    echo "Untarring original $(APP) source"; \
	    tar zxf $(APP).tar.gz 2> /dev/null || true; \
	    patch -p1 -b -s -d$(APP) < disable_unnecessary_subdirs.patch; \
	    echo "Building $(APP) to $(INSTALL_DIR)/lib/gpl"; \
	    cd $(APP); \
	    export PKG_CONFIG_LIBDIR=$(PREFIX)/lib; \
	    export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    export ac_cv_func_malloc_0_nonnull=yes; \
	    export ac_cv_func_realloc_0_nonnull=yes; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) \
	    --enable-silent-rules \
	    --disable-bootstrap \
	    CFLAGS=-s\ -Os\ -Wno-strict-aliasing || exit 1; \
	else \
	    cd $(APP); \
	fi; \
	$(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool"; \
	$(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/$(APP)/libtool" install; \
	test -z $(INSTALL_DIR)/lib/gpl || mkdir -p $(INSTALL_DIR)/lib/gpl ;  \
	cp -af $(PREFIX)/lib/$(APP_BASE).so* $(INSTALL_DIR)/lib/gpl/. ;  \
	echo "Done building $(APP_BASE)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

clean:
	rm -f $(INSTALL_DIR)/lib/gpl/$(APP_BASE).so*
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



