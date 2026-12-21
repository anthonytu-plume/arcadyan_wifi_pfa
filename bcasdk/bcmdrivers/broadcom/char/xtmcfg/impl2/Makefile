# File: bcmdrivers/char/xtmcfg/bcm963xx/Makefile
#
# Makefile for the BCM63xx bcmxtmcfg driver.
#

obj-$(CONFIG_BCM_XTMCFG) += bcmxtmcfg.o
bcmxtmcfg-objs := xtmcfgdrv.o xtmcfgmain.o xtmprocessor.o xtminterface.o xtmconnection.o xtmoamhandler.o xtmoslinux.o xtmasmhandler.o xtmautosense.o

ccflags-y += ${DSL_XTM_SAR_TX_RX_IUDMA_631XX_DEFINES}

ccflags-y += -DCONFIG_$(BRCM_CHIP) -fno-exceptions -fno-rtti -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) -I$(INC_ADSLDRV_PATH)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
ccflags-y += -Werror -Wfatal-errors
#ccflags-y += -g

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63268_63138_63381_63148_63158_63178_63146_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DCONFIG_VDSL_SUPPORTED
endif

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63158_63146_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DXTM_PORT_SHAPING
endif

# BCM6315X following feature is disabled by default. Please consult with BRCM
# before enabling the following switch. Also this switch can be enabled only
# for experimental purposes. Refer to 6315X errata for further details on the
# port shaping support.
ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63138_63148_63158_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DDXTM_BOND_24HDR
endif


ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63158_),_$(strip $(BRCM_CHIP))_)

#Disabled by default due to accuracy issues. HW Errata.
ccflags-y += -DDXTM_6315X_GFAST_PORT_SHAPING_SUPPORTED

#Disabled by default.
EXTRA_CFLAGS += -DDXTM_SAR_LBPK

#Following flag is DISABLED for now. Enable it when ready/qualified for regression. This flag removes limitation for 63158 performance with shapers.
ccflags-y += -DDXTM_6315X_FIXED_MAX_PORT_SHAPING

endif

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63146_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DHW_PTM_TX_BONDING

#HW Flush is undefined. HW_Flush with Tx Reset is UNDEFINED. (Update HW Jira Ref - Ongoing investigation for now)
ccflags-y += -DDHW_SAR_FLUSH -DDHW_SAR_FLUSH_TX_RST
endif

ccflags-y += ${BUILD_DSL_FLAGS}

ifeq ($(strip $(BRCM_DRIVER_ADSL)),)
ccflags-y += -DNO_XDSL_MODULE
endif

ccflags-y += -fno-store-merging

# no-rtti is not applicable to c files
STRIP_FROM_C := -fno-rtti

# Some compiler flags which are defined at the top level Makefile are not
# applicable to C++ files.  Filter them out to avoid warnings.  This is a
# brute force approach, but is safer than modifying the top level Makefiles.
STRIP_FROM_CPP := -Wstrict-prototypes -Werror-implicit-function-declaration \
                  -Wdeclaration-after-statement -Wno-pointer-sign -std=gnu89 -std=gnu90 \
                  -std=gnu11

CFLAGS_REMOVE_xtmcfgdrv.o := $(STRIP_FROM_C)
CFLAGS_REMOVE_xtmoslinux.o := $(STRIP_FROM_C)
CFLAGS_REMOVE_xtmcfgmain.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtmprocessor.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtminterface.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtmconnection.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtmoamhandler.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtmasmhandler.o := $(STRIP_FROM_CPP)
CFLAGS_REMOVE_xtmautosense.o := $(STRIP_FROM_CPP)

#this is a work around for cpp files since 
CFLAGS_xtmasmhandler.o := -D__STDC_VERSION__=201710L
CFLAGS_xtmautosense.o := -D__STDC_VERSION__=201710L
CFLAGS_xtmcfgmain.o := -D__STDC_VERSION__=201710L
CFLAGS_xtmconnection.o := -D__STDC_VERSION__=201710L
CFLAGS_xtminterface.o := -D__STDC_VERSION__=201710L
CFLAGS_xtmoamhandler.o := -D__STDC_VERSION__=201710L
CFLAGS_xtmprocessor.o := -D__STDC_VERSION__=201710L


clean:
	rm -f core *.o *.a *.s

