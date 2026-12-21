LIB := libamxb_ubus
MODULE := mod-amxb-ubus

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
INITDIR               := $(PREFIX)/etc/init.d
ACLDIR                := $(PREFIX)/etc/acl
LIBDIR                := /lib
BINDIR                := /bin
STAGINGDIR            := $(PREFIX)
DEST                  := $(PREFIX)
INCLUDEDIR            := /include

export ARCH CFLAGS LIB_INSTALL_DIR HEADER_INSTALL_DIR

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG_LIBDIR=$(LIB_INSTALL_DIR)
export PKG_CONFIG_PATH=$(LIB_INSTALL_DIR)/pkgconfig

export PREFIX ROOT_PATH INITDIR ACLDIR BINDIR LIBDIR STAGINGDIR DEST INCLUDEDIR


# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_AMBIORIX)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	chmod 755 $(LIB_INSTALL_DIR)/$(LIB).so
	cp -d $(LIB_INSTALL_DIR)/$(LIB).so* $(FINAL_LIB_INSTALL_DIR)
	mkdir -p $(INSTALL_DIR)/usr/bin/mods/amxb
	cp -d $(PREFIX)/usr/bin/mods/amxb/*.so $(INSTALL_DIR)/usr/bin/mods/amxb/
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(INSTALL_DIR)/usr/bin/mods/amxb/*$(MODULE).so
	rm -f $(PREFIX)/usr/bin/mods/amxb/*$(MODULE).so
	rm -f $(PREFIX)/bin/forward_ubus_client.sh
	rm -f $(PREFIX)/bin/forward_ubus_server.sh
	-$(MAKE) -f Makefile clean

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
