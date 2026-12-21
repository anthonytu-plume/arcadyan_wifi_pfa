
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

PREFIX = $(BCM_FSBUILD_DIR)/public

include $(BUILD_DIR)/make.common

APP = libmnl-1.0.5
APP_BASE = libmnl

.PHONY: check_untar_patch_configure conditional_build check_versions


ifneq ($(strip $(BUILD_LIBMNL)),)

# NOTE: patch after build fixes error in make clean 
check_untar_patch_configure: sanity_check
	@if [ ! -e $(APP)/config.log ]; then \
	    echo "Untarring original $(APP) source"; \
	    tar xkjf $(APP).tar.bz2 2> /dev/null || true; \
	    echo "Building $(APP) to $(BCM_FSINSTALL_DIR)/lib"; \
	    cd $(APP); \
	    find include/linux -name "*.h" -delete; \
	    sed -i 's/^noinst_HEADERS = .*/noinst_HEADERS =/' \
	        include/linux/Makefile.am include/linux/Makefile.in \
	        include/linux/netfilter/Makefile.am include/linux/netfilter/Makefile.in; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) --without-doxygen \
	    --enable-silent-rules \
	    CFLAGS="-s -Os -Wno-strict-aliasing -I$(INC_INSTALL_KERNEL_HDR_PATH)" || exit 1; \
	fi

conditional_build: check_untar_patch_configure 
	cd $(APP); \
	$(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(APP)/libtool"; \
	$(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(APP)/libtool" install; \
	chmod 755 $(PREFIX)/lib/$(APP_BASE).so*; \
	test -z $(BCM_FSINSTALL_DIR)/lib || mkdir -p $(BCM_FSINSTALL_DIR)/lib ;  \
	cp -af $(PREFIX)/lib/$(APP_BASE).so* $(BCM_FSINSTALL_DIR)/lib ;  \
	echo "Done building $(APP_BASE)"

else
conditional_build:
ifneq ($(strip $(BCM_COND_HAVE_LIBMNL)),)
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
	@echo "skipping $(APP) (not configured)"
endif
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(BCM_FSINSTALL_DIR)/lib/$(APP_BASE).so* ;
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



