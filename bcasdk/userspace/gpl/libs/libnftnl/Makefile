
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

PATCH_COMPLETE_FILE = .patch_complete
UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_ID_FILE = BRCM_CONFIG_ID_$(TOOLCHAIN_PREFIX)_$(LINUX_VER_STR)

APP = libnftnl-1.3.1
APP_BASE = libnftnl

.PHONY: check_untar_patch_configure conditional_build check_versions


ifneq ($(strip $(BCM_COND_HAVE_NFTABLES)),)
conditional_build:
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
ifneq ($(strip $(BUILD_LIBNFTNL)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.xz $(APP).patch
	rm -rf $(APP)
	tar xvf $(APP).tar.xz
	@echo "$(APP) is untarred"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

$(APP)/$(PATCH_COMPLETE_FILE): $(APP)/$(UNTAR_COMPLETE_FILE)
	# Applying patches
	patch -p1 -b -s -d$(APP) < $(APP).patch
	@echo "$(APP) is patched"
	touch $(APP)/$(PATCH_COMPLETE_FILE)

$(APP)/$(CONFIG_ID_FILE): $(APP)/$(PATCH_COMPLETE_FILE)
	(cd $(APP); \
	    find include/linux -name "*.h" ! -name "nf_tables.h" -delete; \
	    sed -i 's/^noinst_HEADERS = .*/noinst_HEADERS =/' \
	        include/linux/Makefile.am; \
	    sed -i 's/^noinst_HEADERS = .*/noinst_HEADERS = nf_tables.h/' \
	        include/linux/netfilter/Makefile.am; \
	    aclocal; autoreconf; \
	    export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/gpl/lib; \
	    export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) \
	    --enable-silent-rules \
	    CFLAGS="-s -Os -Wno-strict-aliasing -I$(INC_INSTALL_KERNEL_HDR_PATH)";)
	@echo "$(APP) is configured"
	rm -f $(APP)/$(CONFIG_ID_FILE)
	touch $(APP)/$(CONFIG_ID_FILE)

conditional_build: $(APP)/$(CONFIG_ID_FILE)
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install
	test -z $(INSTALL_DIR)/lib/gpl || mkdir -p $(INSTALL_DIR)/lib/gpl
	cp -af $(PREFIX)/lib/$(APP_BASE).so* $(INSTALL_DIR)/lib/gpl/.
	echo "Done building $(APP_BASE)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif
endif

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(INSTALL_DIR)/lib/gpl/$(APP_BASE).so* ;
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



