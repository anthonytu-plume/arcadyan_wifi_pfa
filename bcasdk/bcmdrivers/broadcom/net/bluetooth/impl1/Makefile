#
# <:copyright-BRCM:2012:DUAL/GPL:standard
# 
#    Copyright (c) 2012 Broadcom 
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
#
# Makefile for the btpcie
#
MODULE_NAME=btpcie

MODULE_OBJS += btpcie_debug.o btpcie_linux.o  ipc.o upper.o

$(MODULE_NAME)-objs += $(MODULE_OBJS)

obj-$(CONFIG_BCM_BTPCIE) += $(MODULE_NAME).o

ccflags-y += -Werror -Wall -Wno-date-time
ccflags-y += -DBCM_BTPCIE_FOR_EAP
ccflags-y += -DDEBUG
ccflags-y += -DCONFIG_WRITE_COREDUMP_TO_FS

BLE_ASSESTS_DIR := $(BUILD_DIR)/userspace/private/apps/db_service/ble_assets/
BCM43802E_BTFW  := BCM43102A0_001.001.012.0049.0000_Access_PCIE_43802E_BCM43102_image.bin
INSTALL_FW_DIR  := $(INSTALL_DIR)/lib/firmware/brcm

bcm_headers_install: $(BLE_ASSESTS_DIR)$(BCM43802E_BTFW)
	mkdir -p $(INSTALL_FW_DIR)
	cp $(BLE_ASSESTS_DIR)$(BCM43802E_BTFW) $(INSTALL_FW_DIR)/BCM43802E_image.bin

clean:
	rm -f core *.o *.a *.s .*.cmd *.ko

.PHONY: clean






