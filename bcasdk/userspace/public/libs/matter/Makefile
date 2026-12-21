matter: conditional_build

PKG_SOURCE_VERSION := dda2252eb28440305c883d0204737dce5b3abe62
PKG_VERSION        := $(shell printf '%.8s' $(PKG_SOURCE_VERSION))

APP              := matter-netman-$(PKG_VERSION)
MATTER_TAR_XZ    := $(APP).tar.xz
MATTER_PATCH_DIR := ../brcm_patches

# The Matter SDK repo has a lot of sub-modules so the package download takes a long time
# Only 4 sub-modules are currently needed to build the network-manager example app under BDK/CMS
# We should limit the download to only those 4 required sub-modules
prepare_tarball:
	$(RM) $(MATTER_TAR_XZ) -r $(APP)
	git clone https://github.com/project-chip/connectedhomeip.git $(APP) && \
	(cd $(APP) && git checkout $(PKG_SOURCE_VERSION) && \
	git submodule update --init --recursive -- \
		third_party/pigweed/repo third_party/jsoncpp/repo third_party/nlassert/repo third_party/nlio/repo) && \
	TIMESTAMP=`cd $(APP) && git log -1 --format='@%ct'` && \
	$(RM) -r $(APP)/.git && \
	tar --numeric-owner --owner=0 --group=0 --mode=a-s --sort=name \
		$${TIMESTAMP:+--mtime="$$TIMESTAMP"} -c $(APP) | xz -zc -7e > $(MATTER_TAR_XZ) && \
	$(RM) -r $(APP)

CURR_DIR  := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


NINJA=$(HOSTTOOLS_DIR)/ninja/ninja

ifneq ($(strip $(BUILD_MATTER)),)

# General options
CONFIGURE_OPTIONS :=                    \
	--enable-recommended=no         \
	--enable-access-restrictions=no \
	--enable-wifi=no                \
	--enable-openthread=no          \
	--enable-network-layer-ble=no   \
	--enable-tracing-support=no

# Logging backend
CONFIGURE_OPTIONS += --logging-backend=syslog
CFLAGS += -DCHIP_SYSLOG_IDENT=\"matter\"

# Configuration / persistence
CONF_DIR:=/var/matter
CFLAGS += \
	-DCHIP_CONFIG_KVS_PATH=\"$(CONF_DIR)/chip_kvs.ini\" \
	-DFATCONFDIR=\"$(CONF_DIR)\" \
	-DSYSCONFDIR=\"$(CONF_DIR)\" \
	-DLOCALSTATEDIR=\"$(CONF_DIR)\"

# Device Information. Runtime information is configured by bootstrap.sh
OS_VERSION:=$(BRCM_VERSION).$(BRCM_RELEASE).$(BRCM_EXTRAVERSION)
CFLAGS += \
	-DCHIP_DEVICE_CONFIG_ENABLE_TEST_SETUP_PARAMS=0 \
	-DCHIP_DEVICE_CONFIG_DEVICE_SOFTWARE_VERSION_STRING=\"$(PKG_VERSION)@$(OS_VERSION)\" \
	-DCHIP_DEVICE_CONFIG_DEFAULT_DEVICE_HARDWARE_VERSION_STRING=\"\" \
	-DCHIP_DEVICE_CONFIG_DEVICE_VENDOR_NAME=\"Broadcom\" \
	-DCHIP_DEVICE_CONFIG_DEVICE_PRODUCT_NAME=\"\"

LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib
CXXFLAGS = $(CFLAGS) -I$(BCM_FSBUILD_DIR)/public/include

# The build environment contains host tools that can be shared between targets
CHIP_BUILD_ENV_DIR:=$(HOSTTOOLS_DIR)/chip-build-env
OUT_DIR:=$(CURR_DIR)/$(APP)/out/$(PROFILE_ARCH)

CONFIGURE_VARS :=              \
	CFLAGS="$(CFLAGS)"     \
	CXXFLAGS="$(CXXFLAGS)" \
	LDFLAGS="$(LDFLAGS)"

conditional_build: all
else
conditional_build:
	@echo "skipping Matter (not configured)"
endif

$(APP)/.untar: $(MATTER_TAR_XZ)
	tar -xvf $(MATTER_TAR_XZ); cd $(APP) && \
		(for p in $(MATTER_PATCH_DIR)/*.patch; do \
			patch -p1 -s < "$$p"; \
		done)
	touch $@
	echo "matter is untarred"

$(APP)/.bootstrap_done: $(APP)/.untar
	mkdir -p $(OUT_DIR) && cd $(OUT_DIR) && \
		export PATH=$(HOSTTOOLS_DIR)/ninja:$(HOSTTOOLS_DIR)/gn:$(PATH) && \
			$(CONFIGURE_VARS) $(CURR_DIR)/$(APP)/scripts/configure \
				--build-env-dir="$(CHIP_BUILD_ENV_DIR)" \
				--project=examples/network-manager-app/linux \
				--target=$(TOOLCHAIN_PREFIX) \
				$(CONFIGURE_OPTIONS)
	touch $@

all: $(APP)/.bootstrap_done
	$(NINJA) -C $(OUT_DIR) matter-network-manager-app
	$(INSTALL) $(OUT_DIR)/matter-network-manager-app $(INSTALL_DIR)/bin

clean:
	@-[ -d $(APP) ] && \
		$(RM) $(INSTALL_DIR)/bin/matter-network-manager-app && \
			$(RM) -r $(CHIP_BUILD_ENV_DIR) $(APP) ||:

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i
