LIB := libcms_core.so

all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif

ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
include $(BUILD_DIR)/make.voice
endif


# BRCM_SUPPORTS_MULTIARCH_BUILD
ARCH                  := $(PROFILE_ARCH)
LOCAL_BUILD_SUBDIR    := objs/$(ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/lib$(BCM_INSTALL_SUFFIX_DIR)
HEADER_INSTALL_DIR    := $(BCM_FSBUILD_DIR)/private/include
ALLOWED_INCLUDE_PATHS := -I ../.. -I ../../linux -I ../../linux/device2 \
                         -I $(BCM_FSBUILD_DIR)/public/include \
                         -I $(BCM_FSBUILD_DIR)/private/include \
                         -I $(BCM_FSBUILD_DIR)/private/include/cms_core \
                         -I $(BUILD_DIR)/userspace/private/include  \
                         -I $(BUILD_DIR)/userspace/private/include/$(OALDIR)

#TODO: these should only include files in BCM_FSBUILD_DIR
#management.c needs cms_boardioctl.h, so we have to include these kernel header files
ALLOWED_INCLUDE_PATHS += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)  \
                         -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
                         -I$(INC_BRCMSHARED_PUB_PATH)/$(BRCM_BOARD)


ALLOWED_INCLUDE_PATHS += -I$(BUILD_DIR)/kernel/bcmkernel/include/uapi
ALLOWED_INCLUDE_PATHS += -I$(KERNEL_LINKS_DIR)

ifneq ($(strip $(BUILD_BRCM_CPEROUTER)),)
CFLAGS += -DSUPPORT_WIRELESS
ALLOWED_INCLUDE_PATHS += -I$(INC_BCMDRIVER_PATH)/include
endif

ifeq ($(BUILD_RDPA),y)
ALLOWED_INCLUDE_PATHS += $(INC_RDP_FLAGS)
endif

ifneq ($(strip $(BUILD_BRCM_UNFWLCFG)),)
  ALLOWED_INCLUDE_PATHS += -I$(BUILD_DIR)/userspace/private/libs/wlmdm/src
endif


ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib

export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export LIB_INSTALL_DIR HEADER_INSTALL_DIR
export BUILD_BRCM_UNFWLCFG
export BUILD_EPON_SDK_VOICE_OAM
export BUILD_TR69_PERIODIC_STATISTICS BUILD_DBUSREMOTE_TCP
export BUILD_OPENVSWITCH
export BUILD_DM_TR104_V2 BRCM_PKTCBL_SUPPORT
export BRCM_KERNEL_TEAM BRCM_KERNEL_BONDING
export BRCM_MULTIPLE_TR69C_SUPPORT
export BUILD_TC


ifneq ($(strip $(BUILD_HND_EAP)),)
	CFLAGS += -DBUILD_HND_EAP
endif

ifneq ($(strip $(BUILD_WLDATAELD)),)
	CFLAGS += -DBUILD_WLDATAELD
endif

ifneq ($(strip $(BUILD_SPDTEST)),)
CFLAGS += -DBRCM_SPDTEST
endif

ifeq ($(strip $(DISABLE_NOR_RAW_PARTITION)),y)
CFLAGS += -DDISABLE_NOR_RAW_PARTITION
endif

ifeq ($(BCM_PON),y)
CFLAGS += -DINIT_WAN_QUEUE_ON_LINKUP
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_63158_),)
CFLAGS += -DINIT_WAN_QUEUE_ON_LINKUP
endif

ifneq ($(strip $(SKIP_RTPOLICY)),)
CFLAGS += -DCONFIG_BCM_SKIP_RTPOLICY
endif

ifeq ($(strip $(BUILD_RDPACTL)),y)
CFLAGS += -DSUPPORT_RDPA
endif

ifeq ($(strip $(BCM_JUMBO_FRAME)),y)
CFLAGS += -DCONFIG_BCM_JUMBO_FRAME
endif

ifneq ($(strip $(BRCM_KERNEL_NF_NAT_ALG_FTP)),)
CFLAGS += -DSUPPORT_FTP
endif

ifneq ($(strip $(BRCM_KERNEL_NF_NAT_ALG_TFTP)),)
CFLAGS += -DSUPPORT_TFTP
endif

ifneq ($(strip $(BRCM_KERNEL_NF_NAT_ALG_H323)),)
CFLAGS += -DSUPPORT_H323
endif

ifneq ($(strip $(BUILD_DM_PURE181)),)
CUSTOM_CFLAGS += -DSUPPORT_IPSEC_OVER_LAN
endif

CFLAGS += $(SSP_TYP_COMPILER_OPTS) $(SSP_TYP_LIBS) $(SSP_LIB_INC)
BCM_LD_FLAGS += -L$(BCM_FSINSTALL_DIR)/lib $(SSP_TYP_LIBS)


# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)


ifneq ($(strip $(BUILD_BRCM_CMS)),)
COND_BUILD_CMS_CORE := 1
endif
ifneq ($(strip $(BUILD_DISTRIBUTED_MDM)),)
COND_BUILD_CMS_CORE := 1
endif


ifeq ($(strip $(COND_BUILD_CMS_CORE)),1)

conditional_build:
	mkdir -p $(LOCAL_BUILD_SUBDIR)/linux/device2
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f ../../Makefile install
	mkdir -p  $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_INSTALL_DIR)/$(LIB) $(FINAL_LIB_INSTALL_DIR)

else

conditional_build:
	@echo "Skipping $(LIB) (not configured)"

endif


clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)
	-mkdir -p $(LOCAL_BUILD_SUBDIR)
	-$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f ../../Makefile clean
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
