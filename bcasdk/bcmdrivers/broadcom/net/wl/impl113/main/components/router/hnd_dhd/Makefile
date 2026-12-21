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
# $Id: Makefile 692718 2017-03-29 03:25:07Z $
#

_hnd_dhd_dir := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

include $(abspath $(_hnd_dhd_dir)../../bcmutils/make/utils.mk)

TARGET := dhd
obj-$(CONFIG_BCM_WLAN) := $(TARGET).o

ifndef SRCBASE_DHD
  SRCBASE_DHD := main/src
else
  SRCBASE_DHD := $(subst $(dir $(patsubst %/,%,$(dir \
    $(SRCBASE_DHD)))),,$(SRCBASE_DHD))
endif

SRCBASE_OFFSET := ../../../../$(SRCBASE_DHD)
SRCBASE := $(src)/$(SRCBASE_OFFSET)
COMPONENTSBASE_OFFSET := ../../../components
COMPONENTSBASE := $(src)/$(COMPONENTSBASE_OFFSET)
SRCBASE_ROUTER := $(COMPONENTSBASE)/router

DHDMAKEFILE := $(SRCBASE)/../../$(SRCBASE_DHD)/dhd/config/dhd_router.mk

REBUILD_DHD_MODULE=$(shell \
  if [ -d "$(SRCBASE)/../../$(SRCBASE_DHD)/dhd/sys" ]; then echo 1; else echo 0; fi)
$(info "module : $(REBUILD_DHD_MODULE)")

# This flag scope only for DHD module, the flag defined in wl.mk has
# different scope similar to WL_MONITOR. If the tarball doesn't have
# event_log.h, disable the event log feature.
BCM_EVENT_LOG = $(shell if [ -f "$(SRCBASE)/../../$(SRCBASE_DHD)/shared/event_log.h" ]; then echo 1; else echo 0; fi)
#ifdef CMWIFI
ifneq ($(CMWIFI),)
  ifeq ($(CMWIFI_33940),)
    KBUILD_EXTRA_SYMBOLS = $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd/Module.symvers
    KBUILD_EXTRA_SYMBOLS += $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd_emf/Module.symvers
    KBUILD_EXTRA_SYMBOLS += $(ALLSRCBASE)/$(HNDDRIVER_BASE)/hnd_igs/Module.symvers
    KBUILD_EXTRA_SYMBOLS += $(WL_CMWIFI_DIR)/mods/wlcsm_ext/Module.symvers
  endif
  ifneq ($(CMWIFI_EROUTER),)
    ccflags-y += -I$(WL_CMWIFI_DIR)/mods/wlerouter/include
    ccflags-y += -I$(LINUXDIR)/drivers/bcm_media_gw/fpm
  endif
endif
#endif

# Linux 5.3 and beyond set -Wimplicit-fallthrough=5, which
# ceases to match fall-through comments to suppress the
# warning/error. The only way to is to add the fallthrough
# attribute which is defined as the "fallthrough" macro in
# the kernel. However, the WLAN code compiles against many
# kernels (some very old), with many compilers (some very
# old). Until all these old things are deprecated, for all
# WLAN modules, we set -Wimplicit-fallthrough=3 rather than
# 5, allowing fall-through comments.
KBUILD_CFLAGS := $(subst -Wimplicit-fallthrough=5,-Wimplicit-fallthrough=3,$(KBUILD_CFLAGS))

ifneq ($(CM_BUILDROOT),)
  KBUILD_CFLAGS += -DCM_BUILDROOT
endif

# If source directory (dhd/src/dhd/sys) exists then build dhd, otherwise use pre-builts
ifeq ($(REBUILD_DHD_MODULE),1)

  ifneq ($(BUILD_HND_MFG),)
    export BUILD_MFG := 1
    export WLTEST := 1
  endif

  # Include router config to source LBR settings
  ifeq ($(CM_BUILDROOT),)
    include $(abspath $(src)/../.config)
  else
    include $(abspath $(SRCBASE_ROUTER)/.config)
  endif

  # Include master configuration from dhd makefile
  include $(abspath $(DHDMAKEFILE))

  # Fix the include paths for DHD. DHD gets built from a
  # different source tree.
  KBUILD_CFLAGS_REMOVE += $(WLAN_ComponentIncPathA)
  KBUILD_CFLAGS_REMOVE += $(WLAN_StdIncPathA)
  KBUILD_CFLAGS_REMOVE += -Werror=date-time

  KBUILD_CFLAGS := $(call .uniq,$(filter-out \
    $(KBUILD_CFLAGS_REMOVE),$(KBUILD_CFLAGS)))

  # BCA build identifier
  KBUILD_CFLAGS += -DBCA_HNDROUTER
  KBUILD_CFLAGS += -DBCM_ROUTER
  KBUILD_CFLAGS += -DBCM_DHDHDR
  KBUILD_CFLAGS += -DBCM_TX_MAC_LLC_OFFLOAD
  KBUILD_CFLAGS += -DBCMHWA

  # dhd-objs is for linking to dhd.o
  $(TARGET)-objs := $(DHD_OBJS)

else # Use prebuilt modules

  prebuilt := dhd.o
  $(TARGET)-objs := $(SRCBASE_OFFSET)/dhd/linux/prebuilt/$(prebuilt)
  obj-$(CONFIG_BCM_WLAN) := $(TARGET).o

endif

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
