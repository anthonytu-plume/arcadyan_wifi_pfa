
libpcap: conditional_build 

LIBPCAP_TAR := libpcap-1.10.6.tar.xz
APP = libpcap

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

BCM_HOST := $(TOOLCHAIN_PREFIX)

export LINUX_VER_STR TOOLCHAIN_PREFIX

HOSTNAME := $(shell hostname)
ifneq ($(findstring bcawlansys, $(HOSTNAME)),)
NOPARABUILD :=--eval=.NOTPARALLEL:
endif

ifneq ($(strip $(BUILD_LIBPCAP)),)
conditional_build: all
else
conditional_build:
ifneq ($(strip $(BCM_COND_HAVE_LIBPCAP)),)
	@echo "libpcap will be provided externally (not built by bdk build system)"
else
	@echo "skipping libpcap (not configured)"
endif
endif


$(APP)/configure: $(LIBPCAP_TAR)
	mkdir -p $(APP); cd $(APP); tar --strip-components=1 -xvf ../$(LIBPCAP_TAR); patch -p1 -b -s < ../libpcap.patch
	@echo "libpcap is untarred"

check_config: objs/$(PROFILE_ARCH)/Makefile

objs/$(PROFILE_ARCH)/Makefile: $(APP)/configure
	mkdir -p objs/$(PROFILE_ARCH)
	cd objs/$(PROFILE_ARCH) ; export PKG_CONFIG_LIBDIR=$(BCM_FSBUILD_DIR)/public/lib; export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config); ac_cv_linux_vers=$(LINUX_VER_STR) ../../$(APP)/configure --host=$(BCM_HOST) --target=$(TOOLCHAIN_PREFIX) --with-pcap=linux --prefix=$(BCM_FSBUILD_DIR)/public/ --without-dag --without-libnl --without-dpdk --enable-remote OPENSSL_CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include " OPENSSL_LIBS="-L$(BCM_FSBUILD_DIR)/public/lib -lssl -lcrypto " LDFLAGS="-L$(BCM_FSBUILD_DIR)/public/lib"
	#cd objs/$(PROFILE_ARCH) ; export PKG_CONFIG=$(if $(wildcard $(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config),$(TOOLCHAIN_TOP)/$(TOOLCHAIN_USR_DIR)/bin/pkg-config,pkg-config); ac_cv_linux_vers=$(LINUX_VER_STR)  ../../$(APP)/configure --host=$(BCM_HOST) --target=$(TOOLCHAIN_PREFIX) --with-pcap=linux --prefix=$(BCM_FSBUILD_DIR)/public/ --without-dag --without-libnl --without-dpdk --enable-remote

all: check_config
	mkdir -p $(INSTALL_DIR)/lib/public/
	cd objs/$(PROFILE_ARCH) ; $(MAKE) $(NOPARABUILD) CFLAGS="$(CFLAGS)" LDFLAGS="$(BCM_LD_FLAGS) -L$(BCM_FSBUILD_DIR)/public/lib"
	cd objs/$(PROFILE_ARCH) ; $(MAKE) $(NOPARABUILD) install
	mkdir -p  $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	mkdir -p  $(INSTALL_DIR)/sbin/
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libpcap.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	$(INSTALL) $(BCM_FSBUILD_DIR)/public/sbin/rpcapd $(INSTALL_DIR)/sbin/

clean:
	rm -f $(INSTALL_DIR)/lib/public/libpcap.so*
	-[ ! -e objs/$(PROFILE_ARCH)/Makefile ] || $(MAKE) -C objs/$(PROFILE_ARCH) uninstall 
	rm -rf objs
	rm -rf $(APP)

bcm_dorel_distclean: distclean

distclean:
	rm -rf $(APP) objs

shell:
	bash -i

