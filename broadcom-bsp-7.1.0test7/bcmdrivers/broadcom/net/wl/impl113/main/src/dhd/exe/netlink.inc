#
# netlink.inc for dhd/exe
#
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
#
# $Id: netlink.inc 876398 2026-07-21 13:32:38Z $

ifneq ($(NL80211),)
  PKG_CONFIG ?= pkg-config

  NL1FOUND := $(shell $(PKG_CONFIG) --atleast-version=1 libnl-1 && echo Y)
  NL2FOUND := $(shell $(PKG_CONFIG) --atleast-version=2 libnl-2.0 && echo Y)
  NL3FOUND := $(shell $(PKG_CONFIG) --atleast-version=3 libnl-3.0 && echo Y)
  NL31FOUND := $(shell $(PKG_CONFIG) --exact-version=3.1 libnl-3.1 && echo Y)
  NL3xFOUND := $(shell $(PKG_CONFIG) --atleast-version=3.2 libnl-3.0 && echo Y)

  ifeq ($(NL1FOUND),Y)
    NLLIBNAME = libnl-1
  endif

  ifeq ($(NL2FOUND),Y)
    CFLAGS += -DCONFIG_LIBNL20
    LIBS += -lnl-genl
    NLLIBNAME = libnl-2.0
  endif

  ifeq ($(NL3xFOUND),Y)
    # libnl 3.2 might be found as 3.2 and 3.0
    NL3FOUND = N
    CFLAGS += -DCONFIG_LIBNL30
    LIBS += -lnl-genl-3
    NLLIBNAME = libnl-3.0
  endif

  ifeq ($(NL3FOUND),Y)
    CFLAGS += -DCONFIG_LIBNL30
    LIBS += -lnl-genl
    NLLIBNAME = libnl-3.0
  endif

  # nl-3.1 has a broken libnl-gnl-3.1.pc file as shown by
  # pkg-config --debug --libs --cflags --exact-version=3.1 libnl-genl-3.1;echo $?
  ifeq ($(NL31FOUND),Y)
    CFLAGS += -DCONFIG_LIBNL30
    LIBS += -lnl-genl
    NLLIBNAME = libnl-3.1
  endif

  ifeq ($(NLLIBNAME),)
    $(error Error: no development files for any supported version of libnl)
  endif

  LIBS += $(shell $(PKG_CONFIG) --libs $(NLLIBNAME))
  CFLAGS += $(shell $(PKG_CONFIG) --cflags $(NLLIBNAME))

  ifeq ($(BUILD_TAG),TRUNK)
    DHD_OBJS += $(TARGETARCH)/dhdu_nl80211.o
  else
    DHD_OBJS += dhdu_nl80211.o
  endif

endif # NL80211

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
