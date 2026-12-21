APP := amxrt

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH=$(PROFILE_ARCH)
APP_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/bin
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/public/include
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BUILD_DIR)/userspace/public/include \
                         -I $(HEADER_INSTALL_DIR)

PREFIX                := /
ROOT_PATH             := $(BCM_FSBUILD_DIR);$(BCM_FSBUILD_DIR)/public
INITDIR               := $(PREFIX)/etc/init.d
ACLDIR                := $(PREFIX)/etc/acl
LIBDIR                := $(PREFIX)/lib
STAGINGDIR            := $(BCM_FSBUILD_DIR)/public/
DEST                  := $(BCM_FSBUILD_DIR)/public

export ARCH CFLAGS APP_INSTALL_DIR HEADER_INSTALL_DIR

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib
export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig

export PREFIX ROOT_PATH INITDIR ACLDIR LIBDIR STAGINGDIR DEST


# Final location of APP for system image.  Only the BRCM build system needs to
# know about this.
FINAL_APP_INSTALL_DIR := $(INSTALL_DIR)/usr/bin$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_AMBIORIX)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_APP_INSTALL_DIR)
	cp -d $(DEST)/bin/$(APP) $(FINAL_APP_INSTALL_DIR)
	mkdir -p $(INSTALL_DIR)/usr/lib/amx/scripts
	cp -d $(DEST)/usr/lib/amx/scripts/amx_init_functions.sh $(INSTALL_DIR)/usr/lib/amx/scripts/
	mkdir -p $(INSTALL_DIR)/etc/init.d
	cp -d $(DEST)/etc/init.d/amx-shutdown-wait $(INSTALL_DIR)/etc/init.d/
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

clean:
	rm -f $(FINAL_APP_INSTALL_DIR)/$(APP)
	rm -f $(INSTALL_DIR)/usr/lib/amx/scripts/amx_init_functions.sh
	rm -f $(INSTALL_DIR)/etc/init.d/amx-shutdown-wait
	rm -f $(DEST)/usr/lib/amx/scripts/amx_init_functions.sh
	rm -f $(DEST)/etc/init.d/amx-shutdown-wait
	rm -f $(DEST)/bin/$(APP)
	-$(MAKE) -f Makefile clean

shell:
	bash -i

