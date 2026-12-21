tpm-tool: conditional_build

TPM_TOOL := tpm2-tools-5.6.tgz

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_TPM2)),) #BUILD_TPMTOOL)),)
conditional_build: all
else
conditional_build clean: ;
endif

APP_LDFLAGS = -L$(BCM_FSBUILD_DIR)/public/lib
APP_CFLAGS =-Wno-deprecated-declarations
APP_LIBS = -lcurl -lssl -lcurl -lnghttp2 -ljson-c
tpm2-tools/configure: $(LIBTSS_TAR)
	@echo "Untarring source....$@"
	tar fx $(TPM_TOOL)
	@touch -c $@


tpm2-tools/Makefile: tpm2-tools/configure
	cd tpm2-tools; \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	./bootstrap; \
	./configure \
		--prefix=/usr \
		--host=$(TOOLCHAIN_PREFIX) \
		--target=$(TOOLCHAIN_PREFIX) \
		CFLAGS='$(APP_CFLAGS)' LDFLAGS='$(APP_LDFLAGS)' EXTRA_LDFLAGS='$(APP_LIBS)' \
		;

all: tpm2-tools/Makefile
	$(MAKE) -C tpm2-tools clean
	$(MAKE) -C tpm2-tools
	install -m 755  tpm2-tools/tools/tpm2 $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)
	install -m 755  tpm2-tools/tools/fapi/tss2 $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)
clean:
	[ ! -d tpm2_tools ] || $(MAKE) -C tpm2-tools clean
	$(Q)rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/tpm2
	$(Q)rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/tss2


