# TEE Supplicant makefile
OPTEE_VER := 4.10.0
OPTEE_TAR := optee_$(OPTEE_VER).tar.gz
OPTEE_DIR := optee_client-$(OPTEE_VER)
OPTEE_OUT := $(OPTEE_DIR)/out/

all: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ifeq ($(strip $(BCM_OPTEE)),y)
conditional_build: tee-supplicant
clean: tee_supplicant_clean
else
conditional_build clean: ;
endif

ifeq ($(USER_ARCH_AARCH64),y)
LIB_CFG_PATH:=CFG_TEE_CLIENT_LOAD_PATH=/lib64
else
LIB_CFG_PATH:=CFG_TEE_CLIENT_LOAD_PATH=/lib
endif

$(OPTEE_DIR)/Makefile: $(OPTEE_TAR)
	@rm -rf $(OPTEE_DIR)
	@echo "Untarring source and overrides..."
	@tar xkf $(OPTEE_TAR) 2> /dev/null || true
	@patch -p1 -b -N -s -d optee_client-$(OPTEE_VER) < optee_$(OPTEE_VER).patch

tee-supplicant: $(OPTEE_DIR)/Makefile
	$(MAKE) -C $(OPTEE_DIR) build-tee-supplicant RPMB_EMU=0 CFG_TEE_FS_PARENT_PATH=/data/tee $(LIB_CFG_PATH)
	@cp $(OPTEE_OUT)/tee-supplicant/tee-supplicant $(INSTALL_DIR)/bin/

tee_supplicant_clean:
	$(MAKE) -C $(OPTEE_DIR) clean
	-@rm -f $(INSTALL_DIR)/bin/tee-supplicant

bcm_dorel_distclean: distclean

distclean:
#	-rm -rf $(OPTEE_DIR)

