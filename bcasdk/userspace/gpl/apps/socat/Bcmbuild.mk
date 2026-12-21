all default install: conditional_build

SOCAT_APP := socat
SOCAT_APP_VER := 1.7.3.3
SOCAT_APP_TAR := $(SOCAT_APP)-$(SOCAT_APP_VER).tar.gz
SOCAT_APP_DIR := $(SOCAT_APP)-$(SOCAT_APP_VER)

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

ifneq ($(strip $(BUILD_SOCAT)),)
conditional_build: $(SOCAT_APP)
else
conditional_build:
	@echo "skipping $(SOCAT_APP) (not configured)"
endif

$(SOCAT_APP_DIR)/configure:
	@echo "Untarring source and overrides..."
	@tar xf $(SOCAT_APP_TAR) 2> /dev/null
	patch -p0 -b -N -s -d$(SOCAT_APP_DIR) < $(SOCAT_APP).patch

$(SOCAT_APP_DIR)/Makefile: $(SOCAT_APP_DIR)/configure
	cd $(SOCAT_APP_DIR); \
	export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	./configure \
		--prefix=$(BCM_FSBUILD_DIR) \
		--host=$(TOOLCHAIN_PREFIX) \
		--target=$(TOOLCHAIN_PREFIX) \
		--disable-debug \
		--disable-logging \
		--disable-ipv6 \
		--disable-ssl \
		--disable-udp \
		--disable-unix \
		--disable-tls \
		--disable-sctp \
		--disable-gmp \
		--disable-openssl \
		--disable-x11 \
		--disable-dbus \
		--disable-syslog \
		--disable-memfd \
		--disable-epoll \
		--disable-shared \
		--disable-readline \
		CFLAGS='$(APP_CFLAGS)' LDFLAGS='$(APP_LDFLAGS)' \
		;

$(SOCAT_APP): $(SOCAT_APP_DIR)/Makefile
	$(MAKE) -C $(SOCAT_APP_DIR)
	install -m 755  $(SOCAT_APP_DIR)/$(SOCAT_APP) $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

clean:
	-@rm -rf $(SOCAT_APP_DIR)
	-@rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(SOCAT_APP)

distclean:
	-rm -rf $(SOCAT_APP_DIR)
