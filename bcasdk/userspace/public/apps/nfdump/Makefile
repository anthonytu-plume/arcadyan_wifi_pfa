nfdump: conditional_build
APP:=nfdump
TAR:=$(APP)-1.7.3.tar.gz
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include -L$(BCM_FSBUILD_DIR)/public/lib -Wno-error=maybe-uninitialized
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib -lssl -lcrypto -lpcap
export LINUX_VER_STR TOOLCHAIN_PREFIX

ifneq ($(strip $(BUILD_NFDUMP)),)
conditional_build: all
else
conditional_build:
	@echo "skipping nfdump (not configured)"
endif

$(APP)/Makefile: $(TAR)
	mkdir -p $(APP)
	cd $(APP) ; tar --strip-components=1 -xzf ../$(TAR)
	cd $(APP) ; patch < ../configure-ac.patch	
	cd $(APP) ; ./bootstrap
	cd $(APP) ; export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config); \
		export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib; \
		export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
		ac_cv_linux_vers=$(LINUX_VER_STR) ./configure \
		CFLAGS="$(CFLAGS)" \
		LDFLAGS="$(LDFLAGS)" \
		--host=$(TOOLCHAIN_PREFIX) \
		--prefix=$(BCM_FSBUILD_DIR)/public \
		--exec_prefix=$(INSTALL_DIR)/ \
		ac_cv_func_malloc_0_nonnull=yes \
		ac_cv_func_realloc_0_nonnull=yes \
		ac_cv_lib_pcap_pcap_create=yes \
		--with-pcappath=$(BCM_FSBUILD_DIR)/public \
		--enable-nfpcapd
	touch -c $(APP)/Makefile

check_config: $(APP)/Makefile

all: check_config
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install

shell:
	bash -i

clean:
	[ ! -d $(APP) ] || $(MAKE) -C $(APP) uninstall
	rm -fr nfdump
