libtss: conditional_build

LIBTSS_TAR := tpm2-tss-3.2.2.tgz

# BRCM_SUPPORTS_MULTIARCH_BUILD
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_LIBTSS)),)
  .PHONY: conditional_build
  conditional_build: all
else
  .PHONY: conditional_build clean
  conditional_build clean: ;
endif

tpm2-tss/configure: $(LIBTSS_TAR)
	@echo "Untarring source....$@"
	tar fx $(LIBTSS_TAR)
	@touch -c $@


tpm2-tss/Makefile: tpm2-tss/configure
	cd tpm2-tss; \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	./bootstrap; \
	./configure \
		--host=$(TOOLCHAIN_PREFIX) \
		--prefix=$(BCM_FSBUILD_DIR)/public/ \
		--disable-static \
		--disable-doxygen-doc

.PHONY: all
all: tpm2-tss/Makefile
	$(MAKE) -C tpm2-tss clean
	$(MAKE) -C tpm2-tss
	install -m 644 tpm2-tss/src/tss2-mu/.libs/*.so*  $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-fapi/.libs/*.so* $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-tcti/.libs/*.so* $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-sys/.libs/*.so* $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-esys/.libs/*.so* $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-rc/.libs/*.so* $(BCM_FSBUILD_DIR)/public/lib; \
	install -m 644 tpm2-tss/src/tss2-mu/.libs/*.so*  $(INSTALL_DIR)/lib; \
	install -m 644 tpm2-tss/src/tss2-fapi/.libs/*.so* $(INSTALL_DIR)/lib; \
	install -m 644 tpm2-tss/src/tss2-tcti/.libs/*.so* $(INSTALL_DIR)/lib; \
	install -m 644 tpm2-tss/src/tss2-sys/.libs/*.so* $(INSTALL_DIR)/lib; \
	install -m 644 tpm2-tss/src/tss2-esys/.libs/*.so* $(INSTALL_DIR)/lib; \
	install -m 644 tpm2-tss/src/tss2-rc/.libs/*.so* $(INSTALL_DIR)/lib
	@cp tpm2-tss/lib/*.pc $(BCM_FSBUILD_DIR)/public/lib/pkgconfig

	mkdir -p $(BCM_FSBUILD_DIR)/public/include/tss2
	@cp tpm2-tss/include/tss2/*.h $(BCM_FSBUILD_DIR)/public/include/tss2/

ifneq ($(strip $(BUILD_LIBTSS)),)
  .PHONY: clean
  clean:
	[ ! -d tmp2-tss ] || $(MAKE) -C tpm2-tss clean
	rm -f $(INSTALL_DIR)/lib/libtss2*.so*
	rm -f $(BCM_FSBUILD_DIR)/public/lib/libtss2*.so*
	rm -fr $(BCM_FSBUILD_DIR)/public/include/tss2
endif
