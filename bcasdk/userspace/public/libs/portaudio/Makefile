LIB = portaudio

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

GBINDIR=$(INSTALL_DIR)/usr/bin
GLIBDIR=$(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
GSHAREDIR=$(INSTALL_DIR)/share

PA_TAR  := pa_stable_v190600_20161030.tgz
PA_URL  := http://www.portaudio.com/archives/$(PA_TAR)
PA_MD5  := 4df8224e047529ca9ad42f0521bf81a8

all dynamic install: conditional_build

clean:
	-[ ! -e $(LIB)/Makefile ] || $(MAKE) -C $(LIB) uninstall
	rm -rf $(LIB)
	rm -rf $(INSTALL_PKG_DIR)/lib/libportaudio*.so*
	rm -rf $(PREFIX)/lib/libportaudio*.*

# The next line is a hint to to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

fullclean: clean
	rm -f $(PA_TAR)

include $(BUILD_DIR)/make.common


INSTALL_PKG_DIR:=$(INSTALL_DIR)

PKG_CONFIG_LIBDIR := $(PREFIX)/lib
PKG_CONFIG_PATH := $(PREFIX)/lib/pkgconfig
CFLAGS := -I$(BCM_FSBUILD_DIR)/include -I$(BCM_FSBUILD_DIR)/public/include $(BCM_BLT32_FLAGS) -g -O2 -Wno-strict-aliasing -Wno-error=unused-parameter
LDFLAGS := -L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/lib

export LINUX_VER_STR TOOLCHAIN_PREFIX PKG_CONFIG_PATH PKG_CONFIG_LIBDIR CFLAGS LDFLAGS

ifneq ($(strip $(BUILD_AUDIO_SUPPORT)),)
conditional_build: build
else
conditional_build: 
	@echo "skipping $(LIB) (not configured)"
endif

# Ensure the tar file is present.  In the Broadcom development repo the file
# is checked in; in customer release environments it must be downloaded from
# the upstream open-source server.  Make only runs this rule when the file is
# absent, so no network access occurs in the normal (BCA internal) flow.
$(PA_TAR):
	@echo "WARNING: $(PA_TAR) not found in repository."
	@echo "  Downloading from upstream: $(PA_URL)"
	@if command -v curl >/dev/null 2>&1; then \
		curl -L -o $@ $(PA_URL); \
	elif command -v wget >/dev/null 2>&1; then \
		wget -O $@ $(PA_URL); \
	else \
		echo "ERROR: Neither curl nor wget is available. Cannot download $(PA_TAR)."; \
		exit 1; \
	fi
	@echo "Verifying MD5 checksum for $(PA_TAR)..."
	@COMPUTED=$$(md5sum $@ | awk '{print $$1}'); \
	if [ "$$COMPUTED" != "$(PA_MD5)" ]; then \
		echo "ERROR: MD5 mismatch for $(PA_TAR)"; \
		echo "  Expected: $(PA_MD5)"; \
		echo "  Got:      $$COMPUTED"; \
		rm -f $@; \
		exit 1; \
	fi
	@echo "MD5 OK: $(PA_TAR)"

check_untar_configure_patch: sanity_check $(PA_TAR)
	@if [ ! -e $(LIB)/Makefile ]; then \
	echo "Untarring original $(LIB) source and configure"; \
	(tar xfz $(PA_TAR) 2> /dev/null || true); \
	(cd $(LIB); \
	./configure --host=$(TOOLCHAIN_PREFIX) \
	--with-alsa --without-oss \
	--disable-maintainer-mode \
	--disable-debug           \
	--disable-gtk-doc-html    \
	--prefix=$(PREFIX)     ); \
	fi

build: check_untar_configure_patch
	cd $(LIB); $(MAKE) install
	mkdir -p $(INSTALL_PKG_DIR)/usr/lib
	cp -d $(PREFIX)/lib/libportaudio*.so* $(INSTALL_PKG_DIR)/usr/lib

.PHONY: build check_untar_configure_patch sanity_check conditional_build clean distclean fullclean


