
# File: bcmdrivers/broadcom/char/pktrunner/impl2/Makefile
#
# Makefile for the RUNNER packet driver
#
#***********************************************************************
#
#  Copyright (c) 2006-2013  Broadcom Corporation
#  All Rights Reserved
#
# <:label-BRCM:2013:proprietary:standard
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

pktrunner-objs := ../shared/pktrunner_driver.o pktrunner_proto.o pktrunner_ucast.o ../shared/pktrunner_common.o ../shared/pktrunner_host_common.o

pktrunner-objs += pktrunner_l2_ucast.o

ifneq ($(CONFIG_BCM_TC),)
ccflags-y += -DPKTRUNNER_TC_INGRESS_CONFIG
endif

ifneq ($(strip $(CONFIG_BCM_RDPA_MCAST)),)
pktrunner-objs += pktrunner_mcast.o
endif

pktrunner-objs += pktrunner_host.o

ifneq ($(strip $(CONFIG_BCM_FPI)),)
pktrunner-objs += ../shared/pktrunner_fpi.o
endif

obj-$(CONFIG_BCM_PKTRUNNER) += pktrunner.o

ifneq ($(strip $(CONFIG_BCM_RDPA)),)
ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(INC_RDPA_MW_PATH)
endif

ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)/pmc
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BCMLIBS_PATH)

ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/pktrunner/shared
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/char/pktrunner/impl2

ccflags-y += -Werror -Wall -Wfatal-errors

# heatmap: Add bcm_asan hooks for desired files
ifneq ($(strip $(CONFIG_BCM_HEATMAP_BLOG)),)
CFLAGS_pktrunner_host.o             += $(HEATMAP_CFLAGS)
CFLAGS_pktrunner_proto.o            += $(HEATMAP_CFLAGS)
CFLAGS_../shared/pktrunner_fpi.o    += $(HEATMAP_CFLAGS)
CFLAGS_../shared/pktrunner_common.o += $(HEATMAP_CFLAGS)
CFLAGS_pktrunner_l2_ucast.o         += $(HEATMAP_CFLAGS)
CFLAGS_pktrunner_mcast.o            += $(HEATMAP_CFLAGS)
CFLAGS_pktrunner_ucast.o            += $(HEATMAP_CFLAGS)
endif # CONFIG_BCM_HEATMAP_BLOG

clean:
	rm -f core *.o *.a *.s

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BCMARCH).o_saved
	@echo "Using $<"
	$(Q)cp $< $@
