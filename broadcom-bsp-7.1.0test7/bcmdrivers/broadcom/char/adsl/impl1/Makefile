# File: bcmdrivers/char/bcm963xx/adsl/Makefile
#
# Makefile for the BCM63xx ADSL connection driver.
#
#***********************************************************************
#
#  Copyright (c) 2006-2012  Broadcom Corporation
#  All Rights Reserved
#
# <:label-BRCM:2012:proprietary:standard
#
#  This program is the proprietary software of Broadcom and/or its
#  licensors, and may only be used, duplicated, modified or distributed pursuant
#  to the terms and conditions of a separate, written license agreement executed
#  between you and Broadcom (an "Authorized License").  Except as set forth in
#  an Authorized License, Broadcom grants no license (express or implied), right
#  to use, or waiver of any kind with respect to the Software, and Broadcom
#  expressly reserves all rights in and to the Software and all intellectual
#  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
#  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
#  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
#
#  Except as expressly set forth in the Authorized License,
#
#  1. This program, including its structure, sequence and organization,
#     constitutes the valuable trade secrets of Broadcom, and you shall use
#     all reasonable efforts to protect the confidentiality thereof, and to
#     use this information only in connection with your use of Broadcom
#     integrated circuit products.
#
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#     PERFORMANCE OF THE SOFTWARE.
#
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#     LIMITED REMEDY.
# :>
#
#***********************************************************************/

obj-$(CONFIG_BCM_ADSL) += adsldd.o

softdsl-objs += softdsl/SoftDslFrame.o softdsl/HdlcFramer.o softdsl/HdlcByte.o softdsl/G997.o
softdsl-objs += softdsl/Flatten.o softdsl/DslFramer.o softdsl/AdslMibObj.o softdsl/AdslMib.o softdsl/G992p3OvhMsg.o

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63138_63148_63158_63178_63146_),_$(strip $(BRCM_CHIP))_)
softdsl-objs += softdsl/BlockUtil.o
else
softdsl-objs += softdsl/BlockShortMove.o softdsl/BlockLongMove.o softdsl/BlockByteMove.o softdsl/BlockByteFill.o softdsl/ASSERT_SIZE.o
endif

adsldd-objs += adsl.o AdslCore.o AdslCoreFrame.o BcmAdslCore.o
adsldd-objs += $(softdsl-objs)

ccflags-y += -I$(KERNEL_DIR)/include/linux


ifeq "$(BRCM_PHY_CO)" "y"
adsldd-objs += hmimsg/Core.o hmimsg/LineMgr.o hmimsg/bcm_hmiLineMsg.o hmimsg/bcm_DrvXface.o hmimsg/bcm_layout.o
ccflags-y += -DBCM_PACKING_ATTRIBUTE=""
ccflags-y += -DSUPPORT_HMI
endif

ifeq "$(CONFIG_OS)" "OSNONE"
ADSL_PHY_MODE = nofile
ccflags-y += -D_NOOS
adsldd-objs += adsldrv_noos.o BcmAdslDiagNone.o BcmOs_None.o
else
adsldd-objs += adsldrv.o BcmAdslDiagCommon.o BcmAdslDiagLinux.o BcmOs.o AdslFile.o
ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_6368_63268_63381_63138_63148_63158_63178_63146_),_$(strip $(BRCM_CHIP))_)
ifneq "$(BRCM_PHY_CO)" "y"
adsldd-objs += BcmXdslVectLinux.o
endif
endif
endif

#ccflags-y += -DSUPPORT_PHY_BIN_FROM_TMP
#ccflags-y += -g3

# Set only when building test images
#BRCM_xDSL_GDB_SUPPORT=y

ifeq "$(BRCM_xDSL_GDB_SUPPORT)" "y"

ifeq "$(findstring 63146,$(BRCM_CHIP))" ""
adsldd-objs += BcmAdslGdbStub.o
else
adsldd-objs += BcmAdslArmGdbStub.o
endif

ccflags-y += -DSUPPORT_XDSLDRV_GDB
endif

ifeq "$(BRCM_IKOS)" "y"
CONFIG_PARSER_ENABLE = y
ADSL_PHY_MODE = nofile
#ccflags-y += -DXDSL_DRV_STATUS_POLLING
ccflags-y += -DXDSLDRV_ENABLE_MIBPRINT
endif

ifeq ($(strip $(BRCM_DRIVER_XTM)),)
ccflags-y += -DNO_XTM_MODULE
endif

ifeq "$(CONFIG_PARSER_ENABLE)" "y"
adsldd-objs += softdsl/StatusParser.o softdsl/DiagsCommon.o
ccflags-y += -DXDSLDRV_ENABLE_PARSER
endif

ifneq "$(BRCM_VERSION)" "3"
ifneq "$(CONFIG_PARSER_ENABLE)" "y"
ccflags-y += -Werror -Wfatal-errors # NEW_FORBID_WARNINGS
endif
endif

ifeq "$(BRCM_PHY_BONDING)" "y"
ccflags-y += -DSUPPORT_DSL_BONDING
endif

ifeq "$(BRCM_PHY_BONDING5B)" "y"
ccflags-y += -DSUPPORT_DSL_BONDING5B
endif

ifeq "$(BRCM_PHY_BONDING_C0)" "y"
ccflags-y += -DSUPPORT_DSL_BONDING_C0
endif

ifeq "$(BRCM_MULTI_PHY)" "y"
ccflags-y += -DSUPPORT_MULTI_PHY
endif

ifeq "$(BUILD_DSL_SELT_TEST)" "y"
ccflags-y += -DSUPPORT_SELT
endif

ifeq "$(BRCM_DSL_PHY_BAS)" "y"
ccflags-y += -DSUPPORT_BAS_DSL
endif

ifeq "$(ADSL_PHY_MODE)" "file"
ccflags-y += -DADSL_PHY_FILE
endif

ifeq "$(BRCM_CHIP)" "6338"
BRCM_CHIP=6348
endif
ifeq "$(BRCM_CHIP)" "6358"
BRCM_CHIP=6348
endif

ifeq "$(BRCM_CHIP)" "6328"
BRCM_CHIP=6362
endif

ifeq ($(strip $(BRCM_NTR_SUPPORT)),1)
ccflags-y += -DNTR_SUPPORT
endif

ifeq "$(ADSL)" "ANNEX_C"
phy_annex = C
ccflags-y += -DADSL_ANNEXC
HOST_EXTRACFLAGS += -DADSL_ANNEXC
endif
ifeq "$(ADSL)" "ANNEX_B"
phy_annex = B
ccflags-y += -DADSL_ANNEXB
HOST_EXTRACFLAGS += -DADSL_ANNEXB
endif
ifeq "$(ADSL)" "SADSL"
phy_annex = SA
ccflags-y += -DADSL_SADSL
HOST_EXTRACFLAGS += -DADSL_SADSL
endif
ifeq "$(ADSL)" "ANNEX_A"
phy_annex =
endif
ifeq "$(BRCM_ANNEXAB_COMBO)" "y"
phy_annex0 = B
ccflags-y += -DSUPPORT_ANNEXAB_COMBO
endif

ifeq "$(BRCM_CHIP)" "6318"
ccflags-y += -DSUPPORT_STATUS_BACKUP
endif

ifeq "$(BRCM_CHIP)" "6362"
ccflags-y += -DSUPPORT_STATUS_BACKUP
endif

ifeq "$(BRCM_CHIP)" "6368"
ccflags-y += -DSUPPORT_STATUS_BACKUP -DCONFIG_VDSL_SUPPORTED -DUSE_6306_CHIP
ifeq "$(BUILD_PHY_ADSL)" "y"
phy_mode = ao
endif
endif

ifeq "$(BRCM_CHIP)" "63268"
ccflags-y += -DSUPPORT_STATUS_BACKUP -DLMEM_ACCESS_WORKAROUND -DCONFIG_VDSL_SUPPORTED -DUSE_6306_CHIP -DNTR_SUPPORT
ifeq "$(BUILD_PHY_ADSL)" "y"
phy_mode = ao
endif
endif

ifneq "$(findstring 63158,$(BRCM_CHIP))$(findstring 63178,$(BRCM_CHIP))$(findstring 63146,$(BRCM_CHIP))" ""
ccflags-y += -DUSE_RESERVE_SHARE_MEM
endif

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63381_63138_63148_63158_63178_63146_),_$(strip $(BRCM_CHIP))_)
ccflags-y += -DSUPPORT_STATUS_BACKUP -DCONFIG_VDSL_SUPPORTED -DUSE_PMC_API -DUSE_PINMUX_DSLCTL_API -DNTR_SUPPORT
endif

ifneq "$(findstring 63138,$(BRCM_CHIP))$(findstring 63148,$(BRCM_CHIP))$(findstring 63158,$(BRCM_CHIP))$(findstring 63178,$(BRCM_CHIP))" ""
ccflags-y += -DADSLDRV_LITTLE_ENDIAN
endif

ifeq "$(BRCM_PHY_GFAST)" "y"
HOST_EXTRACFLAGS += -DCONFIG_BCM_DSL_GFAST
#MGFAST_ENABLED = 1
ifdef MGFAST_ENABLED
ccflags-y += -DMGFAST_ENABLED
adsldd-objs  += BcmMgfastCfg.o
endif
ifeq "$(BRCM_PHY_GFASTCOMBO)" "y"
HOST_EXTRACFLAGS += -DCONFIG_BCM_DSL_GFASTCOMBO
ccflags-y += -DCONFIG_BCM_DSL_GFASTCOMBO
else
ifneq "$(BRCM_ANNEXAB_COMBO)" "y"
phy_annex0 = F
endif
endif
endif

ifeq "$(BRCM_PHY_BONDING)$(findstring 63138,$(BRCM_CHIP))$(findstring 63148,$(BRCM_CHIP))$(findstring 63158,$(BRCM_CHIP))$(findstring 63146,$(BRCM_CHIP))" "y"
phy_bnd = bnd
endif
ifeq "$(BRCM_PHY_BONDING5B)" "y"
phy_bnd = bnd5
endif
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
phy_bnd0 = bnd
endif

adslphy := adslcore$(BRCM_CHIP)$(phy_annex)$(phy_mode)$(phy_bnd)
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
adslphy0 := adslcore$(BRCM_CHIP)$(phy_annex)$(phy_mode)$(phy_bnd0)
else
adslphy0 := adslcore$(BRCM_CHIP)$(phy_annex)$(phy_annex0)
endif
adslphy1 := adslcore$(BRCM_CHIP)$(phy_annex)$(phy_annex1)

ifeq "$(ADSL_SELF_TEST)" "y"
adslphy := adslcore$(BRCM_CHIP)Test
ccflags-y += -DADSL_SELF_TEST
endif

ifneq ($(strip $(BUILD_TR69_XBRCM)),)
ccflags-y += -DADSL_MIBOBJ_PLN
endif

#ccflags-y += -DUSE_LOCAL_DS_POWER
ccflags-y += -DUSE_CXSY_OVH_MSG_WORKAROUND
ccflags-y += -DUSE_CXSY_OVH_MSG_COUNTER_WORKAROUND
ccflags-y += -DUSE_CXSY_OVH_MSG_DISABLE_POLLING_CMD

ifneq ($(strip $(BUILD_SNMP_EOC)),)
ccflags-y += -DBUILD_SNMP_EOC
endif
ifneq ($(strip $(BUILD_SNMP_AUTO)),)
ccflags-y += -DBUILD_SNMP_AUTO
endif
ifeq "$(BUILD_SNMP_TRANSPORT_DEBUG)" "y"
ccflags-y += -DBUILD_SNMP_TRANSPORT_DEBUG
endif

ccflags-y += -DLINUX_FW_VERSION=$(BRCM_VERSION)$(shell printf "%02d" $(BRCM_RELEASE)) -DXDSL_DRV

ccflags-y += -DLINUX_FW_EXTRAVERSION=$(BRCM_VERSION)$(shell printf "%02d" $(BRCM_RELEASE))$(shell printf "%02d" $(BRCM_EXTRAVERSION) 2> /dev/null)

ccflags-y += -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
# DO NOT CHANGE THE SEQUENCE OF INCLUDES

ccflags-y +=-fms-extensions

ifeq "$(BRCM_PHY_LOOPBACK)" "y"
adslphy := adslcore$(BRCM_CHIP)LB
ccflags-y += -DPHY_LOOPBACK
endif

ifeq "$(BRCM_PHY_CO)" "y"
adslphy := adslcore$(BRCM_CHIP)CO
ccflags-y += -DPHY_CO
endif

ifeq "$(BRCM_CHIP)" "63146"
ifeq "$(BRCM_FULL_CHIP_NAME)" "63146A0"
adslphy := adslcore$(BRCM_CHIP)_A0
endif
endif

ccflags-y += ${BRCM_DRIVER_ATM_BONDING_DEFINES}

ifeq "$(BRCM_PHY_TEQ_FAST_DATA_MODE)" "y"
ccflags-y += -DSUPPORT_TEQ_FAKE_LINKUP
endif

ifeq "$(ADSL_PHY_MODE)" "file"

HOST_EXTRACFLAGS += -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

ADSL_HOST_OBJ := $(abspath $(obj))
ifeq "$(ADSL_SELF_TEST)" "y"
PHYBLD_EXE := $(ADSL_HOST_OBJ)/$(adslphy)/AdslTestPhyBld
PHYBLD_C := $(ADSL_HOST_OBJ)/AdslTestPhyBld.c
PHY_BIN  := $(ADSL_HOST_OBJ)/adsl_test_phy.bin
else
PHYBLD_EXE := $(ADSL_HOST_OBJ)/$(adslphy)/AdslPhyBld
PHYBLD_C := $(ADSL_HOST_OBJ)/AdslPhyBld.c
PHY_BIN  := $(ADSL_HOST_OBJ)/adsl_phy.bin

PHYBLD0_EXE := $(ADSL_HOST_OBJ)/$(adslphy0)/AdslPhyBld
PHY_BIN0  := $(ADSL_HOST_OBJ)/adsl_phy0.bin

PHYBLD1_EXE := $(ADSL_HOST_OBJ)/$(adslphy1)/AdslPhyBld
PHY_BIN1  := $(ADSL_HOST_OBJ)/adsl_phy1.bin
endif

clean-files := adsl_phy.bin adsl_test_phy.bin

clean-files += $(adslphy)/AdslPhyBld
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
clean-files += adsl_phy0.bin $(adslphy0)/AdslPhyBld
endif
ifneq "$(findstring 63268,$(BRCM_CHIP))$(findstring 6368,$(BRCM_CHIP))" ""
ifeq "$(BRCM_MULTI_PHY)" "y"
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
clean-files += adsl_phy1.bin $(adslphy1)/AdslPhyBld
else
clean-files += adsl_phy0.bin $(adslphy0)/AdslPhyBld
endif
endif
endif
ifeq "$(BRCM_ANNEXAB_COMBO)" "y"
clean-files += adsl_phy0.bin $(adslphy0)/AdslPhyBld
endif
ifeq "$(BRCM_PHY_GFAST)" "y"
clean-files += adsl_phy0.bin $(adslphy0)/AdslPhyBld
endif

$(PHY_BIN): $(PHYBLD_EXE)
	$(PHYBLD_EXE) $(PHY_BIN)
	if test ! -f $(PHY_BIN) ; then exit 1 ; fi

$(PHY_BIN0): $(PHYBLD0_EXE)
	$(PHYBLD0_EXE) $(PHY_BIN0)
	if test ! -f $(PHY_BIN0) ; then exit 1 ; fi

$(PHY_BIN1): $(PHYBLD1_EXE)
	$(PHYBLD1_EXE) $(PHY_BIN1)
	if test ! -f $(PHY_BIN1) ; then exit 1 ; fi

$(PHYBLD_EXE): $(obj)/$(adslphy)/*.[ch] $(PHYBLD_C)
ifeq "$(ADSL_SELF_TEST)" "y"
	cd $(obj)/$(adslphy); \
	$(HOSTCC) $(HOST_EXTRACFLAGS) -o $@ $(obj)/AdslTestPhyBld.c $(obj)/$(adslphy)/adsl_selftest_lmem.c $(obj)/$(adslphy)/adsl_selftest_sdram.c; \
	cd $(obj)
else
	cd $(obj)/$(adslphy); \
	$(HOSTCC) $(HOST_EXTRACFLAGS) -o $@ $(obj)/AdslPhyBld.c $(obj)/$(adslphy)/adsl_lmem.c $(obj)/$(adslphy)/adsl_sdram.c; \
	cd $(obj)
endif

$(PHYBLD0_EXE): $(ADSL_HOST_OBJ)/$(adslphy0)/*.[ch] $(PHYBLD_C)
	cd $(ADSL_HOST_OBJ)/$(adslphy0); \
	$(HOSTCC) $(HOST_EXTRACFLAGS) -o $@ $(ADSL_HOST_OBJ)/AdslPhyBld.c $(ADSL_HOST_OBJ)/$(adslphy0)/adsl_lmem.c $(ADSL_HOST_OBJ)/$(adslphy0)/adsl_sdram.c; \
	cd $(ADSL_HOST_OBJ)

$(PHYBLD1_EXE): $(ADSL_HOST_OBJ)/$(adslphy1)/*.[ch] $(PHYBLD_C)
	cd $(ADSL_HOST_OBJ)/$(adslphy1); \
	$(HOSTCC) $(HOST_EXTRACFLAGS) -o $@ $(ADSL_HOST_OBJ)/AdslPhyBld.c $(ADSL_HOST_OBJ)/$(adslphy1)/adsl_lmem.c $(ADSL_HOST_OBJ)/$(adslphy1)/adsl_sdram.c; \
	cd $(ADSL_HOST_OBJ)

PHY_BIN_FN = $(PHY_BIN)
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
PHY_BIN_FN += $(PHY_BIN0)
endif
ifneq "$(findstring 63268,$(BRCM_CHIP))$(findstring 6368,$(BRCM_CHIP))" ""
ifeq "$(BRCM_MULTI_PHY)" "y"
ifeq "$(BRCM_PHY_BONDING_C0)" "y"
PHY_BIN_FN += $(PHY_BIN1)
else
PHY_BIN_FN += $(PHY_BIN0)
endif
endif
endif
ifeq "$(BRCM_ANNEXAB_COMBO)" "y"
PHY_BIN_FN += $(PHY_BIN0)
endif
ifeq "$(BRCM_PHY_GFAST)" "y"
ifneq "$(BRCM_PHY_GFASTCOMBO)" "y"
PHY_BIN_FN += $(PHY_BIN0)
endif
endif

$(obj)/adsldrv.o: $(PHY_BIN_FN)
targets += $(obj)/adsldrv.o

else

ifeq "$(ADSL_SELF_TEST)" "y"
adsldd-objs += $(adslphy)/adsl_selftest_lmem.o $(adslphy)/adsl_selftest_sdram.o
else
adsldd-objs += $(adslphy)/adsl_lmem.o $(adslphy)/adsl_sdram.o
endif

endif

$(info clean-files: $(clean-files))


-include $(TOPDIR)/Rules.make

clean:
	rm -rf $(clean-files)
