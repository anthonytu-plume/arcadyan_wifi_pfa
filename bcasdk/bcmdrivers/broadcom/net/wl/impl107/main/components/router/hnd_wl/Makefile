#
# Makefile for the Broadcom wl driver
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
# $Id: Makefile 693762 2017-04-05 02:06:54Z $
#

ifneq ($(CM_BUILDROOT),)
KBUILD_CFLAGS += -DCM_BUILDROOT
endif

ifneq ($(strip $(KTOOLCHAIN_SYSROOT)),)
SYSROOT_CC :=$(CC) --sysroot=$(KTOOLCHAIN_SYSROOT)
CC := $(SYSROOT_CC)
endif

ifneq ($(strip $(BUILD_HND_NIC)),)
$(warning hnd_wl/Makefile BUILD_HND_NIC IS set)
SRCBASE_OFFSET := ../../../../main/src
else
SRCBASE_OFFSET := ../../../../main/src
endif

ROUTERBASE_OFFSET := ../../router

TARGET := wl
WLCONF_H := wlconf.h
WLCONF_O := wlconf.o

ifneq ($(BUILD_HND_MFG),)
export BUILD_MFG := 1
export WLTEST := 1
else
ifeq ($(BUILD_BCM_WLMLO),y)
export CONFIG_NIC_MLO := 1
endif
endif

ifeq ($(CONFIG_BCM_AIRIQ),y)
export CONFIG_AIRIQ=y
endif

ifeq ($(CONFIG_BCM_HND_EAP),y)
# EAP default
CONFIG_WL_USE_APSTA_EAP=y
ifneq ($(BUILD_HND_EAP_AP1),)
CONFIG_WL_APSTA_EAP := "wlconfig_lx_router_apsta_eap_ap1"
else
CONFIG_WL_APSTA_EAP := "wlconfig_lx_router_apsta_eap"
endif
CONFIG_WL_CONF := $(CONFIG_WL_APSTA_EAP)
else
# APSTA default for rest
CONFIG_WL_USE_APSTA=y
ifneq ($(CMWIFI),)
CONFIG_WL_APSTA = "wlconfig_lx_cmwifi_apsta"
else
CONFIG_WL_APSTA="wlconfig_lx_router_apsta"
endif
ifeq ($(BUILD_BRCM_OPENWRT),y)
  export WL_WMM_BSS_STATS := 1
endif # BUILD_BRCM_OPENWRT
CONFIG_WL_CONF := $(CONFIG_WL_APSTA)
# add additional wl variants here otherthan defaults.
# VLIST_BASE := AP
endif

VLIST          += $(VLIST_BASE)

${BRCM_DO_PARALLEL}.NOTPARALLEL:
include $(src)/wl_generic.mk

ifneq ($(CMWIFI)$(CONFIG_BCM_WLAN_RDKB),)
ifneq ($(filter-out 3.%,$(MAKE_VERSION)),)
  $(info ### Writing $(TARGET)-objs to $(src)/wlobjs.tmp ###)
  $(file >$(src)/wlobjs.tmp, $(addprefix $(src)/,$($(TARGET)-objs)))
else
  # Define variables
  TMP_WLOBJS  := $(src)/wlobjs.tmp
  PREFIX := $(src)

  $(info ### Writing $(TARGET)-objs to $(TMP_WLOBJS) ###)
  $(shell echo "$($(TARGET)-objs)" > $(TMP_WLOBJS))
  # Adding prefix '/' to each string in $(TMP_WLOBJS)
  $(shell sed -E -i 's/([^ ]+)/\/\1/g' $(TMP_WLOBJS))
  # Adding prefix '$(PREFIX)' to each string in $(TMP_WLOBJS)
  $(shell sed -E -i 's/([^ ]+)/$(shell echo $(PREFIX) | sed 's/[&/]/\\&/g')\1/g' $(TMP_WLOBJS))
endif

# Copied from cmd_link_multi-y in linux/scripts/Makefile.build, replace $(link_multi_deps) by @$(src)/wlobjs.tmp
override cmd_link_multi-m = $(LD) $(ld_flags) -r -o $@ $(cmd_secanalysis) @$(src)/wlobjs.tmp

# Linux 5.4 uses cmd_mod to generate *.mod, in this command abs path $(obj)/ is addprefix to each *.o.
# Replace it by wlobjs.tmp.
override cmd_mod = cat $(src)/wlobjs.tmp > $@; $(cmd_undef_syms) >> $@

endif # CMWIFI

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
