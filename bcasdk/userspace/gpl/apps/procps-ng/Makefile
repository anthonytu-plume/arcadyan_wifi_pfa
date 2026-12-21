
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

UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_ID_FILE = BRCM_CONFIG_ID_$(TOOLCHAIN_PREFIX)_$(LINUX_VER_STR)

APP_VER=4.0.6
APP_BASE = procps
APP = $(APP_BASE)-v$(APP_VER)

.PHONY: conditional_build


ifneq ($(strip $(BUILD_PROCPS)),)
$(APP)/$(UNTAR_COMPLETE_FILE): $(APP).tar.gz
	rm -rf $(APP)
	tar zxvf $(APP).tar.gz
	@echo "$(APP) is untarred"
	patch -p1 -b -s -d$(APP) < procps_cross.patch
	@echo "$(APP) is patched"
	touch $(APP)/$(UNTAR_COMPLETE_FILE)

$(APP)/$(CONFIG_ID_FILE): $(APP)/$(UNTAR_COMPLETE_FILE)
	(cd $(APP); \
	echo "$(APP_VER)" > .tarball-version; \
	./autogen.sh; \
	./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) --with-ncurses \
	    PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/gpl/lib/:$(BCM_FSBUILD_DIR)/public/lib/ \
	    PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig \
	    CFLAGS=-s\ -Os\ -w ;)
	@echo "$(APP) is configured"
	rm -f $(APP)/$(CONFIG_ID_FILE)
	touch $(APP)/$(CONFIG_ID_FILE)

conditional_build: $(APP)/$(CONFIG_ID_FILE)
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install
	cp -a $(BCM_FSBUILD_DIR)/gpl/lib/libproc2.so* $(BCM_FSINSTALL_DIR)/lib
	cp -a $(BCM_FSBUILD_DIR)/gpl/bin/slabtop $(BCM_FSINSTALL_DIR)/bin
	cp -a $(BCM_FSBUILD_DIR)/public/lib/libtinfo.so* $(BCM_FSINSTALL_DIR)/lib
	cp -a $(BCM_FSBUILD_DIR)/gpl/bin/vmstat $(BCM_FSINSTALL_DIR)/bin
	echo "Done building $(APP_BASE)"
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif


# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	rm -f $(BCM_FSINSTALL_DIR)/bin/vmstat
	rm -f $(BCM_FSINSTALL_DIR)/lib/libtinfo.so*
	rm -f $(BCM_FSINSTALL_DIR)/bin/slabtop 
	rm -f $(BCM_FSINSTALL_DIR)/lib/libproc2.so*
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall clean distclean
	rm -rf $(APP)

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean



