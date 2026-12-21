#***********************************************************************
#
#  Copyright (c) 2015  Broadcom Corporation
#  All Rights Reserved
#
# <:label-BRCM:2015:proprietary:standard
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

#4.16L.03_NPI PLOAM API version is 7.0
BCM_PLOAM_VERSION_API_MAJOR=7
BCM_PLOAM_VERSION_API_MINOR=0

#4.16L.03_NPI PLOAM driver version is 2.0.0
BCM_PLOAM_VERSION_DRIVER_MAJOR=2
BCM_PLOAM_VERSION_DRIVER_MINOR=0
BCM_PLOAM_VERSION_DRIVER_FIX=0

#4.16L03 OMCI API version is 1.4
BCM_OMCI_VERSION_API_MAJOR=1
BCM_OMCI_VERSION_API_MINOR=4

#4.16L03 OMCI Driver version is 1.4.0
BCM_OMCI_VERSION_DRIVER_MAJOR=1
BCM_OMCI_VERSION_DRIVER_MINOR=4
BCM_OMCI_VERSION_DRIVER_FIX=0

obj-$(CONFIG_BCM_GPON) += bcmgpon.o
obj-$(CONFIG_BCM_GPON_SUPPORT) += gponstack.o
obj-$(CONFIG_BCM_GPON) += gpontrx.o
obj-$(CONFIG_BCM_NGPON_SUPPORT) += ngponstack.o
obj-$(CONFIG_BCM_HSP_SUPPORT) += hspstack.o

BCM_SRC_FILES:=$(shell cd $(src) && find gpon_driver  -type f -name '*.c')
COMMON_SRC_FILES:=$(shell cd $(src) && find stack/common  -type f -name '*.c')

ifneq (,$(filter $(BRCM_CHIP),63158 6846 6856 6888 6813 68880 6837 68375 68565 68565B0 68850))
    GPON_HAL_IMPL=impl3
else ifeq ("$(BRCM_CHIP)", "6858")
    GPON_HAL_IMPL=impl2
else
    $(error unsupported BRCM_CHIP $(BRCM_CHIP))
endif

ifneq ($(strip $(CONFIG_BCM_GPON_SUPPORT)),)
    GPON_SRC_FILES:=$(shell cd $(src) && find stack/gpon/state_machine -type f -name '*.c' && find stack/gpon/driver/$(GPON_HAL_IMPL) -type f -name '*.c' )
endif

ifneq ($(strip $(CONFIG_BCM_NGPON_SUPPORT)),)
    NGPON_SRC_FILES:=$(shell cd $(src) && find stack/ngpon -type f -name '*.c')
endif

ifneq ($(strip $(CONFIG_BCM_HSP_SUPPORT)),)
    HSP_SRC_FILES:=$(shell cd $(src) && find stack/hsp -type f -name '*.c')
endif

bcmgpon-objs += rdpa/rdpa_gpon.o
bcmgpon-objs += $(patsubst %.c, %.o, $(BCM_SRC_FILES))

gponstack-objs += $(patsubst %.c, %.o, $(COMMON_SRC_FILES))
gponstack-objs += $(patsubst %.c, %.o, $(GPON_SRC_FILES))

gpontrx-objs += trx/gpon_trx.o
ccflags-y += -I$(src)/trx/

ifeq ("$(CONFIG_BCM_NGPON_SUPPORT)" ,"m")
    ngponstack-objs += $(patsubst %.c, %.o, $(COMMON_SRC_FILES))
    ngponstack-objs += $(patsubst %.c, %.o, $(NGPON_SRC_FILES))
endif

ifeq ("$(CONFIG_BCM_HSP_SUPPORT)" ,"m")
    hspstack-objs += $(patsubst %.c, %.o, $(COMMON_SRC_FILES))
    hspstack-objs += $(patsubst %.c, %.o, $(HSP_SRC_FILES))
endif

ifeq ($(CONFIG_BCM_BUILD_NGPON_AMD2),y)
    ccflags-y += -DG989_3_AMD2
endif

ifeq ("$(CONFIG_64BIT)" ,"y")
	ccflags-y += -DPHYS_ADDR_64BIT
endif

ifneq (,$(filter $(BRCM_CHIP),6888 68880 6837 68375 68565 68565B0 68850))
    ccflags-y += -DNGPON_IRQ_TX2
endif

ifneq (,$(filter $(BRCM_CHIP),68850))
    ccflags-y += -DNGPON_IRQ_TX3
endif

ifneq (,$(filter $(BRCM_CHIP),68850))
    ccflags-y += -DRX_PLOAM_QUEUE
endif

ccflags-y += -DUSE_BDMF_SHELL
ccflags-y += -I$(src)/stack/include
ccflags-y += -I$(src)/stack/gpon/pwm
ccflags-y += -I$(src)/stack/common/driver -I$(src)/stack/gpon/driver

ccflags-y += -I$(src)/stack/ngpon/driver -I$(src)/stack/common/crypto -I$(src)/ngpon/state_machine/stack_shell
ccflags-y += -I$(src)/stack/ngpon/driver/impl2/ -I$(src)/stack/ngpon/driver/impl2/ru_gen -I$(src)/stack/ngpon/driver/impl2/hal
ccflags-y += -I$(src)/stack/hsp/driver/impl1/ -I$(src)/stack/hsp/driver/impl1/ru_gen -I$(src)/stack/hsp/driver/impl1/hal -I$(src)/stack/hsp/state_machine/stack_shell

ccflags-y += -I$(src)/stack/gpon/driver/$(GPON_HAL_IMPL)/ -I$(src)/stack/gpon/driver/$(GPON_HAL_IMPL)/ru_gen -I$(src)/stack/gpon/driver/$(GPON_HAL_IMPL)/hal
ccflags-y += -I$(src)/stack/gpon/state_machine -I$(src)/gpon/state_machine/stack_shell
ccflags-y += -I$(src)/stack/common/logger -I$(src)/stack/common/logger_drv/include
ccflags-y += -I$(src)/stack/common/rogue_onu -I$(src)/stack/common/tod -I$(src)/stack/common/bw_mon
ccflags-y += -I$(INC_RDPA_MW_PATH)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_gpl_ext/impl1/include/gpon_stack
ccflags-y += -I$(src)/rdpa
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/phy
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/synce_holdover/impl1
ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -Werror -Wall
ccflags-y += -DBCM_PLOAM_VERSION_API_MAJOR=$(BCM_PLOAM_VERSION_API_MAJOR)
ccflags-y += -DBCM_PLOAM_VERSION_API_MINOR=$(BCM_PLOAM_VERSION_API_MINOR)
ccflags-y += -DBCM_PLOAM_VERSION_DRIVER_MAJOR=$(BCM_PLOAM_VERSION_DRIVER_MAJOR)
ccflags-y += -DBCM_PLOAM_VERSION_DRIVER_MINOR=$(BCM_PLOAM_VERSION_DRIVER_MINOR)
ccflags-y += -DBCM_PLOAM_VERSION_DRIVER_FIX=$(BCM_PLOAM_VERSION_DRIVER_FIX)
ccflags-y += -DBCM_OMCI_VERSION_API_MAJOR=$(BCM_OMCI_VERSION_API_MAJOR)
ccflags-y += -DBCM_OMCI_VERSION_API_MINOR=$(BCM_OMCI_VERSION_API_MINOR)
ccflags-y += -DBCM_OMCI_VERSION_DRIVER_MAJOR=$(BCM_OMCI_VERSION_DRIVER_MAJOR)
ccflags-y += -DBCM_OMCI_VERSION_DRIVER_MINOR=$(BCM_OMCI_VERSION_DRIVER_MINOR)
ccflags-y += -DBCM_OMCI_VERSION_DRIVER_FIX=$(BCM_OMCI_VERSION_DRIVER_FIX)
ccflags-y += -DBCM_INCLUDE_SWITCH_DEPS
ccflags-y += -DBCM_GPON_USE_NVRAM
ccflags-y += -DINCLUDE_LOGS -DUSE_LOGGER -DRU_INCLUDE_FIELD_DB
ifeq (,$(filter $(BRCM_CHIP),68375 68565 68565B0 68850))
    ccflags-y += -DPLL_PPM_ADJ
endif
# ccflags-y += -DSUPPORT_TO6

# Uncomment in order to enable dba statistic
#ccflags-y += -DDBA_DEBUG_STATISTICS

ccflags-y += -DBDMF_DRIVER_GPL_LAYER

# Uncomment to support OMCI extended features
# ccflags-y += -DBCM_OMCI_TEST
# ccflags-y += -DGPON_OMCI_DUMP_DATA
# ccflags-y += -DGPON_OMCI_DUMP_TRACE

GCC_VERSION_MAJOR=$(shell $(CC) -dumpversion | awk -F. '{print $$1}')
GCC_VERSION_MAJOR_GE_12=$(shell test $(GCC_VERSION_MAJOR) -ge 12 && echo -n "y" || echo -n "n")
ifeq ("$(GCC_VERSION_MAJOR_GE_12)", "y")
ccflags-y += -Wno-array-parameter -Wno-enum-int-mismatch
endif

-include $(TOPDIR)/Rules.make

clean:
	$(Q)find . -type f -regextype posix-egrep -regex ".*\.(o|a|s|cmd|ko|.builtin|mod\.c|order)$$" -exec rm -f {} \;

bcm_headers_install:
	echo GPON installing header
	$(INSTALL_HEADERS_WITH_CP) ../bcm9${BRCM_CHIP}/stack/include/* $(INC_BCMDRIVER_PATH)/include/

.PHONY: bcm_headers_install

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence
%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BCMARCH).o_saved
	@echo "Using $<"
	$(Q)cp $< $@
