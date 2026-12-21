LIB := mod-ba-cli

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH=$(PROFILE_ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/public/include
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BUILD_DIR)/userspace/public/include \
                         -I $(HEADER_INSTALL_DIR)

PREFIX                := $(BCM_FSBUILD_DIR)/public/
ROOT_PATH             := $(BCM_FSBUILD_DIR);$(BCM_FSBUILD_DIR)/public
STAGINGDIR            := $(PREFIX)
BINDIR                := bin
DEST                  := $(PREFIX)
CONFIG_SAH_MOD_BA_CLI_INSTALL_UBUS_CLI := y

export ARCH CFLAGS LIB_INSTALL_DIR HEADER_INSTALL_DIR DEST

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG_LIBDIR=$(LIB_INSTALL_DIR)
export PKG_CONFIG_PATH=$(LIB_INSTALL_DIR)/pkgconfig

export PREFIX ROOT_PATH DEST BINDIR STAGINGDIR
export CONFIG_SAH_MOD_BA_CLI_INSTALL_UBUS_CLI

# Final location of LIB for system image.
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/usr/lib/amx/amx-cli
FINAL_ETC_INSTALL_DIR := $(INSTALL_DIR)/etc/amx/cli


ifneq ($(strip $(BUILD_AMBIORIX)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	mkdir -p $(FINAL_ETC_INSTALL_DIR)
	cp -d $(BCM_FSBUILD_DIR)/public/usr/lib/amx/amx-cli/$(LIB).so $(FINAL_LIB_INSTALL_DIR)
	cp -d $(BCM_FSBUILD_DIR)/public/etc/amx/cli/ba-cli.* $(FINAL_ETC_INSTALL_DIR)
	cp -d $(BCM_FSBUILD_DIR)/public/etc/amx/cli/ubus-cli.* $(FINAL_ETC_INSTALL_DIR)
	ln -nsfr $(INSTALL_DIR)/usr/bin/amx-cli $(INSTALL_DIR)/usr/bin/ba-cli
	ln -nsfr $(INSTALL_DIR)/usr/bin/amx-cli $(INSTALL_DIR)/usr/bin/ubus-cli
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(BCM_FSBUILD_DIR)/public/usr/lib/amx/amx-cli/$(LIB).so*
	rm -f $(BCM_FSBUILD_DIR)/public/bin/ubus-cli
	rm -f $(BCM_FSBUILD_DIR)/public/etc/amx/cli/ba-cli.*
	rm -f $(BCM_FSBUILD_DIR)/public/etc/amx/cli/ubus-cli.*
	rm -f $(FINAL_ETC_INSTALL_DIR)/ba-cli.*
	rm -f $(FINAL_ETC_INSTALL_DIR)/ubus-cli.*
	rm -f $(INSTALL_DIR)/usr/bin/ba-cli
	rm -f $(INSTALL_DIR)/usr/bin/ubus-cli
	$(MAKE) -f Makefile clean

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
