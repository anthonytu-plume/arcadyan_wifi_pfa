# =========================================================
# GStreamer core framework
# =========================================================
# GST_MODULE     : The name of the GStreamer core framework
# GST_VERSION    : The version of the GStreamer framework
# PKG            : The source package directory name (module + version)
# BUILD_SUBDIR   : The subdirectory where Meson performs the build

GST_MODULE  := gstreamer
GST_VERSION := 1.20.7
PKG         := $(GST_MODULE)-$(GST_VERSION)
GST_TAR     := $(PKG).tar.xz
GST_URL     := https://gstreamer.freedesktop.org/src/gstreamer/$(GST_TAR)

all: install
install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common
include gstreamer.common.mk

export MESON = $(HOSTTOOLS_DIR)/meson/meson
export NINJA = $(HOSTTOOLS_DIR)/ninja/ninja

export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig

export GST_MESON_OPTIONS = \
    -Dprefix=$(BCM_FSBUILD_DIR)/public \
    -Ddefault_library=shared \
    -Dexamples=disabled \
    -Dtests=disabled \
    -Dbenchmarks=disabled \
    -Dintrospection=disabled \
    -Dlibunwind=disabled 

export CROSS_CONF = $(CURR_DIR)/cross.conf

ifeq ($(strip $(BUILD_AUDIO_SUPPORT)),y)
conditional_build: gstreamer
else
conditional_build:
	@echo "Skipping gstreamer (not configured)"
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

gstreamer: $(CROSS_CONF) $(GST_TAR)
	@if [ ! -d $(PKG) ]; then \
		tar xf $(GST_TAR); \
	fi

	# ===== Patch out PTP helper by making condition always false =====
	@echo "Disabling PTP helper logic (have_ptp always false)..."
	@sed -i "s/^#if have_ptp/if have_ptp/" \
		$(PKG)/libs/gst/helpers/meson.build
	@sed -i "s/have_ptp = true/have_ptp = false/" \
		$(PKG)/libs/gst/helpers/meson.build

	cd $(PKG) && \
	$(MESON) setup build \
		--cross-file $(CROSS_CONF) \
		$(GST_MESON_OPTIONS) && \
	$(NINJA) -C build && \
	DESTDIR= $(NINJA) -C build install

install: conditional_build
	@echo "Installing GStreamer libraries and plugins..."
	$(call install_gst_component,$(GST_PUBLIC)/lib/gstreamer-1.0,$(GST_INSTALL)/usr/lib)
	$(call install_gst_component,$(GST_PUBLIC)/libexec/gstreamer-1.0,$(GST_INSTALL)/usr/libexec)
	$(call install_gst_component,$(GST_PUBLIC)/share/gstreamer-1.0,$(GST_INSTALL)/usr/share)
	$(call install_gst_component,$(GST_PUBLIC)/lib/libgst*.so*,$(GST_INSTALL)/usr/lib)


clean:
	rm -rf $(PKG)
	rm -f  $(CROSS_CONF)
	rm -f  $(PKG_CONFIG_WRAPPER)

	rm -rf $(BCM_FSBUILD_DIR)/public/lib/gstreamer-1.0
	rm -rf $(BCM_FSBUILD_DIR)/public/libexec/gstreamer-1.0

	rm -f  $(BCM_FSINSTALL_DIR)/usr/lib/libgstreamer-1.0.so*
	rm -f  $(BCM_FSINSTALL_DIR)/usr/lib/libgst*.so*
	rm -rf $(BCM_FSINSTALL_DIR)/usr/include/gstreamer-1.0

	rm -f  $(BCM_FSBUILD_DIR)/public/lib/pkgconfig/gstreamer-*.pc
	rm -f  $(BCM_FSBUILD_DIR)/public/lib/pkgconfig/gst*.pc


distclean: clean

fullclean: clean
	rm -f $(GST_TAR) $(GST_TAR).sha256sum

.PHONY: all install conditional_build gstreamer clean distclean fullclean