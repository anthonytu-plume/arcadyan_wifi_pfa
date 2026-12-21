LIB := libeponsdk.so

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
include $(BUILD_DIR)/make.voice
endif


# BRCM_SUPPORTS_MULTIARCH_BUILD
ARCH                  := $(PROFILE_ARCH)
LOCAL_BUILD_SUBDIR    := objs/$(ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/lib$(BCM_INSTALL_SUFFIX_DIR)
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/private/include
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BCM_FSBUILD_DIR)/public/include \
                         -I $(BCM_FSBUILD_DIR)/private/include \
                         -I $(BCM_FSBUILD_DIR)/private/include/cms_core \
                         -I $(BUILD_DIR)/userspace/private/include  \
                         -I $(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BCM_FSBUILD_DIR)/kernel/$(USER_ARCH)/include \
                         -I$(INC_BCMDRIVER_PATH)/include \
                         -I$(BCM_FSBUILD_DIR)/shared/opensource/include/$(BRCM_BOARD) \
                         -I$(PROJECT_DIR)/target/bdmf/framework

ifneq ($(strip $(BUILD_RDPACTL)),)
ALLOWED_INCLUDE_PATHS += -I$(BUILD_DIR)/rdp/drivers/rdpa_gpl/include/ \
                         -I$(PROJECT_DIR)/target/bdmf/system \
                         -I$(PROJECT_DIR)/target/bdmf/system/sim \
                         -I$(BUILD_DIR)/rdp/firmware/common \
                         -I$(PROJECT_DIR)/target/rdpa_user \
                         -I$(PROJECT_DIR)/target/rdpa_user/include \
                         -I$(PROJECT_DIR)/target/rdpa_user/include/autogen/autogen 
endif


export ARCH CFLAGS LIB_INSTALL_DIR HEADER_INSTALL_DIR 
export BUILD_RDPACTL BUILD_VLANSUBIF_LINUX_STD \
       CLOCK_TRANSPORT CMS_COMPILE_FLAGS BUILD_BRCM_CMS BUILD_BRCM_BDK \
       CTC_OAM_BUILD DPOE_OAM_IMPL1_BUILD DPOE_OAM_STUB_BUILD DO_BUILD_OPENSSL RDK_BUILD BUILD_LIBCJSON

# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_EPON_SDK)),)
conditional_build:
	mkdir -p $(LOCAL_BUILD_SUBDIR)
	find $(LOCAL_BUILD_SUBDIR) \( -name "*.h" -o -name "*.c" \) -exec unlink {} \;
	find $(CURR_DIR) \( -name "*.c" -o -name "*.h" \) -type f -exec ln -s {} $(LOCAL_BUILD_SUBDIR) \;
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f ../../Makefile install
	mkdir -p  $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_INSTALL_DIR)/$(LIB) $(FINAL_LIB_INSTALL_DIR)
else
conditional_build:
	@echo "Skipping $(LIB) (not configured)"
endif


clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)
	-if [ -d $(LOCAL_BUILD_SUBDIR) ]; then \
		$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f ../../Makefile clean;  \
	fi
	rm -rf objs


CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

save_binaries:
ifneq ($(wildcard objs/$(ARCH)),)
	-$(MAKE) -C objs/$(ARCH) -f ../../Makefile ARCH=$(ARCH) save_binaries
endif

delete_source: save_binaries
	-$(MAKE) -f Makefile delete_source
	rm -rf objs


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
