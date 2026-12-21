#
# <:copyright-BRCM:2013:DUAL/GPL:standard
# 
#    Copyright (c) 2013 Broadcom 
#    All Rights Reserved
# 
# Unless you and Broadcom execute a separate written software license
# agreement governing use of this software, this software is licensed
# to you under the terms of the GNU General Public License version 2
# (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
# with the following added to such license:
# 
#    As a special exception, the copyright holders of this software give
#    you permission to link this software with independent modules, and
#    to copy and distribute the resulting executable under terms of your
#    choice, provided that you also meet, for each linked independent
#    module, the terms and conditions of the license of that module.
#    An independent module is a module which is not derived from this
#    software.  The special exception does not apply to any modifications
#    of the software.
# 
# Not withstanding the above, under no circumstances may you combine
# this software in any way with any other Broadcom software provided
# under a license other than the GPL, without Broadcom's express prior
# written consent.
# 
# :> 
#
# Makefile for the RDPA CMD
#
rdpa_cmd-objs := rdpa_cmd_sys.o rdpa_cmd_drv.o rdpa_cmd_misc.o rdpa_cmd_ic.o rdpa_cmd_filter.o rdpa_cmd_cpu.o

# rdpa_cmd_llid.o is needed on every chip except 63146/4918 (no EPON support there).
ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_63146_4918_),)
rdpa_cmd-objs += rdpa_cmd_llid.o
endif

ifeq ("$(CONFIG_BCM_RUNNER_QOS_MAPPER)" ,"y")
rdpa_cmd-objs += rdpa_cmd_dscp_to_pbit.o
endif

obj-$(CONFIG_BCM_RDPA_DRV) += rdpa_cmd.o

SRCS := $(subst rdpa_drv.mod.c,,$(notdir $(shell ls $(src)/*.c)))
OBJS := $(SRCS:.c=.o)
rdpa_drv-objs += $(OBJS)

ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/time_sync/impl$(CONFIG_BCM_TIME_SYNC_IMPL)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_drv/impl$(CONFIG_BCM_RDPA_DRV_IMPL) -I$(INC_RDPA_MW_PATH)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_gpl/impl1/include
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_gpl/impl1/include/autogen
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/bcm963xx
ccflags-y += $(EXTRA_INCLUDES) $(INC_RDP_FLAGS)
ccflags-y += -Werror -Wall 

-include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s .*.cmd *.ko *.mod.c modules.*

