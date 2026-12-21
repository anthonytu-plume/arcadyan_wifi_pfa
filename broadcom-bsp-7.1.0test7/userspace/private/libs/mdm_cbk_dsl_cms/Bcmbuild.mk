#
# This is a small stub directory to allow CMS builds to still work in the new
# BDK (git friendly) directory structure.
# CMS builds require mdm_cbk_dsl to be built before any MDM capable apps are built,
# so this directory ensures mdm_cbk_dsl is built first.  (In BDK, mdm_cbk_dsl
# is built after most of the MDM capable apps.)
#
LIB := libmdm_cbk_dsl.so

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH                  := $(PROFILE_ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/lib
export BUILD_DIR ARCH LIB_INSTALL_DIR
export BCM_PKGDIR

# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib


ifneq ($(strip $(BUILD_DSL)),)
ifneq ($(strip $(BUILD_BRCM_CMS)),)
COND_BUILD_CBK_DSL_CMS := 1
endif
endif


ifeq ($(strip $(COND_BUILD_CBK_DSL_CMS)),1)

conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p  $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_INSTALL_DIR)/$(LIB) $(FINAL_LIB_INSTALL_DIR)

else

conditional_build:
	@echo "skipping mdm_cbk_dsl_cms (not configured)"

clean:

endif


clean:
	$(MAKE) -f Makefile clean
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)


CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-$(MAKE) -f Makefile binaryonly_prepare


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
