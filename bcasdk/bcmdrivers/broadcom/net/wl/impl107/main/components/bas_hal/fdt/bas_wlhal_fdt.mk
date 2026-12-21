# Helper makefile for adding libfdt APIs to hnd.ko
#
# Copyright 2026 Broadcom
#
# This program is the proprietary software of Broadcom and/or
# its licensors, and may only be used, duplicated, modified or distributed
# pursuant to the terms and conditions of a separate, written license
# agreement executed between you and Broadcom (an "Authorized License").
# Except as set forth in an Authorized License, Broadcom grants no license
# (express or implied), right to use, or waiver of any kind with respect to
# the Software, and Broadcom expressly reserves all rights in and to the
# Software and all intellectual property rights therein.  IF YOU HAVE NO
# AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
# WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
# THE SOFTWARE.
#
# Except as expressly set forth in the Authorized License,
#
# 1. This program, including its structure, sequence and organization,
# constitutes the valuable trade secrets of Broadcom, and you shall use
# all reasonable efforts to protect the confidentiality thereof, and to
# use this information only in connection with your use of Broadcom
# integrated circuit products.
#
# 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
# "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
# REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
# OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
# DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
# NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
# ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
# CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
# OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
#
# 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
# BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
# SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
# IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
# IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
# ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
# OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
# NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

$(info bas_wlhal fdt included in hnd.ko)
BAS_WLHAL_FDT_DIR := $(COMPONENTSBASE)/bas_hal/fdt

#wrapper files for fdt library in the kernel mode
KERNEL_FDT_FILES_SRC := $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_empty_tree.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_ro.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_rw.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_strerror.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_sw.c
KERNEL_FDT_FILES_SRC += $(BAS_WLHAL_FDT_DIR)/bas_wlhal_fdt_wip.c

#open source user mode fdt library
EXTRA_CFLAGS += -I$(COMPONENTSBASE)/opensource/fdt/dtc-1.7.0/libfdt

HND_OBJS += $(patsubst %.c,%.o,$(KERNEL_FDT_FILES_SRC))

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
