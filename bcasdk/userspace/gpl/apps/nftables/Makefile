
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

APP = nftables-1.1.6
APP_BASE = nftables

.PHONY: check_untar_patch_configure conditional_build check_versions


ifneq ($(strip $(BCM_COND_HAVE_NFTABLES)),)
conditional_build:
	@echo "$(APP) will be provided externally (not built by BDK build system)"
else
ifneq ($(strip $(BUILD_NF_TABLES)),)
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
	(cd $(APP); export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/gpl/lib; \
	    export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    ./configure --enable-silent-rules --with-mini-gmp --without-cli --disable-shared --disable-static --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(PREFIX) \
	    LDFLAGS=-L$(INSTALL_DIR)/lib/gpl/ \
	    CFLAGS=-s\ -Os\ -w ;)
	@echo "$(APP) is configured"
	rm -f $(APP)/src/parser_bison.c
	rm -f $(APP)/src/parser_bison.h
	rm -f $(APP)/$(CONFIG_ID_FILE)
	touch $(APP)/$(CONFIG_ID_FILE)

conditional_build: $(APP)/$(CONFIG_ID_FILE)
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install
	install -m 755 $(APP)/src/nft $(BCM_FSINSTALL_DIR)/bin
	echo "Done building $(APP_BASE)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(BCM_FSINSTALL_DIR)/bin/nft ;
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



