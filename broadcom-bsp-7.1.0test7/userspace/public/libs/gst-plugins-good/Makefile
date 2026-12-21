# =========================================================
# GStreamer good plugin module
# =========================================================
# GST_MODULE     : The name of the GStreamer plugin set being built
# GST_VERSION    : The version of the GStreamer good plugins
# PKG            : The source package directory name (module + version)
# BUILD_SUBDIR   : The subdirectory where Meson performs the build

GST_MODULE  = gst-plugins-good
GST_VERSION = 1.20.7
PKG         = $(GST_MODULE)-$(GST_VERSION)
GST_TAR     = $(PKG).tar.xz
GST_URL     = https://gstreamer.freedesktop.org/src/$(GST_MODULE)/$(GST_TAR)

all: install
install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common
include ../gstreamer/gstreamer.common.mk

export MESON = $(HOSTTOOLS_DIR)/meson/meson
export NINJA = $(HOSTTOOLS_DIR)/ninja/ninja

export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig

export GST_MESON_OPTIONS = \
    -Dprefix=$(BCM_FSBUILD_DIR)/public \
    -Ddebug=false \
    -Dexamples=disabled \
    -Dgdk-pixbuf=disabled \
    -Djpeg=disabled \
    -Dpng=disabled \
    -Dflac=disabled \
    -Dspeex=disabled \
    -Dtaglib=disabled \
    -Dvpx=disabled \
    -Dwavpack=disabled \
    -Dbz2=disabled \
    -Dcairo=disabled \
    -Djack=disabled \
    -Doss=disabled \
    -Doss4=disabled \
    -Ddirectsound=disabled \
    -Dosxaudio=disabled \
    -Dosxvideo=disabled \
    -Dv4l2=disabled

export CROSS_CONF = $(CURR_DIR)/cross.conf

GST_PUBLIC  := $(BCM_FSBUILD_DIR)/public
GST_INSTALL := $(BCM_FSINSTALL_DIR)

ifeq ($(strip $(BUILD_AUDIO_SUPPORT)),y)
conditional_build: gst-plugins-good
else
conditional_build:
	@echo "Skipping gst-plugins-good (not configured)"
endif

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

gst-plugins-good: $(CROSS_CONF) $(GST_TAR)
	@if [ ! -d $(PKG) ]; then \
		tar xf $(GST_TAR); \
	fi

	cd $(PKG) && \
	$(MESON) setup build \
		--cross-file $(CROSS_CONF) \
		$(GST_MESON_OPTIONS) && \
	$(NINJA) -C build && \
	DESTDIR= $(NINJA) -C build install

install: conditional_build
	@echo "Installing GStreamer runtime files into FS_INSTALL_DIR..."
	$(call install_gst_component,$(GST_PUBLIC)/lib/gstreamer-1.0,$(GST_INSTALL)/usr/lib)
	$(call install_gst_component,$(GST_PUBLIC)/libexec/gstreamer-1.0,$(GST_INSTALL)/usr/libexec)
	$(call install_gst_component,$(GST_PUBLIC)/share/gstreamer-1.0,$(GST_INSTALL)/usr/share)
	$(call install_gst_component,$(GST_PUBLIC)/lib/libgst*.so*,$(GST_INSTALL)/usr/lib)

clean:
	@echo "Cleaning gst-plugins-good build artifacts..."
	rm -rf $(PKG)
	rm -f $(CROSS_CONF)
	rm -f $(PKG_CONFIG_WRAPPER)
	rm -f $(GST_INSTALL)/usr/lib/libgst*.so* 2>/dev/null || true
	rm -rf $(GST_INSTALL)/usr/lib/gstreamer-1.0 2>/dev/null || true
	rm -rf $(GST_INSTALL)/usr/libexec/gstreamer-1.0 2>/dev/null || true
	rm -rf $(GST_INSTALL)/usr/share/gstreamer-1.0 2>/dev/null || true
	rm -f $(GST_PUBLIC)/lib/pkgconfig/$(PKG)-*.pc

distclean: clean

fullclean: clean
	rm -f $(GST_TAR) $(GST_TAR).sha256sum

.PHONY: conditional_build gst-plugins-good clean distclean fullclean
