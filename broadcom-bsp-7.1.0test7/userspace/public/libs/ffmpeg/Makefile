# =========================================================
# Makefile to build FFmpeg (LGPL-only)
# =========================================================
LIB          := ffmpeg-9.0.2
TARBALL      := $(LIB).tar.xz
TARBALL_URL  := https://ffmpeg.org/releases/$(TARBALL)
TARBALL_MD5  := 4c47fa111bd791da246ec07748ba5e04
SRC_DIR      := $(LIB)

CURR_DIR  := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

all: install
install: conditional_build

include $(BUILD_DIR)/make.common

TOOLCHAIN_BIN := $(dir $(firstword $(CC)))
export PATH   := $(TOOLCHAIN_BIN):$(PATH)
PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config)

ifneq ($(strip $(BUILD_AUDIO_SUPPORT)),)
BUILD_FFMPEG_REQUIRED := y
endif
ifneq ($(strip $(BUILD_DLNA)),)
BUILD_FFMPEG_REQUIRED := y
endif

ifeq ($(BUILD_FFMPEG_REQUIRED),y)
conditional_build: ffmpeg_build
else
conditional_build:
	@echo "Skipping FFmpeg ($(LIB)) build (BUILD_AUDIO_SUPPORT or BUILD_DLNA not enabled)"
endif

# Ensure the tar file is present.  In the Broadcom development repo the file
# is checked in; in customer release environments it must be downloaded from
# the upstream open-source server.  Make only runs this rule when the file is
# absent, so no network access occurs in the normal (BCA internal) flow.
$(TARBALL):
	@echo "WARNING: $(TARBALL) not found in repository."
	@echo "  Downloading from upstream: $(TARBALL_URL)"
	@if command -v curl >/dev/null 2>&1; then \
		curl -L -o $@ $(TARBALL_URL); \
	elif command -v wget >/dev/null 2>&1; then \
		wget -O $@ $(TARBALL_URL); \
	else \
		echo "ERROR: Neither curl nor wget is available. Cannot download $(TARBALL)."; \
		exit 1; \
	fi
	@echo "Verifying MD5 checksum for $(TARBALL)..."
	@COMPUTED=$$(md5sum $@ | awk '{print $$1}'); \
	if [ "$$COMPUTED" != "$(TARBALL_MD5)" ]; then \
		echo "ERROR: MD5 mismatch for $(TARBALL)"; \
		echo "  Expected: $(TARBALL_MD5)"; \
		echo "  Got:      $$COMPUTED"; \
		rm -f $@; \
		exit 1; \
	fi
	@echo "MD5 OK: $(TARBALL)"

extract: $(TARBALL)
	@if [ ! -d $(SRC_DIR) ]; then \
		echo "Extracting FFmpeg source ($(LIB)) from $(TARBALL)..."; \
		tar xf $(TARBALL); \
	else \
		echo "FFmpeg source already extracted."; \
	fi

FFMPEG_CROSS_FLAGS := --arch=arm --target-os=linux --enable-cross-compile --cross-prefix=$(TOOLCHAIN_PREFIX)-

configure: extract
	@if [ ! -e $(SRC_DIR)/config.mak ]; then \
		echo "Configuring FFmpeg ($(LIB))..."; \
		cd $(SRC_DIR) && \
		echo "Using compiler: $(TOOLCHAIN_PREFIX)-gcc" && \
		./configure \
			--prefix=$(BCM_FSBUILD_DIR)/public \
			$(FFMPEG_CROSS_FLAGS) \
			--pkg-config="$(PKG_CONFIG)" \
			--extra-cflags="$(BCM_LD_FLAGS)" \
			--extra-ldflags="$(BCM_LD_FLAGS)" \
			--disable-autodetect \
			--disable-runtime-cpudetect \
			--disable-asm \
			--enable-shared \
			--disable-static \
			--disable-programs \
			--disable-doc \
			--disable-debug \
			--disable-gpl \
			--disable-nonfree \
			--enable-swresample \
			--enable-swscale \
			--enable-avformat \
			--enable-avcodec \
			--enable-avutil \
			--enable-avfilter \
			--enable-decoder=aac \
			--enable-parser=aac \
			--enable-demuxer=aac \
			--enable-encoder=aac; \
	else \
		echo "FFmpeg already configured."; \
	fi

ffmpeg_build: configure
	@NUM_CORES=$$(nproc); \
	echo "Building FFmpeg ($(LIB)) using $$NUM_CORES cores..."; \
	$(MAKE) -C $(SRC_DIR) -j$$NUM_CORES

	@echo "Installing FFmpeg ($(LIB)) to $(BCM_FSBUILD_DIR)..."
	$(MAKE) -C $(SRC_DIR) install
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/lib
	cp -a $(BCM_FSBUILD_DIR)/public/lib/libav*.so* $(BCM_FSINSTALL_DIR)/usr/lib/
	cp -a $(BCM_FSBUILD_DIR)/public/lib/libsw*.so* $(BCM_FSINSTALL_DIR)/usr/lib/

clean:
	@if [ -e $(SRC_DIR)/Makefile ]; then \
		$(MAKE) -C $(SRC_DIR) clean ; \
	fi
	rm -rf $(SRC_DIR)

distclean: clean

fullclean: clean
	rm -f $(TARBALL)

.PHONY: all install conditional_build ffmpeg_build extract configure clean distclean fullclean
