
LIB = dbus-1.16.2

all dynamic install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

PREFIX = $(BCM_FSBUILD_DIR)/public
BINDIR=$(INSTALL_DIR)/usr/bin
SBINDIR=$(INSTALL_DIR)/usr/sbin
DBUSLIBDIR=$(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
LOCALSTATEDIR=$(INSTALL_DIR)/var

clean:
	-[ ! -e $(LIB) ] || $(NINJA) -C $(LIB)/_build clean;
	rm -rf $(LIB)
	rm -rf $(CROSS_CONF)
	rm -rf $(BINDIR)/dbus*
	rm -rf $(SBINDIR)/dbus*
	rm -rf $(INSTALL_DIR)/etc/dbus-1
	rm -rf $(DBUSLIBDIR)/libdbus*
	rm -rf $(DBUSLIBDIR)/dbus-1.0/*
	rm -rf $(INSTALL_DIR)/share/dbus-1
	rm -rf $(LOCALSTATEDIR)/lib/dbus
	rm -f $(INSTALL_DIR)/etc/init.d/dbus.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S61dbus


# The next line is a hint to to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

include $(BUILD_DIR)/make.common

# remove ld "--sysroot=" if musl (not GLIBC)
ifeq ($(strip $(BRCM_GLIBC)),)
CC_MESON := $(firstword $(CC))
else
CC_MESON := $(CC)
endif

# meson's cross-file [binaries] entries take either a single bare path or a
# TOML array of argv words; a multi-word command (e.g. "gcc --sysroot=... -pthread"
# from BRCM_USE_ALT_TOOLCHAIN=y) must NOT be emitted as one quoted string, or
# meson tries to exec the whole string as a literal filename and fails with
# "No such file or directory".
DBUS_EMPTY :=
DBUS_SPACE := $(DBUS_EMPTY) $(DBUS_EMPTY)
DBUS_COMMA := ,
CC_MESON_ARR := [$(subst $(DBUS_SPACE),$(DBUS_COMMA),$(foreach w,$(CC_MESON),'$(w)'))]
CXX_MESON_ARR := [$(subst $(DBUS_SPACE),$(DBUS_COMMA),$(foreach w,$(CXX),'$(w)'))]


MESON=$(HOSTTOOLS_DIR)/meson/meson
NINJA=$(HOSTTOOLS_DIR)/ninja/ninja
CROSS_CONF=$(CURR_DIR)/cross.conf
PREFIX = $(BCM_FSBUILD_DIR)/public

DBUS_MESON_OPTIONS=-Dprefix=$(PREFIX)/ \
	-Dapparmor=auto \
	-Dselinux=disabled -Dsystemd=disabled \
	-Ddoxygen_docs=disabled -Dmodular_tests=disabled -Dverbose_mode=false \
	-Dxml_docs=disabled -Dx11_autolaunch=disabled \
	-Dlibdir=$(PREFIX)/lib \
	-Dincludedir=$(PREFIX)/usr/include \
	-Dlibexecdir=$(PREFIX)/lib \
	-Dbindir=$(PREFIX)/usr/bin \
	-Dlocalstatedir=$(PREFIX)/var \
	-Druntime_dir=$(PREFIX)/var \
	-Ddbus_daemondir=$(INSTALL_DIR)/usr/sbin -Ddbus_user=admin \
	-Dsystem_socket=/var/run/dbus/system_bus_socket -Dsystem_pid_file=/var/run/dbus/pid \
	-Dc_args='$(BCM_BLT32_FLAGS) -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/usr/include -I$(BCM_FSBUILD_DIR)/public/include/expat' \
	-Dc_link_args='$(BCM_BLT32_FLAGS) -L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/gpl/lib -L$(INSTALL_DIR)/lib'

ifneq ($(strip $(BUILD_DBUS)),)
ifneq ($(strip $(BUILD_MODSW_EE)),)
conditional_build: buildBeepDbus
else
conditional_build: buildDbus
endif
else
conditional_build: 
	@echo "skipping $(LIB) (not configured)"
endif

$(CROSS_CONF): sanity_check
	@echo "Generate cross conf file..."
	@echo "[binaries]" > $(CROSS_CONF)
	@echo "c = $(CC_MESON_ARR)" >> $(CROSS_CONF)
	@echo "cpp = $(CXX_MESON_ARR)" >> $(CROSS_CONF)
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


# Beep with Dbus patch build
check_untar_patch_configure:$(CROSS_CONF)
	@if [ ! -e $(LIB)/_build ]; then \
	echo "Untarring original $(LIB) source, patch and configure"; \
	(tar xvf $(LIB).tar.xz 2> /dev/null || true); \
	echo "Applying patches to $(LIB)" ;\
	patch -p1 -b -N -s -d$(LIB) < $(LIB).patch ; \
	touch -c $(LIB)/meson.build; \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib:$(PREFIX)/lib/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(PREFIX)/lib/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	export CFLAGS="$(BCM_BLT32_FLAGS) -g"\ -O2\ -Wno-strict-aliasing\ -Wno-error=unused-parameter; \
	cd $(LIB); \
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); \
	$(MESON) setup --cross-file $(CROSS_CONF) $(DBUS_MESON_OPTIONS) _build; \
	fi

buildBeepDbus:check_untar_patch_configure
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); $(NINJA) -C $(LIB)/_build
	$(NINJA) -C $(LIB)/_build install

	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	mkdir -p $(DBUSLIBDIR)
	cp -d $(PREFIX)/lib/libd*.so* $(DBUSLIBDIR)
	mkdir -p $(BINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-monitor $(BINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-send $(BINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-uuidgen $(BINDIR)
	mkdir -p $(SBINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-daemon $(SBINDIR)

	echo "install brcm dbus system.conf"
	mkdir -p $(INSTALL_DIR)/share/dbus-1
	install -m 0644 system.conf $(INSTALL_DIR)/share/dbus-1/system.conf
	mkdir -p $(INSTALL_DIR)/etc/dbus-1
	install -m 0755 dbus.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S61dbus; ln -s ../init.d/dbus.sh S61dbus)


# DBUS only build without patch
check_untar_configure:$(CROSS_CONF)
	@if [ ! -e $(LIB)/_build ]; then \
	echo "Untarring original $(LIB) source and configure"; \
	(tar xvf $(LIB).tar.xz 2> /dev/null || true); \
	touch -c $(LIB)/meson.build; \
	export PKG_CONFIG_LIBDIR=$(PREFIX)/lib:$(PREFIX)/lib/lib; \
	export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(PREFIX)/lib/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig; \
	export CFLAGS="$(BCM_BLT32_FLAGS) -g"\ -O2\ -Wno-strict-aliasing\ -Wno-error=unused-parameter; \
	cd $(LIB); \
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); \
	$(MESON) setup --cross-file $(CROSS_CONF) $(DBUS_MESON_OPTIONS) _build; \
	fi 	

buildDbus:check_untar_configure
	export PATH=$(HOSTTOOLS_DIR)/ninja:$(PATH); $(NINJA) -C $(LIB)/_build
	$(NINJA) -C $(LIB)/_build install

	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	mkdir -p $(DBUSLIBDIR)
	cp -d $(PREFIX)/lib/libd*.so* $(DBUSLIBDIR)
	mkdir -p $(BINDIR)	
	cp -d $(PREFIX)/usr/bin/dbus-monitor $(BINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-send $(BINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-uuidgen $(BINDIR)
	mkdir -p $(SBINDIR)
	cp -d $(PREFIX)/usr/bin/dbus-daemon $(SBINDIR)

	echo "install brcm dbus system.conf"
	mkdir -p $(INSTALL_DIR)/share/dbus-1
	install -m 0644 system.conf $(INSTALL_DIR)/share/dbus-1/system.conf
	mkdir -p $(INSTALL_DIR)/etc/dbus-1
	install -m 0755 dbus.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S61dbus; ln -s ../init.d/dbus.sh S61dbus)


.PHONY: buildBeepDbus buildDbus check_untar_configure check_untar_patch_configure sanity_check conditional_build

