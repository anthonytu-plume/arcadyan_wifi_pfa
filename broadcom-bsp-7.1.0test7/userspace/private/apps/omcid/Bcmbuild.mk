EXE    := omcid

all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
# Old way: infer location of make.common based on pwd.
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
else
# New Modular Build way: EXT_BUILD_DIR must be set.
# Also point BUILD_DIR to EXT_BUILD_DIR
BUILD_DIR := $(EXT_BUILD_DIR)
include $(EXT_BUILD_DIR)/make.common
endif


ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
EID_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/etc/cms_entity_info.d
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/public/include \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include \
                         -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/cmninc \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/core/inc \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/core/db \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/core/handler \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/core/onudata \
                         -I$(BUILD_DIR)/userspace/private/libs/omcisdk/pal \
                         -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
                         -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
                         -I$(KERNEL_LINKS_DIR) \
                         $(INC_RDP_FLAGS)

ALLOWED_LIB_DIRS := /lib:/public/lib:/private/lib
LIB_RPATH = $(INSTALL_DIR)$(subst :,:$(INSTALL_DIR),$(ALLOWED_LIB_DIRS))

export ARCH CFLAGS BCM_LD_FLAGS BCM_LIB_PATH BCM_RPATH_LINK_OPTION
export EXE_INSTALL_DIR


EID_FILE = eid_bcm_omcid.txt

BCM_CTL_LIBS = -lgponctl -lethswctl -lethctl -lbcmipc -lwanconf
BCM_CTL_LIBS += -lbridgeutil -ltmctl -ljson-c -lrdpactl -lbdmf -lponsys -lmaclimit

CFLAGS += -DBUILD_BCMIPC
# CFLAGS += -DOMCID_MASK_INSTANCE_SET
# CFLAGS += -DOMCID_DISABLE_RESPONSE

ifneq ($(strip $(BRCM_MINIGW)),)
CFLAGS += -DCONFIG_BRCM_MINIGW
endif

CFLAGS += $(SSP_TYP_COMPILER_OPTS)

ifneq ($(strip $(BUILD_MCAST_SNOOP)),)
BCM_CTL_LIBS += -lbcmmcast
endif
ifneq ($(strip $(BUILD_EPONCTL)),)
BCM_CTL_LIBS += -leponctl
endif

ifneq ($(strip $(BUILD_FCCTL)),)
BCM_CTL_LIBS += -lfcctl
endif

# OpenSSL
ifneq ($(strip $(BUILD_OMCI_AUTH)),)
CFLAGS += -DBUILD_OMCI_AUTH
BCM_CTL_LIBS += -lcrypto
# TODO: To be deleted once OPENWRT has supported openssl v3.
ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
DEVKIT := $(shell echo $(OPENWRT_TAGVER))
$(info DEVKIT = $(DEVKIT))
ifneq ($(filter v23% v24%,$(strip $(DEVKIT))),)
$(info "openwrt v23.05.x use OpenSSL 3.0.12, v24.10.x use OpenSSL-3.0.18")
else
$(info "openwrt version eg v22 or v21 which use old OpenSSL 1.1.1.x")
CFLAGS += -DBUILD_OLD_OPENSSL_VER1
endif
endif
endif

# Enable ENABLE_OMCID_VPD if BUILD_GDBSERVER is not defined
ifeq ($(strip $(BUILD_GDBSERVER)),)
CFLAGS += -DENABLE_OMCID_VPD
endif

ifneq ($(strip $(BUILD_BRCM_CMS))$(strip $(BUILD_BRCM_BDK)),)
ifneq ($(strip $(BUILD_BRCM_CMS)),)
CMS_LIBS = $(CMS_CORE_LIBS)
CMS_LIBS += -lcms_msg
endif
ifneq ($(strip $(BUILD_BRCM_BDK)),)
CMS_LIBS += -lcms_msg
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))
COMPONENT_LIBS = -lmdm_cbk_gpon
endif
else
# The standalone OMCI needs flags from CMS_COMPILE_FLAGS
CFLAGS += $(CMS_COMPILE_FLAGS)
endif

export BCM_FLASH_LIBS
export CMS_COMMON_LIBS BCM_CTL_LIBS COMPONENT_LIBS CMS_LIBS MDM_CORE_LIBS
export CFLAGS EID_FILE


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)
FINAL_EID_INSTALL_DIR := $(INSTALL_DIR)/etc/cms_entity_info.d


ifneq ($(strip $(BUILD_OMCI)),)
COND_BUILD_OMCID := 1
endif


ifneq ($(strip $(BUILD_BRCM_CMS)),)
OMCID_INSTALL := omci_cms_settings_install
OMCID_CLEAN := omci_cms_settings_clean
else
OMCID_INSTALL := omci_exe_install
OMCID_CLEAN := omci_exe_clean
endif


omci_exe_install:
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)

omci_cms_settings_install: omci_exe_install
	mkdir -p $(FINAL_EID_INSTALL_DIR)
	install -p -m 444 -t $(FINAL_EID_INSTALL_DIR) $(addprefix $(EID_INSTALL_DIR)/,$(EID_FILE))

omci_exe_clean:
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs

omci_cms_settings_clean: omci_exe_clean
	rm -f $(addprefix $(FINAL_EID_INSTALL_DIR)/,$(EID_FILE))


ifeq ($(strip $(COND_BUILD_OMCID)),1)

conditional_build: $(OMCID_INSTALL)

else

conditional_build:
	@echo "Skipping $(EXE) (not configured)"

endif


clean: $(OMCID_CLEAN)


CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	rm -rf objs


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
