
# File: bcmdrivers/broadcom/char/crossbow/impl1/Makefile
#
# Makefile for the Crossbow Network Processor driver
#
#***********************************************************************
#
#  Copyright (c) 2025  Broadcom Corporation
#  All Rights Reserved
#
# <:label-BRCM:2025:proprietary:standard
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

obj-$(CONFIG_BCM_CROSSBOW) += crossbow.o

CROSSBOW_FULL_BUILD=n

ifeq ($(CROSSBOW_FULL_BUILD),n)

CROSSBOW_UT=n

# TDMA GSO offload. Driver-internal switch rather than a Kconfig symbol: the
# driver ships as one binary per platform, so the feature is always built in and
# whether it runs is decided by crossbow_tdma_sg_supported() at init. Set to n
# to build the driver without it when bisecting. The Kconfig symbol still gates
# the ethernet driver's use of it.
CROSSBOW_TDMA_GSO=y

crossbow-objs := crossbow_driver.o crossbow_hw.o crossbow_pbm.o crossbow_tdma.o crossbow_vrq.o crossbow_dcp.o \
                 crossbow_natc.o crossbow_rsb.o crossbow_hash_functions.o \
                 crossbow_queue.o crossbow_telemetry.o crossbow_socket.o crossbow_parser.o \
                 crossbow_sq.o crossbow_classifier.o crossbow_cpp_dos.o \
                 crossbow_cpol.o crossbow_tc_policer.o \
                 fw/crossbow_print.o

ifneq ($(strip $(CONFIG_BCM_DHD_CROSSBOW)),)
crossbow-objs += crossbow_dhd.o crossbow_dhd_driver.o crossbow_dhd_helper.o
crossbow-objs += crossbow_spc.o crossbow_spc_helper.o
endif

ifneq ($(strip $(CONFIG_BCM_UBUS_SPU_OFFLOAD)),)
crossbow-objs += crossbow_ubus_spu.o
endif

crossbow-objs += crossbow_wlan.o

ifeq ($(CROSSBOW_TDMA_GSO),y)
crossbow-objs += crossbow_tdma_gso.o
ccflags-y += -DCC_CROSSBOW_TDMA_GSO
endif

ifneq ($(strip $(CONFIG_BLOG)),)
crossbow-objs += crossbow_blog.o crossbow_host.o
crossbow-objs += crossbow_ucast.o crossbow_ucast_l2.o crossbow_mcast.o
crossbow-objs += crossbow_gdx.o

ifneq ($(strip $(CONFIG_BCM_FPI)),)
crossbow-objs += crossbow_fpi.o
endif
endif

ifneq ($(strip $(CONFIG_BCM_SPDSVC)),)
crossbow-objs += crossbow_spdsvc.o crossbow_spdsvc_offload.o
ccflags-y += -DCC_TR471_HW_OFFLOAD_SUPPORT
endif

ifeq ($(CROSSBOW_UT),y)
crossbow-objs += crossbow_ut.o
ccflags-y += -DCC_CROSSBOW_UT
endif

ifneq ($(strip $(CONFIG_BCM_INGQOS)),)
crossbow-objs += crossbow_iq.o
endif

else # CROSSBOW_FULL_BUILD

ifneq ($(strip $(CONFIG_BLOG)),)
crossbow-objs += crossbow_telemetry.o crossbow_fpi.o
endif

ifneq ($(strip $(CONFIG_BCM_SPDSVC)),)
crossbow-objs += crossbow_spdsvc.o crossbow_spdsvc_offload.o
endif

crossbow-objs += crossbow_score.o
crossbow-objs += crossbow_qmon.o
crossbow-objs += crossbow_iq.o
crossbow-objs += crossbow_cspu.o

ccflags-y += -DCC_CROSSBOW_FW_FPI_DTCM

endif # CROSSBOW_FULL_BUILD

ccflags-y += -DCC_CROSSBOW_FW_PRODUCTION

ifeq ($(strip $(CONFIG_BCM_FPI)),)
ccflags-y += -DCC_CROSSBOW_FW_CLASSIFIER
ccflags-y += -DCC_CROSSBOW_FW_MULTICAST
else
ccflags-y += -DCC_CROSSBOW_FW_FPI
endif

ccflags-y += -DCC_CROSSBOW_FW_CLASSIFIER_DTCM
ccflags-y += -DCC_CROSSBOW_FW_MULTICAST_DTCM
ccflags-y += -DCC_CROSSBOW_FW_PRINT
ccflags-y += -DCC_CROSSBOW_FW_USPU_DTCM

# SCORE telemetry: carries the per-flow stream key and DCP bitmap into the NATC
# context. Always defined -- the RED classifier cannot depend on CONFIG_BCM_SCORE.
ccflags-y += -DCC_CROSSBOW_SCORE_TELEMETRY

ifneq ($(strip $(CONFIG_BCM_CROSSBOW_WLAN)),)
# Enable flow control
ccflags-y += -DCC_AWL_FLCTL
# Enable credit based Host Flow Control
ifneq ($(strip $(CONFIG_BCM_PKTFWD_FLCTL)),)
    ccflags-y += -DBCM_PKTFWD_FLCTL
endif
ifneq ($(strip $(CONFIG_BCM_WKB)),)
    ccflags-y += -DBCM_WKB
endif # CONFIG_BCM_WKB
ifneq ($(strip $(CONFIG_BCM_PKTFWD_SPC)),)
    ccflags-y += -DBCM_PKTFWD_SPC
endif # CONFIG_BCM_PKTFWD_SPC
endif # CONFIG_BCM_CROSSBOW_WLAN

ccflags-y += -DCC_CROSSBOW_PERFORMANCE

ifneq ($(strip $(CONFIG_BCM_PKTFWD)),)
ccflags-y += -DBCM_PKTFWD
endif # CONFIG_BCM_PKTFWD

ccflags-y += -I$(INC_BRCMBOARDPARMS_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMSHARED_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/crossbow/impl1
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/cmdlist/impl1
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(INC_RDPA_MW_PATH)
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/crossbow/impl1
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/crossbow/impl1/fw
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/crossbow/impl1/fw/dhd
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/crossbow/impl1/fw/spc
ccflags-y += -I$(BUILD_DIR)/kernel/bcmkernel/include/linux

ccflags-y += -Werror -Wall -Wfatal-errors
ccflags-y += -fno-aggressive-loop-optimizations
# ccflags-y += -H

# heatmap: Add bcm_asan hooks for desired files
ifneq ($(strip $(CONFIG_BCM_HEATMAP_BLOG)),)
CFLAGS_crossbow_driver.o          += $(HEATMAP_CFLAGS)
CFLAGS_crossbow_mcast.o           += $(HEATMAP_CFLAGS)
CFLAGS_crossbow_ucast.o           += $(HEATMAP_CFLAGS)
CFLAGS_crossbow_ucast_l2.o        += $(HEATMAP_CFLAGS)
CFLAGS_crossbow_fpi.o             += $(HEATMAP_CFLAGS)
endif # CONFIG_BCM_HEATMAP_BLOG

clean:
	rm -f core *.o *.a *.s

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

ifneq ($(CONFIG_BRCM_CHIP_COMPAT_NAME),)
crossbow_chip_name := $(subst $\",,$(CONFIG_BRCM_CHIP_COMPAT_NAME))
else
crossbow_chip_name := $(BRCM_CHIP)
endif
$(info Crossbow Chip ID = $(crossbow_chip_name))

build =
ifneq ($(strip $(CONFIG_BCM_FPI)),)
$(info FPI Build)
build = .fpi
endif

%.o_tmp : %.$(crossbow_chip_name)$(build).o_saved
	@echo "Using $<"
	$(Q)cp $< $@
