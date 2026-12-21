#
# Makefile for the Broadcom auxcore driver aux.ko
#
# Copyright (C) 2026, Broadcom. All Rights Reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose with or without fee is hereby granted, provided that the above
# copyright notice and this permission notice appear in all copies.
#
# THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
# WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
# SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
# WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
# OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
# CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
#
#
# <<Broadcom-WL-IPTag/Dual:>>
#
# $Id$
#

-include $(LINUXDIR)/.config

WLAUX_KERNEL_VER := 4.19
WLAUX_CHIP := 6711a0
WLAUX_BLD_STR := config_pcie_nic_release
WLAUX_TARGET := linux-$(WLAUX_KERNEL_VER)/accesshw-94916-$(WLAUX_CUSTOMER)/$(WLAUX_CHIP)/$(WLAUX_BLD_STR)@$(WLAUX_CUSTOMER)
WLAUX_DIR := $(ALLSRCBASE)/aux/drv/src/wl/linux
WLAUX_BUILD_DIR := $(ALLSRCBASE)/build/nic/linux/$(WLAUX_CHIP)/$(WLAUX_BLD_STR)@$(WLAUX_CUSTOMER)-$(WLAUX_KERNEL_VER)
WLAUX_INSTALL_DIR := $(PROFILE_DIR)/modules/lib/modules/$(LINUX_VER_STR)/extra
WLAUX_TOOLS_DIR := $(ALLSRCBASE)/aux/drv/components/tools

# dynamically generate the nvram file on the board
WLAUX_NVRAM := $(ALLSRCBASE)/aux/drv/components/nvram_43730/bcm943730mclx_p103.txt
WLAUX_NVRAM_INSTALL_DIR := $(INSTALL_DIR)/etc/wlan/nvram/aux

# For passing on any override flags to wlaux driver build
# Allow commenting style of intentional fallthrough indication
# Kernel version 5.15 only allows attribute based indication
WLAUX_OVERRIDE_FLAGS := -Wimplicit-fallthrough=3
ifneq ($(CONFIG_DEBUG_INFO),)
WLAUX_OVERRIDE_FLAGS += -ggdb
endif

.PHONY: wlaux
wlaux:
	$(strip $(MAKE) -C $(WLAUX_DIR) \
	  WLAUX_OVERRIDE_FLAGS='$(WLAUX_OVERRIDE_FLAGS)' \
	  LINUXBASE_SDK= EXTRA_LDFLAGS= $(WLAUX_TARGET))

$(WLAUX_INSTALL_DIR) $(WLAUX_NVRAM_INSTALL_DIR):
	mkdir -p $@

.PHONY: install
install: | $(WLAUX_INSTALL_DIR) $(WLAUX_NVRAM_INSTALL_DIR)
	cp -a $(WLAUX_BUILD_DIR)/debug.aux.ko $(firstword $|)/aux.ko
	cp -a $(WLAUX_TOOLS_DIR)/misc/aux_load.sh $(INSTALL_DIR)/etc/init.d/
	cp -a $(WLAUX_TOOLS_DIR)/misc/aux_post_load.sh $(INSTALL_DIR)/usr/sbin
	cp -a $(WLAUX_NVRAM) $(lastword $|)/nvram.txt

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
