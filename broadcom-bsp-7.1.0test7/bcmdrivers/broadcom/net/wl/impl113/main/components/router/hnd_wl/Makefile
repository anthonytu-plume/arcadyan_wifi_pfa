# Makefile for the Broadcom wl driver.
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

ifneq ($(RELEASE_UCODE),)
  src := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
endif

SRCBASE_OFFSET := ../../../../main/src
ROUTERBASE_OFFSET := ../../router

# TODO: Move artifacts of this build out of src directory.
# $(abspath ...) removes any '..' in the path.
WLSRC_BASE := $(abspath $(src)/$(SRCBASE_OFFSET))
ROUTER_BASE := $(abspath $(src)/$(ROUTERBASE_OFFSET))
include $(dir $(WLSRC_BASE))components/bcmutils/make/utils.mk

#ifdef CMWIFI
ifneq ($(CMWIFI),)
  ccflags-y += -Wno-error=date-time
  # WL_PHYLIB := 1
  KBUILD_EXTRA_SYMBOLS := $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd/Module.symvers
  KBUILD_EXTRA_SYMBOLS += $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd_emf/Module.symvers
  KBUILD_EXTRA_SYMBOLS += $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd_igs/Module.symvers
  KBUILD_EXTRA_SYMBOLS += $(WL_CMWIFI_DIR)/mods/wlcsm_ext/Module.symvers

  KBUILD_CFLAGS += -DBCMDRIVER -DCMWIFI
  KBUILD_CFLAGS += -DBCMDBG_ERR
  ifneq ($(CMWIFI_EROUTER),)
    ccflags-y += -I$(WL_CMWIFI_DIR)/mods/wlerouter/include
    ccflags-y += -I$(LINUXDIR)/drivers/bcm_media_gw/fpm
  endif
endif  # CMWIFI
#endif

ifneq ($(CM_BUILDROOT),)
  KBUILD_CFLAGS += -DCM_BUILDROOT
endif

ifneq ($(strip $(KTOOLCHAIN_SYSROOT)),)
  SYSROOT_CC := $(CC) --sysroot=$(KTOOLCHAIN_SYSROOT)
  CC := $(SYSROOT_CC)
endif

ifneq ($(strip $(BUILD_HND_NIC)),)
  $(info hnd_wl/Makefile BUILD_HND_NIC is set)
endif

TARGET := wl
WLCONF_H := wlconf.h
WLCONF_O := wlconf.o

ifneq ($(BUILD_HND_MFG),)
  export BUILD_MFG := 1
  export WLTEST := 1
else ifeq ($(BUILD_BCM_WLMLO),y)
  export CONFIG_NIC_MLO := 1
endif

ifeq ($(CONFIG_BCM_AIRIQ),y)
  export CONFIG_AIRIQ := y
endif

ifeq ($(CONFIG_BCM_HND_EAP),y)
  # EAP default.
  CONFIG_WL_USE_APSTA_EAP := y
  ifneq ($(BUILD_HND_EAP_AP1),)
    CONFIG_WL_APSTA_EAP := wlconfig_lx_router_apsta_eap_ap1
  else
    CONFIG_WL_APSTA_EAP := wlconfig_lx_router_apsta_eap
  endif
  CONFIG_WL_CONF := $(CONFIG_WL_APSTA_EAP)
else
  # APSTA default for rest.
  CONFIG_WL_USE_APSTA := y
  ifneq ($(CMWIFI),)
    CONFIG_WL_APSTA := wlconfig_lx_cmwifi_apsta
  else
    CONFIG_WL_APSTA := wlconfig_lx_router_apsta
  endif
  ifeq ($(BUILD_BRCM_OPENWRT),y)
    export WL_WMM_BSS_STATS := 1
  endif # BUILD_BRCM_OPENWRT
  CONFIG_WL_CONF := $(CONFIG_WL_APSTA)
  # Add more wl variants here other than defaults.
  # VLIST_BASE := AP
endif  # CONFIG_BCM_HND_EAP

VLIST := $(VLIST_BASE)

# For PREBUILD and postbuild w/WLSRC, compile variants in subdirs.
# Subdir names use lowercase versions of the variant suffixes.
wlsubdirs := $(call .tolower,$(addprefix wl_,$(VLIST)))

#ifdef CMWIFI
ifneq ($(CMWIFI),)
  wlsubdirs :=
endif
#endif

-include $(src)/$(ROUTERBASE_OFFSET)/hnd/Makefile.shared

$(if $(wlsubdirs),$(info wlsubdirs: $(wlsubdirs)))

subdir-y += $(wlsubdirs)
subdir-m += $(wlsubdirs)

${BRCM_DO_PARALLEL}.NOTPARALLEL:
$(call .include,$(abspath $(src)/wl_generic.mk))

ifneq ($(CMWIFI)$(CONFIG_BCM_WLAN_RDKB),)
  wlobjs_tmp := $(src)/wlobjs.tmp
  $(info ### Write $(TARGET)-objs to $(wlobjs_tmp) ###)
  # TODO: Remove the check and legacy clause once make version 3 is retired.
  ifneq ($(filter-out 3.%,$(MAKE_VERSION)),)
    $(file > $(wlobjs_tmp),$(addprefix $(src)/,$($(TARGET)-objs)))
  else
    # Legacy make.
    prefix := $(src)
    $(shell echo $($(TARGET)-objs) >$(wlobjs_tmp))
    # Prepend / to each string in $(wlobjs_tmp).
    $(shell sed -E -i 's/([^ ]+)/\/\1/g' $(wlobjs_tmp))
    # Prepend $(prefix) to each string in $(wlobjs_tmp).
    $(shell sed -E -i 's/([^ ]+)/$(shell echo $(prefix) | \
      sed 's/[&/]/\\&/g')\1/g' $(wlobjs_tmp))
endif

  # Copied from cmd_link_multi-y in linuxX/scripts/Makefile.build.
  # Replace $(link_multi_deps) with @$(wlobjs_tmp).
  override cmd_link_multi-m = $(LD) $(ld_flags) -r -o $@ \
    $(cmd_secanalysis) @$(wlobjs_tmp)

  # Linux 5.4 uses cmd_mod to generate *.mod. In this command
  # abspath $(obj)/ is addprefix to each *.o. Replace it with $(wlobjs_tmp).
  override cmd_mod = tr ' \t' '\n\n' < $(wlobjs_tmp) | sed -e '/^$$/d' >$@; \
    $(cmd_undef_syms) >>$@
endif  # CMWIFI

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
