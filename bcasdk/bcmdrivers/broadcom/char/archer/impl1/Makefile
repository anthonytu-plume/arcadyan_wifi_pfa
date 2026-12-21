
# File: bcmdrivers/broadcom/char/archer/impl1/Makefile
#
# Makefile for the Archer driver
#
#***********************************************************************
#
#  Copyright (c) 2006-2017  Broadcom Corporation
#  All Rights Reserved
#
# <:label-BRCM:2017:proprietary:standard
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

archer-objs :=  archer_driver.o sysport_rsb.o sysport_driver_config.o

ifneq ($(strip $(CONFIG_BLOG)),)
archer-objs +=  archer_ucast.o archer_ucast_l2.o archer_mcast.o archer_host.o
endif

archer-objs +=  archer_score.o

ifneq ($(strip $(CONFIG_BCM_CROSSBOW)),)
ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_6764_),)
archer-objs += crossbow/crossbow_driver.o
endif
archer-objs += crossbow/crossbow_hash_functions.o crossbow/crossbow_parser.o
ccflags-y += -DCC_SYSPORT_PARSER_V2
endif

ifneq ($(strip $(CONFIG_BCM_CROSSBOW_FULL_OFFLOAD)),)
ifeq ($(strip $(CONFIG_BCM_FPI)),)
ccflags-y += -DCC_CROSSBOW_FW_CLASSIFIER
ccflags-y += -DCC_CROSSBOW_FW_MULTICAST
else
ccflags-y += -DCC_CROSSBOW_FW_FPI
endif
ccflags-y += -DCC_CROSSBOW_FW_CLASSIFIER_DTCM
ccflags-y += -DCC_CROSSBOW_FW_MULTICAST_DTCM
ccflags-y += -DCC_CROSSBOW_FW_PRINT
# Crossbow Full Offload Mode
archer-objs += crossbow/crossbow_sq.o
ifneq ($(strip $(CONFIG_BCM_SPDSVC)),)
archer-objs += crossbow/crossbow_spdsvc.o crossbow/crossbow_spdsvc_offload.o
ccflags-y += -DCC_TR471_HW_OFFLOAD_SUPPORT
endif
archer-objs += crossbow/crossbow_classifier.o crossbow/crossbow_queue.o crossbow/crossbow_qmon.o
archer-objs += crossbow/crossbow_natc.o crossbow/fw/crossbow_print.o
archer-objs += crossbow/crossbow_socket.o crossbow/crossbow_wlan.o
archer-objs += crossbow/crossbow_iq.o
ifneq ($(strip $(CONFIG_BLOG)),)
archer-objs += crossbow/crossbow_gdx.o crossbow/crossbow_telemetry.o
endif
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6765_),)
ifneq ($(strip $(CONFIG_BLOG)),)
archer-objs += crossbow/crossbow_fpi.o archer_fpi.o
endif
archer-objs += crossbow/crossbow_cspu.o
ccflags-y += -DCC_CROSSBOW_CSPU -DCC_CROSSBOW_FW_CSPU_DTCM -DCC_CROSSBOW_FW_FPI_DTCM
endif
ifneq ($(strip $(CONFIG_BCM_DHD_ARCHER)),)
ifneq ($(strip $(CONFIG_BCM_DHD_CROSSBOW)),)
ccflags-y += -DCC_CROSSBOW_DoX
archer-objs += crossbow/crossbow_dhd.o crossbow/crossbow_dhd_driver.o archer_dhd_helper.o
else
ccflags-y += -DCC_CROSSBOW_DoAoX
archer-objs +=  archer_dhd.o archer_dhd_driver.o archer_dhd_helper.o archer_thread.o
endif
endif
else
# System Port or Crossbow Partial Offload Mode
archer-objs += sysport_classifier.o sysport_spe.o
archer-objs += sysport_crc.o archer_socket.o archer_dpi.o archer_iq.o archer_tm.o
archer-objs += sysport_wol.o archer_drop.o archer_wlan.o archer_rl.o
archer-objs += archer_thread.o sysport_driver.o
ifneq ($(strip $(CONFIG_BCM_GDX_HW)),)
ifneq ($(strip $(CONFIG_BLOG)),)
archer-objs += archer_gdx.o
endif
endif
ifneq ($(strip $(CONFIG_BCM_DHD_ARCHER)),)
archer-objs +=  archer_dhd.o archer_dhd_driver.o archer_dhd_helper.o
endif
endif

ifneq ($(strip $(CONFIG_BCM_ARCHER_WLAN)),)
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
ifneq ($(strip $(CONFIG_BCM_EAPFWD)),)
    ccflags-y += -DBCM_NO_LLCSNAP
endif # CONFIG_BCM_EAPFWD
endif # CONFIG_BCM_ARCHER_WLAN

ccflags-y += -DCC_ARCHER_PERFORMANCE

obj-$(CONFIG_BCM_ARCHER) += archer.o

ifneq ($(strip $(CONFIG_BCM_PKTFWD)),)
ccflags-y += -DBCM_PKTFWD
endif # CONFIG_BCM_PKTFWD

ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/archer/impl1
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/cmdlist/impl1
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(INC_RDPA_MW_PATH)
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/archer/impl1
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/archer/impl1/crossbow
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/archer/impl1/crossbow/fw
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/archer/impl1/crossbow/fw/dhd
ccflags-y += -I$(BUILD_DIR)/kernel/bcmkernel/include/linux

ccflags-y += -Werror -Wall -Wfatal-errors
ccflags-y += -O3

# heatmap: Add bcm_asan hooks for desired files
ifneq ($(strip $(CONFIG_BCM_HEATMAP_BLOG)),)
CFLAGS_archer_driver.o          += $(HEATMAP_CFLAGS)
CFLAGS_archer_mcast.o           += $(HEATMAP_CFLAGS)
CFLAGS_archer_ucast.o           += $(HEATMAP_CFLAGS)
CFLAGS_archer_fpi.o             += $(HEATMAP_CFLAGS)
CFLAGS_archer_ucast_l2.o        += $(HEATMAP_CFLAGS)
CFLAGS_crosssbow/crossbow_fpi.o += $(HEATMAP_CFLAGS)
endif # CONFIG_BCM_HEATMAP_BLOG

clean:
	rm -f core *.o *.a *.s

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

ifeq ($(CONFIG_BRCM_CHIP_COMPAT_NAME), "")
CONFIG_BRCM_CHIP_COMPAT_NAME=
endif

ifneq ($(CONFIG_BRCM_CHIP_COMPAT_NAME),)
archer_chip_name := $(subst $\",,$(CONFIG_BRCM_CHIP_COMPAT_NAME))
else
archer_chip_name := $(BRCM_CHIP)
endif
$(info Archer Chip ID = $(archer_chip_name))

build =
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6765_),)
ifneq ($(strip $(CONFIG_BCM_FPI)),)
$(info FPI Build)
build = .fpi
endif
endif

%.o_tmp : %.$(archer_chip_name)$(build).o_saved
	@echo "Using $<"
	$(Q)cp $< $@
