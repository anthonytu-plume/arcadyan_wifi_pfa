# =========================================================
# GStreamer libav plugin
# =========================================================
# GST_MODULE     : The name of the GStreamer component being built
# GST_VERSION    : The version of the GStreamer libav plugin
# PKG            : The source package directory name (module + version)
# BUILD_SUBDIR   : The subdirectory where Meson performs the build

GST_MODULE  = gst-libav
GST_VERSION = 1.24.12
PKG         = $(GST_MODULE)-$(GST_VERSION)
BUILD_SUBDIR = build
GST_TAR     = $(PKG).tar.xz
GST_URL     = https://gstreamer.freedesktop.org/src/$(GST_MODULE)/$(GST_TAR)

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

all dynamic install: conditional_build

include $(BUILD_DIR)/make.common
include ../gstreamer/gstreamer.common.mk

export MESON = $(HOSTTOOLS_DIR)/meson/meson
export NINJA = $(HOSTTOOLS_DIR)/ninja/ninja
export CROSS_CONF = $(CURR_DIR)/cross.conf

export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig

export GST_MESON_OPTIONS = \
    -Dprefix=$(BCM_FSBUILD_DIR)/public \
    --libdir=lib \
    --buildtype=release

INSTALL_PKG_DIR := $(BCM_FSINSTALL_DIR)

$(CROSS_CONF):
	$(call generate_cross_conf,$(CROSS_CONF))

# Ensure the tar file is present.  In the Broadcom development repo the file
# is checked in; in customer release environments it must be downloaded from
# the upstream open-source server.  Make only runs this rule when the file is
# absent, so no network access occurs in the normal (BCA internal) flow.
$(GST_TAR):
	@echo "WARNING: $(GST_TAR) not found in repository."
	@echo "  Downloading from upstream: $(GST_URL)"
	@if command -v curl >/dev/null 2>&1; then \
		curl -L -o $@ $(GST_URL); \
		curl -L -o $@.sha256sum $(GST_URL).sha256sum; \
	elif command -v wget >/dev/null 2>&1; then \
		wget -O $@ $(GST_URL); \
		wget -O $@.sha256sum $(GST_URL).sha256sum; \
	else \
		echo "ERROR: Neither curl nor wget is available. Cannot download $(GST_TAR)."; \
		exit 1; \
	fi
	@echo "Verifying SHA256 checksum for $(GST_TAR)..."
	@sha256sum -c $@.sha256sum || { rm -f $@ $@.sha256sum; exit 1; }
	@rm -f $@.sha256sum
	@echo "SHA256 OK: $(GST_TAR)"

ifneq ($(strip $(BUILD_AUDIO_SUPPORT)),)
conditional_build: build
else
conditional_build:
	@echo "skipping $(PKG) (not configured)"
endif

check_untar_configure_patch: $(CROSS_CONF) $(GST_TAR)
	@if [ ! -d $(PKG) ]; then \
		echo "Untarring original $(PKG) source..."; \
		(tar xfJ $(GST_TAR) 2>/dev/null || true); \
		if [ -f $(PKG).patch ]; then \
			echo "Applying patch $(PKG).patch to $(PKG)..."; \
			patch -p1 -b -N -s -d$(PKG) < $(PKG).patch; \
		else \
			echo "No patch file $(PKG).patch found, skipping patch step."; \
		fi; \
	fi

	@if [ ! -f $(PKG)/$(BUILD_SUBDIR)/build.ninja ]; then \
		echo "Configuring Meson build for $(PKG)..."; \
		cd $(PKG); \
		$(MESON) setup $(BUILD_SUBDIR) $(GST_MESON_OPTIONS) --cross-file=$(CROSS_CONF); \
	fi

build: check_untar_configure_patch
	@echo "Building $(PKG)..."
	cd $(PKG)/$(BUILD_SUBDIR); $(NINJA)
	cd $(PKG)/$(BUILD_SUBDIR); DESTDIR= $(NINJA) install

	mkdir -p $(INSTALL_PKG_DIR)/usr/lib/gstreamer-1.0
	cp -d -f $(BCM_FSBUILD_DIR)/public/lib/gstreamer-1.0/libgstlibav.so \
		$(INSTALL_PKG_DIR)/usr/lib/gstreamer-1.0

clean:
	rm -rf $(PKG)
	rm -f $(CROSS_CONF)
	rm -rf $(INSTALL_PKG_DIR)/usr/lib/gstreamer-1.0/libgstlibav.so

distclean: clean

fullclean: clean
	rm -f $(GST_TAR) $(GST_TAR).sha256sum

.PHONY: build check_untar_configure_patch conditional_build clean distclean fullclean