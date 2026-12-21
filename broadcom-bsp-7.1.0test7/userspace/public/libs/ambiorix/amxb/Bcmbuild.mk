LIB := libamxb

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
LIBDIR                := $(PREFIX)/lib
STAGINGDIR            := $(PREFIX)

export ARCH CFLAGS LIB_INSTALL_DIR HEADER_INSTALL_DIR

export LINUX_VER_STR TOOLCHAIN_PREFIX
export PKG_CONFIG_LIBDIR=$(LIB_INSTALL_DIR)
export PKG_CONFIG_PATH=$(LIB_INSTALL_DIR)/pkgconfig

export PREFIX ROOT_PATH INITDIR ACLDIR LIBDIR STAGINGDIR


# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)


LIB_VERSION := 4.17.2
LIB_TARBALL := $(LIB)-v$(LIB_VERSION).tar.gz
PATCHES_DIR := $(CURR_DIR)/patches
PATCHES_APPLIED_MARKER := $(CURR_DIR)/.patches_applied

extract_and_patch:
	@if [ ! -e $(LIB)/Makefile ]; then \
		echo "Untarring original $(LIB)-v$(LIB_VERSION) source"; \
		mkdir -p $(LIB); \
		( cd $(LIB); tar --strip-components=1 -xzf ../$(LIB_TARBALL) ); \
	fi
	@if [ -d "$(PATCHES_DIR)" ] && [ ! -f "$(PATCHES_APPLIED_MARKER)" ]; then \
		echo "Applying libamxb patches..."; \
		for p in $(PATCHES_DIR)/*.patch; do \
			if [ -f "$$p" ]; then \
				echo "Applying patch: $$p"; \
				patch -p1 -d $(CURR_DIR)/libamxb < "$$p" || exit 1; \
			fi; \
		done; \
		touch "$(PATCHES_APPLIED_MARKER)"; \
	fi

ifneq ($(strip $(BUILD_AMBIORIX)),)
conditional_build: extract_and_patch
	$(MAKE) -C $(LIB) VERSION=$(LIB_VERSION) install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	chmod 755 $(LIB_INSTALL_DIR)/$(LIB).so
	cp -d $(LIB_INSTALL_DIR)/$(LIB).so* $(FINAL_LIB_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(LIB_INSTALL_DIR)/$(LIB).so*
	rm -f $(PATCHES_APPLIED_MARKER)
	-$(MAKE) -f Makefile clean

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
