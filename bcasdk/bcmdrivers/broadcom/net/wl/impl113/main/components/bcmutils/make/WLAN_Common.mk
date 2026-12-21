# General-purpose GNU make include file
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

ifndef _WLAN_COMMON_MK
_WLAN_COMMON_MK := 1
unexport _WLAN_COMMON_MK        # in case of make -e

################################################################################
# Store this makefile's path before MAKEFILE_LIST gets changed.
################################################################################

_wlan_common := $(lastword $(MAKEFILE_LIST))

################################################################################
# Try to reserve "all" as the default target first since other
# targets are defined later in this file and they shouldn't
# grab default status.
################################################################################

.PHONY: all
all:

################################################################################
# Pick up the even-lower-level shared global utilities file
# unless it was explicitly included earlier.
# We prefer to have utils.mk included explicitly but for compatibility
# reasons implicit use must be accepted for now.
################################################################################

ifeq ($(filter utils.mk,$(notdir $(MAKEFILE_LIST))),)
  include $(abspath $(dir $(_wlan_common))utils.mk)
  $(if $(filter 1/,$(MAKELEVEL)/$(MAKE_RESTARTS)),$(warning\
    Warning: implicit inclusion of utils.mk was required))
endif # utils.mk

################################################################################

# This is to standardize the "make help" interface and prevent
# spurious "ignoring old recipe" warnings. If each makefile
# defined its own help target then as they include each other
# they could step on each other's toes, so we declare it phony
# here once, and including makefiles need only define a $(usage)
# variable. Unlike targets, variable redefinitions do not trigger
# warnings and can even extend each other.

define usage ?=
Unfortunately, no one has written a help message for this makefile!
endef

.PHONY: help
help:; @:$(info $(usage))

################################################################################
# Standard make variables
################################################################################

# The *A variables are absolute paths. Each has a relative *R variant.
# WLAN_TreeBaseA points to the root of the current build tree.
# A custom value of WLAN_TreeBaseA may be set before including this file.
# This may be helpful in pre-mogrification scenarios, for instance, where we
# want to mogrify early and do all remaining work in the mogrified tree.
WLAN_TreeBaseA := $(abspath \
  $(or $(WLAN_TreeBaseA),$(dir $(_wlan_common))../../..))

# *R variables are relativized versions of the *A variables.
# These use "=" deliberately in case the 'A' version changes.
WLAN_TreeBaseR = $(call .relpath,$(WLAN_TreeBaseA))

################################################################################
# Declare the current list of known components. A subset of
# this list is used in makefiles to set vpath search and
# include (-I) paths.
################################################################################

define WLAN_Component_Paths
  components/apf
  components/arm_debug
  components/aslr_code
  components/bcmcrypto
  components/bcmhal
  components/bcmlinux
  components/bcmotp
  components/bcmpqc
  components/bcmrng
  components/bcmsm
  components/bcmtrace
  components/bcmutils
  components/bcmwifi
  components/bootrom
  components/chre
  components/clm-api
  components/coex
  components/dfsradar
  components/dnglfrmwk
  components/dnglrte
  components/dngltest
  components/edv
  components/etd
  components/ftm
  components/fw_debug
  components/fwpreinit
  components/fwsign
  components/host_chiputil
  components/hsm
  components/keys
  components/math
  components/mesh
  components/msch
  components/nan
  components/nanho
  components/ndis
  components/openssl
  components/osl
  components/owe
  components/pasn
  components/phy
  components/platcfg_sdk
  components/ppr
  components/proto
  components/radio_data
  components/rcm
  components/sae
  components/sdtc
  components/shared_hw
  components/sib
  components/spmi
  components/swpaging
  components/wl_airiq
  components/wlioctl
  components/wliocv
  src/dongle
  src/pciedev
  src/rte
  src/shared
  src/wl/ate
  src/wl/chctx
  src/wl/coex_cpu
  src/wl/dump
  src/wl/encode
  src/wl/fmf
  src/wl/gas
  src/wl/iocv
  src/wl/keymgmt
  src/wl/mbo_oce
  src/wl/natoe
  src/wl/olpc
  src/wl/randmac
endef

# Check that paths were inserted in alpha order.
$(call .require_sorted,WLAN_Component_Paths)

# Strip newlines and convert it to simple expansion.
WLAN_Component_Paths := $(sort $(WLAN_Component_Paths))

################################################################################

# These components are always needed and thus are defaulted here.
_implicit_components := bcmhal bcmotp bcmutils bcmwifi osl proto shared wlioctl
$(call .component_setup,$(_implicit_components))

# If either of these special variables is set, invoke .component_setup
# again to configure make vars for those additional components.
# Otherwise the calling makefile may invoke the macro explicitly to add
# any required components.
ifneq ($(WLAN_ComponentsInUse)$(WLAN_ExposePrivateHeaders),)
  $(call .component_setup, \
    $(WLAN_ComponentsInUse),$(WLAN_ExposePrivateHeaders))
endif

############################################################################

endif   # _WLAN_COMMON_MK

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
