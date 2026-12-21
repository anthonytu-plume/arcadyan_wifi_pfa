# OPTEE Makefile
OPTEE_VER := 4.10.0
OPTEE_TAR := optee_$(OPTEE_VER).tar.gz
OPTEE_DIR := optee_os-$(OPTEE_VER)
XTEST_DIR := apps/TA_XTEST
OPTEE_TEST := $(XTEST_DIR)/optee_test_$(OPTEE_VER).tar.gz
OPTEE_OUT := $(OPTEE_DIR)/out/arm-plat-bca
OPTEE_PTA := $(patsubst pta/%/,%,$(shell ls -d pta/*/))
OPTEE_PLATS := $(patsubst plat/%/,%,$(shell ls -d plat/*/))
OPTEE_DRV := $(patsubst drivers/%/,%,$(shell ls -d drivers/*/))
OPTEE_SCRIPT := $(shell find ./optee_os-$(OPTEE_VER)/[sc]* -name *.py)
PATH_TO_ENV := $(subst /,\/,$(shell which env))
OPTEE_CLIENT_EXPORT := $(BUILD_DIR)/userspace/public/libs/libteec/optee_client-$(OPTEE_VER)/libteec

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_63138_6846_6766_6764_6776_),)
OPTEE_ARCH := arm32
else
OPTEE_ARCH := arm64
endif

BUILD_PROFILE	:= $(BUILD_DIR)/targets/$(PROFILE)/$(PROFILE)
CONFIG_BRCM_SMC_SIZE := $(shell grep -q  BRCM_SMC_SIZE=32 $(BUILD_PROFILE) && echo 32 || \
	(grep -q  BRCM_SMC_SIZE=24 $(BUILD_PROFILE) && echo 24 || \
	(grep -q  BRCM_SMC_SIZE=16 $(BUILD_PROFILE) && echo 16 || \
	(grep -q BRCM_SMC_SIZE=8 $(BUILD_PROFILE) && echo 8 || \
	echo 64))))

OPTEE_BUILD_PARMS = PLATFORM=bca \
                    ARCH=arm \
                    PLATFORM_DIR=$(BRCM_CHIP) \
                    PLATFORM_FLAVOR=$(BRCM_CHIP) \
                    CROSS_COMPILE=$(KCROSS_COMPILE) \
                    CONFIG_BRCM_SMC_SIZE=$(CONFIG_BRCM_SMC_SIZE) \
                    TA_DEV_KIT_DIR=$(BUILD_DIR)/secureos/optee/$(OPTEE_OUT)/export-ta_$(OPTEE_ARCH)

OPTEE_APP_DIR  := $(OPTEE_DIR)/../apps/early_ta
OPTEE_APP_PATH := $(BUILD_DIR)/secureos/optee/$(OPTEE_APP_DIR)

OPENSSL_VER  := 3.5.0
OPENSSL_TAR  := openssl-$(OPENSSL_VER).tar.gz
OPENSSL_PATCH := openssl-$(OPENSSL_VER).patch
OPENSSL_DIR  := $(OPTEE_DIR)/lib/openssl-$(OPENSSL_VER)
OPENSSL_CONFIGURE_ARGS := linux-generic64 no-shared no-dso no-engine no-async \
                           no-sock no-dgram no-ui-console no-stdio no-threads \
                           no-secure-memory no-atexit no-tests no-apps no-docs \
                           no-deprecated --with-rand-seed=none

# Specify ALL the available TAs (NAME=UUID) here
OPTEE_TA_LIST := TA_HELLO=8aaaf200-2450-11e4-abe2-0002a5d5c51b  \
                 TA_SKS=8aaaf201-2450-11e4-abe2-0002a5d5c51b    \
                 TA_PKCS=fd02c9da-306c-48c7-a49c-bbd827ae86ee   \
                 TA_SOTP=d3df7b18-4c02-4051-b865-e31934353efd   \
                 TA_PQC=e8d26436-da9f-4aed-893e-5eedb625ff3f

# Locate the build PROFILE needed find TA config options
BUILD_PROFILE := $(BUILD_DIR)/targets/$(PROFILE)/$(PROFILE)
# Extract keys needed to Sign and verify loadable TA
TA_SIGN_KEY := $(subst $\",,$(lastword $(subst =, ,$(shell grep "TA_SIGNING_KEY" $(BUILD_PROFILE)))))
TA_PUB_KEY  := $(subst $\",,$(lastword $(subst =, ,$(shell grep "TA_PUBLIC_KEY" $(BUILD_PROFILE)))))
TA_ENC_KEY  := $(subst $\",,$(lastword $(subst =, ,$(shell grep "TA_ENCRYPT_KEY" $(BUILD_PROFILE)))))

# Check if OPTEE is build with secure boot
# Extract the flash option file from BCM_FLASH_LAYOUT_OPTIONS
FLASH_OPTION_NAME := $(shell \
	sed -n 's/^BCM_FLASH_LAYOUT_OPTIONS=//p' $(BUILD_PROFILE) | \
	tr -d '"' | cut -d',' -f1 \
)

FLASH_OPTION_FILE := $(BUILD_DIR)/bootloaders/build/configs/$(FLASH_OPTION_NAME).conf

SECURE_BOOT := $(if $(shell grep -Eq '^[[:space:]]*bcm_uboot_spl_secmode[[:space:]]*=' $(FLASH_OPTION_FILE) && echo yes),y)
ifeq ($(strip $(SECURE_BOOT)),y)
OPTEE_BUILD_PARMS += SECURE_BOOT=y
endif

# Smoke-test builds are allowed to keep using the in-tree example keys.
IS_SMOKE_BUILD := $(findstring smoke,$(FLASH_OPTION_FILE))
ifneq ($(IS_SMOKE_BUILD),)
OPTEE_BUILD_PARMS += IS_SMOKE_BUILD=y
endif

# Refuse to sign/verify TAs with the in-tree example keys once secure boot is
# enabled: those keys are committed in the depot and must never back a real
# chain of trust. Require a custom key from outside plat/plat-bca/.
ifeq ($(SECURE_BOOT),y)
ifeq ($(IS_SMOKE_BUILD),)
ifneq ($(filter plat/plat-bca/%,$(TA_SIGN_KEY)),)
$(error TA_SIGNING_KEY ("$(TA_SIGN_KEY)") must be a customized signing key)
endif
ifneq ($(filter plat/plat-bca/%,$(TA_PUB_KEY)),)
$(error TA_PUBLIC_KEY ("$(TA_PUB_KEY)") must be a customized public key)
endif
endif
endif

# Find the early TA that needs to be packaged with OPTEE binary.
OPTEE_EARLY_TA_NAME  := $(foreach ta,$(OPTEE_TA_LIST),$(if $(shell grep $(firstword $(subst =, ,$(ta)))=y $(BUILD_PROFILE)),$(firstword $(subst =, ,$(ta)))))
OPTEE_EARLY_TA_PATHS := $(foreach ta,$(OPTEE_TA_LIST),$(if $(shell grep $(firstword $(subst =, ,$(ta)))=y $(BUILD_PROFILE)),$(OPTEE_APP_PATH)/$(lastword $(subst =, ,$(ta))).stripped.elf))
# Find the external loadable TA that needs to be signed/copied into Linux filesystem.
OPTEE_USER_TA_LIST   := $(foreach ta,$(OPTEE_TA_LIST),$(if $(shell grep $(firstword $(subst =, ,$(ta)))=m $(BUILD_PROFILE)),$(ta)))
# Build xtest (host app + test TAs) only if the profile has TA_XTEST=m
OPTEE_XTEST          := $(shell grep -q "TA_XTEST=m" $(BUILD_PROFILE) && echo y)
# Check if we need to build PTA to link with the OPTEE kernel.
OPTEE_PSEUDO_TA      := $(shell grep TA_SOTP=y $(BUILD_PROFILE))
RNG_HW_SUPPORT       := $(shell grep -q BRCM_ARMTF_HW_RNG_ACCESS=y $(BUILD_PROFILE) && echo 1 || echo 0)
RNG_SMC_SUPPORT      := $(shell grep -q BRCM_SMC_HW_RNG_ACCESS=y $(BUILD_PROFILE) && echo 1 || echo 0)

ifneq ($(strip $(TA_ENC_KEY)),)
export TA_ENC_KEY
OPTEE_USER_TA_CFG    := CFG_WITH_USER_TA=y CFG_ENCRYPT_TA=y
else
OPTEE_USER_TA_CFG    := CFG_WITH_USER_TA=y
endif

Q := @
ifneq ($(strip $(VERBOSE)),)
Q :=
endif

.PHONY: all optee clean

all: tee.bin

include $(BUILD_DIR)/make.common

define list_early_ta
	$(shell echo "\"$(1)\"," >> plat/plat-bca/tee_version.h)
endef

ifeq ($(USER_ARCH_AARCH64),y)
LIB_CFG_PATH:=lib64/optee_armtz
else
LIB_CFG_PATH:=lib/optee_armtz
endif

$(OPTEE_DIR)/Makefile: $(OPTEE_TAR) optee_$(OPTEE_VER).patch Makefile
	$(Q)rm -rf $(OPTEE_DIR)
	@echo "Untarring source and overrides..."
	$(Q)tar xf $(OPTEE_TAR) 2> /dev/null
	@echo "Applying patches to OPTEE..."
	$(Q)patch -p1 -b -N -s -d$(OPTEE_DIR) < optee_$(OPTEE_VER).patch
	$(Q)for plat in $(OPTEE_PLATS); do \
		echo "Link platform $${plat}" ;\
		ln -s ../../../../plat/$${plat} $(OPTEE_DIR)/core/arch/arm/$${plat} ; \
	done
	@echo "Replacing to env path inside python script..."
	$(Q)for script in $(OPTEE_SCRIPT); do \
		sed -i 's/\/usr\/bin\/env/$(PATH_TO_ENV)/g' $${script} ; \
	done
	@echo "Adding drivers: $(OPTEE_DRV)"
	$(Q)echo "subdirs-y += $(addprefix ../../../drivers/,$(OPTEE_DRV))" >> $(OPTEE_DIR)/core/drivers/sub.mk
	mkdir -p $(BUILD_DIR)/secureos/optee/apps/TA_PKCS
	cp $(TA_SIGN_KEY) $(OPTEE_DIR)/keys/default.pem
ifneq ($(OPTEE_PSEUDO_TA),)
	@echo "Adding pta: $(OPTEE_PTA)"
	$(Q)echo "subdirs-y += $(addprefix ../../../pta/,$(OPTEE_PTA))" >> $(OPTEE_DIR)/core/pta/sub.mk
endif
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_63138_),)
	cp $(OPTEE_DIR)/../plat/plat-bca/bcm63138/arm32_sysreg.txt $(OPTEE_DIR)/core/arch/arm/kernel/arm32_sysreg.txt
endif
	$(Q)touch $@


$(OPENSSL_DIR)/crypto/params_idx.c: $(OPENSSL_TAR) $(OPENSSL_PATCH) $(OPTEE_DIR)/Makefile
	$(Q)rm -rf $(OPENSSL_DIR)
	@echo "Untarring OpenSSL source..."
	$(Q)tar xf $(OPENSSL_TAR) -C $(OPTEE_DIR)/lib
	@echo "Applying patches to OpenSSL..."
	$(Q)patch -p1 -N -s -d$(OPENSSL_DIR) < $(OPENSSL_PATCH)
	@echo "Configuring OpenSSL for OP-TEE TA build..."
	$(Q)cd $(OPENSSL_DIR) && ./Configure $(OPENSSL_CONFIGURE_ARGS)
	@echo "Generating OpenSSL build headers/sources..."
	$(Q)$(MAKE) -C $(OPENSSL_DIR) build_generated


optee: $(OPTEE_DIR)/Makefile $(OPENSSL_DIR)/crypto/params_idx.c
	$(Q)$(MAKE) -C $(OPTEE_DIR) $(OPTEE_BUILD_PARMS) RNG_HW=$(RNG_HW_SUPPORT) RNG_SMC=$(RNG_SMC_SUPPORT) TA_PUB_KEY=$(TA_PUB_KEY) CFG_EARLY_TA=y ta_dev_kit
ifneq ($(OPTEE_EARLY_TA_NAME),)
# Create a directory to keep all the early TAs
	$(Q)rm -fr $(OPTEE_APP_DIR)
	$(Q)mkdir $(OPTEE_APP_DIR)
# Build all the early TAs
	for ta in $(OPTEE_EARLY_TA_NAME); do \
		if [[ $$ta == "TA_PKCS" ]]; then \
			cp $(BUILD_DIR)/secureos/optee/$(OPTEE_DIR)/out/arm-plat-bca/ta/pkcs11/fd02c9da-306c* $(BUILD_DIR)/secureos/optee/apps/TA_PKCS; \
		else \
			$(MAKE) -C $(OPTEE_DIR)/../apps/$$ta $(OPTEE_BUILD_PARMS) TA_PUB_KEY=$(TA_PUB_KEY) CFG_EARLY_TA=y; \
		fi; \
		cp -f $(OPTEE_DIR)/../apps/$$ta/*.stripped.elf $(OPTEE_APP_DIR); \
	done;
# List the early TA added to the OPTEE
	$(shell echo "char optee_version[] = \"$(OPTEE_VER)\";" > plat/plat-bca/tee_version.h)
	$(shell echo "#define LOG_EARLY_TA 1" >> plat/plat-bca/tee_version.h)
	$(shell echo "const char *optee_early_ta[] = {"  >> plat/plat-bca/tee_version.h)
	$(foreach ta,$(OPTEE_EARLY_TA_NAME), $(call list_early_ta,$(ta)))
	$(shell echo "\"\"};" >> plat/plat-bca/tee_version.h)
endif
# Pack all the early TAs at the end of the final image
	$(Q)$(MAKE) -C $(OPTEE_DIR) $(OPTEE_BUILD_PARMS) RNG_HW=$(RNG_HW_SUPPORT) RNG_SMC=$(RNG_SMC_SUPPORT) TA_PUB_KEY=$(TA_PUB_KEY) EARLY_TA_PATHS="$(OPTEE_EARLY_TA_PATHS)"
ifneq ($(strip $(OPTEE_USER_TA_LIST)),)
# Create "optee_armtz" directory to install USER TA
	rm -fr $(INSTALL_DIR)/$(LIB_CFG_PATH)
	mkdir -p $(INSTALL_DIR)/$(LIB_CFG_PATH)
endif


# Targets to make USER TA
$(OPTEE_TA_LIST) : optee
ifneq ($(strip $(OPTEE_USER_TA_LIST)),)
	if [[ $(firstword $(subst =, ,$@)) == "TA_PKCS" ]]; then \
		cp $(BUILD_DIR)/secureos/optee/$(OPTEE_DIR)/out/arm-plat-bca/ta/pkcs11/fd02c9da-306c* $(BUILD_DIR)/secureos/optee/apps/TA_PKCS; \
	else \
		$(MAKE) -C $(OPTEE_DIR)/../apps/$(firstword $(subst =, ,$@)) $(OPTEE_BUILD_PARMS) $(OPTEE_USER_TA_CFG) TA_PUB_KEY=$(TA_PUB_KEY); \
	fi

	cp $(OPTEE_DIR)/../apps/$(firstword $(subst =, ,$@))/$(lastword $(subst =, ,$@)).ta $(INSTALL_DIR)/$(LIB_CFG_PATH)
endif

$(XTEST_DIR)/Makefile: $(OPTEE_TEST)
	@echo "Untarring optee_test into $(XTEST_DIR)..."
	$(Q)mkdir -p $(XTEST_DIR)
	$(Q)tar xf $(OPTEE_TEST) -C $(XTEST_DIR) --strip-components=1
	$(Q)sed -i 's|-I$$(TA_DEV_KIT_DIR)/host_include|-idirafter $$(TA_DEV_KIT_DIR)/host_include|' $(XTEST_DIR)/host/xtest/Makefile
	$(Q)touch $@

ta_xtest: optee $(XTEST_DIR)/Makefile
	# Build xtest TAs
	mkdir -p $(INSTALL_DIR)/$(LIB_CFG_PATH)
	$(MAKE) -C $(OPTEE_DIR)/../$(XTEST_DIR)/ta  $(OPTEE_BUILD_PARMS) $(OPTEE_USER_TA_CFG) TA_PUB_KEY=$(TA_PUB_KEY) O=$(INSTALL_DIR)/$(LIB_CFG_PATH)
	find $(INSTALL_DIR)/$(LIB_CFG_PATH)/ta -name "*.ta" -type f -exec mv {} $(INSTALL_DIR)/$(LIB_CFG_PATH)/ \;
	rm -rf $(INSTALL_DIR)/$(LIB_CFG_PATH)/ta
	# Build xtest client app
	mkdir -p $(OPTEE_CLIENT_EXPORT)/lib
	cp $(OPTEE_CLIENT_EXPORT)/../out/libteec/lib* $(OPTEE_CLIENT_EXPORT)/lib
	$(MAKE) -C $(OPTEE_DIR)/../$(XTEST_DIR)/host/xtest WITH_OPENSSL=n CFG_GP_SOCKETS=n OPTEE_CLIENT_EXPORT=$(OPTEE_CLIENT_EXPORT) $(OPTEE_BUILD_PARMS) O=./out
	@cp $(OPTEE_DIR)/../$(XTEST_DIR)/host/xtest/out/xtest/xtest $(INSTALL_DIR)/bin/

tee.bin: optee $(OPTEE_USER_TA_LIST) $(if $(OPTEE_XTEST),ta_xtest)
	$(Q)install -m 0644 $(OPTEE_OUT)/core/tee.bin tee.bin
	$(Q)install -m 0644 $(OPTEE_OUT)/core/tee.elf tee.elf

clean:
	if [ -d $(OPTEE_DIR) ]; then \
		for ta in $(OPTEE_EARLY_TA_NAME); do \
			if [[ $$ta != "TA_PKCS" ]]; then \
				$(MAKE) -C $(OPTEE_DIR)/../apps/$$ta $(OPTEE_BUILD_PARMS) clean; \
			fi; \
		done; \
		[ ! -d $(XTEST_DIR)/ta ] || $(MAKE) -C $(OPTEE_DIR)/../$(XTEST_DIR)/ta $(OPTEE_BUILD_PARMS) O=$(INSTALL_DIR)/$(LIB_CFG_PATH) clean; \
		[ ! -d $(XTEST_DIR)/host/xtest ] || $(MAKE) -C $(OPTEE_DIR)/../$(XTEST_DIR)/host/xtest $(OPTEE_BUILD_PARMS) O=./out clean; \
		$(INSTALL_DIR)/bin/xtest; \
		find $(XTEST_DIR) -mindepth 1 -maxdepth 1 ! -name '.*' ! -name '$(notdir $(OPTEE_TEST))' -exec rm -rf {} +; \
		$(MAKE) -C $(OPTEE_DIR) $(OPTEE_BUILD_PARMS) clean; \
		find . -type f -name "*.[ado]" \
			-o -name "*.bin" \
			-o -name "*.elf" \
			-o -name "*.cmd" \
			-o -name "*.map" \
			-o -name "*.dmp" \
			-o -name "*.ta" \
			-o -name "*.lds" \
			| xargs rm -f; \
		rm -f $(BUILD_DIR)/secureos/optee/*.lz; \
		rm -f $(TARGET_BOOTFS)/optee.dtb; \
		rm -fr $(INSTALL_DIR)/lib/optee_armtz; \
	fi
	rm -f plat/plat-bca/tee_version.h
	rm -fr $(BUILD_DIR)/secureos/optee/apps/TA_PKCS
distclean: clean
	@rm -rf $(OPTEE_DIR)
