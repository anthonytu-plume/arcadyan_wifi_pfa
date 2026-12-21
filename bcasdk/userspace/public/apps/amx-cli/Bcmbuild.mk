APP := amx-cli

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
AMXCLI_CFG_PATH       := $(INSTALL_DIR)/etc/amx/cli

export ARCH CFLAGS APP_INSTALL_DIR HEADER_INSTALL_DIR

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib
export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig

export PREFIX ROOT_PATH INITDIR ACLDIR LIBDIR STAGINGDIR DEST

export LDFLAGS="-Wl,-rpath-link=$(BCM_FSBUILD_DIR)/public/lib"

# Final location of APP for system image.  Only the BRCM build system needs to
# know about this.
FINAL_APP_INSTALL_DIR := $(INSTALL_DIR)/usr/bin$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_AMBIORIX)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_APP_INSTALL_DIR)
	mkdir -p $(AMXCLI_CFG_PATH)
	cp -d $(DEST)/bin/$(APP) $(FINAL_APP_INSTALL_DIR)
	cp -d $(DEST)/etc/amx/cli/amx-cli.* $(AMXCLI_CFG_PATH)
else
conditional_build:
	@echo "skipping $(APP) (not configured)"
endif

clean:
	rm -f $(FINAL_APP_INSTALL_DIR)/$(APP)
	rm -f $(AMXCLI_CFG_PATH)/amx-cli.*
	rm -f $(DEST)/bin/$(APP)
	rm -f $(DEST)/etc/amx/cli/amx-cli.*
	$(MAKE) -f Makefile clean

shell:
	bash -i

