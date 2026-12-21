APP=pipewire-1.0.4

all install: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

export MESON=$(HOSTTOOLS_DIR)/meson/meson
export NINJA=$(HOSTTOOLS_DIR)/ninja/ninja
export PKG_CONFIG_PATH=$(BCM_FSBUILD_DIR)/public/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib64/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/usr/lib/pkgconfig:$(BCM_FSBUILD_DIR)/gpl/usr/lib/pkgconfig:$(BCM_FSINSTALL_DIR)/lib/pkgconfig:$(BCM_FSINSTALL_DIR)/lib64/pkgconfig:$(BCM_FSINSTALL_DIR)/usr/lib/pkgconfig
export PKG_CONFIG_LIBDIR=$(PKG_CONFIG_PATH)
export PKG_CONFIG_SYSROOT_DIR=/
export LINUX_VER_STR TOOLCHAIN_PREFIX
export PIPEWIRE_MESON_OPTIONS=-Dprefix=/ -Dc_args='-I$(BCM_FSINSTALL_DIR)/include -I$(BCM_FSINSTALL_DIR)/usr/include -I$(BCM_FSBUILD_DIR)/gpl/include -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/public/usr/include -I$(CURR_DIR)/$(APP)' -Dc_link_args='-L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/gpl/lib -L$(BCM_FSINSTALL_DIR)/lib -ltinfo'
export PIPEWIRE_PROJECT_OPTIONS=-Ddbus=disabled -Dsystemd=disabled -Ddocs=disabled -Dwireplumber:doc=disabled -Dwireplumber:tests=false
export CROSS_CONF=$(CURR_DIR)/cross.conf
export BUILD_DESTDIR=$(BCM_FSBUILD_DIR)/public
export INST_DESTDIR=$(BCM_FSINSTALL_DIR)

ifneq ($(strip $(BUILD_PIPEWIRE)),)
conditional_build: pipewire
else
conditional_build:
	@echo "skipping pipewire(not configured)"
endif

check_config: $(CROSS_CONF)

$(CROSS_CONF):
	@echo "Generate cross conf file..."
	@echo "[binaries]" > $(CROSS_CONF)
	@echo "cc = '$(CC)'" >> $(CROSS_CONF)
	@echo "cpp = '$(CXX)'" >> $(CROSS_CONF)
	@echo "ar = '$(AR)'" >> $(CROSS_CONF)
	@echo "strip = '$(STRIP)'" >> $(CROSS_CONF)
	@echo "pkg-config = '/usr/bin/pkg-config'" >> $(CROSS_CONF)
	@echo "cmake = '/usr/bin/cmake'" >> $(CROSS_CONF)
	@echo "gdbus-codegen = '/usr/bin/gdbus-codegen'" >> $(CROSS_CONF)
	@echo "glib-compile-resources = '/usr/bin/glib-compile-resources'" >> $(CROSS_CONF)
	@echo "glib-mkenums = '/usr/bin/glib-mkenums'" >> $(CROSS_CONF)
	@echo "glib-genmarshal = '/usr/bin/glib-genmarshal'" >> $(CROSS_CONF)
	@echo -e '\n' >> $(CROSS_CONF)
	@echo "[host_machine]" >> $(CROSS_CONF)
	@echo "system = 'linux'" >> $(CROSS_CONF)
	@echo "cpu_family = '$(USER_ARCH)'" >> $(CROSS_CONF)
	@echo "cpu= '$(KERNEL_ARCH)'" >> $(CROSS_CONF)
	@echo "endian = 'little'" >> $(CROSS_CONF)
	touch -c $(CROSS_CONF)

meson_config: check_config
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/init.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/rc3.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/pipewire
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/alsa/conf.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/wireplumber/main.lua.d
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/wireplumber/bluetooth.lua.d
	mkdir -p $(BCM_FSINSTALL_DIR)/usr/bin
	ln -sf /usr/bin/glib-compile-resources $(BCM_FSBUILD_DIR)/public/bin/glib-compile-resources
	ln -sf /usr/bin/glib-compile-schemas $(BCM_FSBUILD_DIR)/public/bin/glib-compile-schemas
	ln -sf /usr/bin/glib-mkenums $(BCM_FSBUILD_DIR)/public/bin/glib-mkenums
	ln -sf /usr/bin/glib-genmarshal $(BCM_FSBUILD_DIR)/public/bin/glib-genmarshal

pipewire: meson_config
	@echo "================ DEBUG INFO START ================"
	@echo "CC = $(CC)"
	@echo "dir CC = $(dir $(CC))"
	@echo "TOOLCHAIN_PREFIX = $(TOOLCHAIN_PREFIX)"
	@echo "PKG_CONFIG_PATH = $(PKG_CONFIG_PATH)"
	@echo "PKG_CONFIG_LIBDIR = $(PKG_CONFIG_LIBDIR)"
	@echo "PKG_CONFIG_SYSROOT_DIR = $(PKG_CONFIG_SYSROOT_DIR)"
	@echo "CROSS_CONF contents:"
	@cat $(CROSS_CONF) || true
	@echo "Searching for openssl.pc in $(BCM_FSBUILD_DIR):"
	@find $(BCM_FSBUILD_DIR) -name "openssl.pc" || true
	@echo "Testing cross pkg-config --cflags openssl:"
	@$(dir $(CC))pkg-config --cflags openssl || echo "Failed to run cross pkg-config"
	@echo "================ DEBUG INFO END ================"
	$(MAKE) -f Makefile install
ifeq ($(strip $(USER_ARCH)),aarch64)
	@sed 's/hw:MapleGrove/hw:MapleTree/g' config/pipewire.conf > $(BCM_FSINSTALL_DIR)/etc/pipewire/pipewire.conf
else
	install -m 666 config/pipewire.conf $(BCM_FSINSTALL_DIR)/etc/pipewire
endif
	install -m 666 config/client.conf $(BCM_FSINSTALL_DIR)/etc/pipewire
	install -m 666 config/client-rt.conf $(BCM_FSINSTALL_DIR)/etc/pipewire
	install -p -m 755 script/pipewire.sh $(BCM_FSINSTALL_DIR)/etc/init.d
	(cd $(BCM_FSINSTALL_DIR)/etc/rc3.d; rm -f S90pipewire; ln -s ../init.d/pipewire.sh S90pipewire;)
	(cd $(BCM_FSINSTALL_DIR)/etc/alsa/conf.d; rm -f *; cp $(BCM_FSBUILD_DIR)/public/share/alsa/alsa.conf.d/* ./ 2>/dev/null || true)

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	$(MAKE) -f Makefile clean
	rm -rf $(CROSS_CONF)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/alsa/conf.d
	rm -rf $(BCM_FSINSTALL_DIR)/etc/pipewire
	rm -rf $(BCM_FSINSTALL_DIR)/etc/wireplumber
	rm -f  $(BCM_FSINSTALL_DIR)/bin/pw-*
	rm -f  $(BCM_FSINSTALL_DIR)/bin/pipewire*
	rm -f  $(BCM_FSINSTALL_DIR)/etc/init.d/pipewire
	rm -f  $(BCM_FSINSTALL_DIR)/etc/rc3.d/S90pipewire

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

bcm_dorel_distclean: distclean
