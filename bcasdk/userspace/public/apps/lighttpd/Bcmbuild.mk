lighttpd: conditional_build
.PHONY: lighttpd

APP = lighttpd-1.4.85

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include \
		-I$(BCM_FSBUILD_DIR)/public/lib/include
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib \
		-L$(BCM_FSBUILD_DIR)/public/lib/lib

export LINUX_VER_STR TOOLCHAIN_PREFIX


MESON=$(HOSTTOOLS_DIR)/meson/meson
NINJA=$(HOSTTOOLS_DIR)/ninja/ninja
CROSS_CONF=$(CURR_DIR)/cross.conf
PREFIX = $(BCM_FSBUILD_DIR)/public

ifneq ($(BUILD_LIGHTTPD),)
conditional_build: all install
else
conditional_build: ;
endif

$(CROSS_CONF): sanity_check
	@echo "Generate cross conf file..."
	@echo "[binaries]" > $(CROSS_CONF)
	@echo "c = '$(CC)'" >> $(CROSS_CONF)
	@echo "cpp = '$(CXX)'" >> $(CROSS_CONF)
	@echo "ar = '$(AR)'" >> $(CROSS_CONF)
	@echo "strip = '$(STRIP)'" >> $(CROSS_CONF)
	@echo "pkg-config = '/usr/bin/pkg-config'" >> $(CROSS_CONF)
	@echo -e '\n' >> $(CROSS_CONF)
	@echo "[host_machine]" >> $(CROSS_CONF)
	@echo "system = 'linux'" >> $(CROSS_CONF)
	@echo "cpu_family = '$(USER_ARCH)'" >> $(CROSS_CONF)
	@echo "cpu = '$(KERNEL_ARCH)'" >> $(CROSS_CONF)
	@echo "endian = 'little'" >> $(CROSS_CONF)
	touch -c $(CROSS_CONF)

check_untar_configure: $(CROSS_CONF)
	@if [ ! -e $(APP) ]; then \
	echo "Untarring original $(APP) source and configure"; \
	mkdir -p $(APP); cd $(APP); \
	tar --strip-components=1 -xkzf ../$(APP).tar.gz; \
	touch -c $(APP)/meson.build; \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib:$(PREFIX)/lib/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(PREFIX)/lib/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	export CFLAGS="$(BCM_BLT32_FLAGS) -g"\ -O2\ -Wno-strict-aliasing\ -Wno-error=unused-parameter; \
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); \
	$(MESON) setup --cross-file $(CROSS_CONF) -Dprefix=$(PREFIX) -Dwith_pcre=disabled -Dwith_pcre2=false -Dwith_bzip=disabled ../_build; \
	fi 	

install: all
	mkdir -p $(INSTALL_DIR)/usr/sbin
	cp -f _build/src/lighttpd-angel $(INSTALL_DIR)/usr/sbin/
	cp -f _build/src/lighttpd $(INSTALL_DIR)/usr/sbin/
	mkdir -p $(INSTALL_DIR)/usr/lib
	cp -f _build/src/*.so $(INSTALL_DIR)/usr/lib/
	mkdir -p $(INSTALL_DIR)/etc/lighttpd
	install -p -t $(INSTALL_DIR)/etc/lighttpd lighttpd.conf
	mkdir -p $(INSTALL_DIR)/etc/init.d
	install -p -m 755 scripts/lighttpd.sh $(INSTALL_DIR)/etc/init.d/lighttpd
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S80lighttpd; ln -s ../init.d/lighttpd S80lighttpd)

all: check_untar_configure
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); $(NINJA) -C _build install

clean:
	-[ ! -e _build ] || $(NINJA) -C _build clean
	rm -f $(INSTALL_DIR)/etc/init.d/lighttpd
	rm -f $(INSTALL_DIR)/etc/rc3.d/S80lighttpd
	rm -rf $(INSTALL_DIR)/etc/lighttpd
	rm -rf $(APP)
	rm -rf _build
	rm -f $(CROSS_CONF)
	
bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

