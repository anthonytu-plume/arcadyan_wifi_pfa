#
# GNUmakefile for dhd/exe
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
# $Id: GNUmakefile 845132 2024-09-19 16:17:33Z $

# Work out the directory of this file.
mfdir := $(dir $(lastword $(MAKEFILE_LIST)))

include $(abspath $(mfdir)/../../../components/bcmutils/make/utils.mk)

# Derive the top of the original checkout.
WL_TOP := $(call .stdd,$(call .find_up,.,.gclient))

# Enable use of $$(@D).
.SECONDEXPANSION:

WLAN_ComponentsInUse := bcmwifi math
ifeq ($(CONFIG_DHDAP),y)
  export WLAN_TreeBaseA := $(abspath ../../..)
endif
include $(abspath ../../makefiles/WLAN_Common.mk)
SRCBASE := $(WLAN_SrcBaseR)

# Include first to pick up TARGETENV dependent vars
include $(abspath $(SRCBASE)/Makerules)

# GNU make function to do compilation and dependency generation
# in one step.
define CompileAndMakedep
$(strip $1 -c -MMD -MF $(@D)/.$(@F).depend -MP $2)
endef

# Define the standard rule to generate epivers.h on demand.
$(call .make_epivers, \
  $(SRCBASE)/include/epivers.h, \
  $(OBJDIR)epivers.h, \
  $(WL_TOP)components/tools/bin/epivers.py \
    $(dir $(WL_TOP))components/tools/bin/epivers.py, \
  gensrcs, \
  $(SRCBASE), \
  --bsp --custom --legacy, \
  $(SRCBASE)/tools/build/svndata.txt, \
)

CFLAGS += $(WLAN_StdIncPathR) $(WLAN_ComponentIncPathR)

# use nl80211 for driver access (ioctl replacement)
ifneq ($(NL80211),)
  CFLAGS += -DNL80211
endif

#ifdef BCMWPA2
CFLAGS += -DBCMWPA2
#endif
# Always include pktgen commands in the application
CFLAGS += -DSDTEST
#ifndef OEM_ANDROID
CFLAGS += -DBCMSPI
#endif

#ifdef WLCNT
CFLAGS += -DWLCNT
#endif

CFLAGS += -DBCMDONGLEHOST
CFLAGS += -DBCM_DHD_RUNNER
CFLAGS += -DBCM_DHD_UNUSED
CFLAGS += -DLINUX

CFLAGS += -I$(SRCBASE)/wl/exe

# Needed to find generated headers such as epivers.h.
CFLAGS += -I.

CFLAGS += -g

ifneq (,$(findstring freebsd, $(TARGETENV)))
  CC := $(CROSS_COMPILE)gcc
  # CFLAGS += -D__FreeBSD__
  CFLAGS += -I$(FREEBSD_DIR)
  ifneq (,$(findstring freebsd_be, $(TARGETENV)))
    CFLAGS += -DIL_BIGENDIAN
  endif
endif

vpath %.c $(WLAN_StdSrcDirsR) $(WLAN_ComponentSrcDirsR)
vpath %.c $(SRCBASE)/dhd/sys $(SRCBASE)/shared $(SRCBASE)/wl/exe

# Using the /tools/bin toolchain tends to implant an "rpath" in executables
# pointing back into the /tools structure which can cause automount delays
# or failures in the field. Use this to suppress rpath.

LDFLAGS += -Wl,-rpath=

#-----------------------------------------------------------------
# Linux build
#
# This should be one of values recognized in src/Makerules

# Change to the new dhd driver trunk build structure as discussed
# by the build team
ifeq ($(BUILD_TAG),TRUNK)

# $(TARGETARCH) is set based on TARGETENV in src/Makerules.* files
DHD_OBJS := \
  $(TARGETARCH)/bcm_app_utils.o \
  $(TARGETARCH)/bcmstdlib_s.o \
  $(TARGETARCH)/bcmutils.o \
  $(TARGETARCH)/bcmwifi_channels.o \
  $(TARGETARCH)/bcmxtlv.o \
  $(TARGETARCH)/dhdu.o \
  $(TARGETARCH)/dhdu_linux.o \
  $(TARGETARCH)/miniopt.o \
  $(TARGETARCH)/ucode_download.o \
  $(TARGETARCH)/wlu_client_shared.o \
  $(TARGETARCH)/wlu_common.o \
  $(TARGETARCH)/wlu_pipe.o \
  $(TARGETARCH)/wlu_pipe_linux.o

DHD_EXE := $(TARGETARCH)/dhd

include $(abspath netlink.inc)

.PHONY: all
all: $(DHD_EXE)

.PHONY: clean
clean:
	 rm -fr $(DHD_EXE) $(DHD_OBJS) $(TARGETARCH) epivers.h

$(DHD_EXE): $(DHD_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

$(TARGETARCH)/%.o: %.c
	@mkdir -p $(TARGETARCH)
	$(CC) -c $(CFLAGS) -DRWL_SOCKET -DRWL_WIFI -DRWL_DONGLE -o $@ $^

else # BUILD_TAG

# Preserve the old build structure for other components that still haven't not
# changed to the new build structure, once everyone moved to the new structure
# we can remove the whole else BUILD_TAG code

ifneq ($(findstring $(TARGETENV), "linux linuxmips linuxmips_be linuxarm linuxarm64 linuxarm_le android android_ndk_r6b freebsd freebsd_be"),)
# $(TARGETARCH) is set based on TARGETENV in src/Makerules.* files
DHD_OBJS := \
  bcm_app_utils.o \
  bcmstdlib_s.o \
  bcmutils.o \
  bcmwifi_channels.o \
  bcmxtlv.o \
  dhdu.o \
  dhdu_linux.o \
  miniopt.o \
  ucode_download.o \
  wlu_client_shared.o \
  wlu_common.o \
  wlu_pipe.o \
  wlu_pipe_linux.o

DHD_EXE  := dhd

include $(abspath netlink.inc)

ifeq ($(findstring $(TARGETARCH), "x86 x86_mmx"),)
  DHD_EXE  := $(DHD_EXE)$(TARGETARCH)
  OBJDIR := $(TARGETARCH)/
else
  OBJDIR :=
endif

DHD_OBJS := $(DHD_OBJS:%.o=$(OBJDIR)%.o)

CFLAGS += -DDHD_IFE
CFLAGS += -DDHD_IFE_RECLAIM
CFLAGS += -Werror -Wno-pragmas

.PHONY: all
all: $(DHD_EXE)

.PHONY: clean
clean:
	 rm -fr $(DHD_EXE) $(DHD_OBJS) $(TARGETARCH) epivers.h

$(DHD_EXE): $(DHD_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

# net_priv target is for building the dhd with NET_ADMIN privilege (i.e. to avoid running as root)
# note: The 'setcap' command is availble from the libcap2-bin package
# note: linux kernel < 2.6.33 doesn't support Security File Capabilities by default
.PHONY: net_priv
net_priv: $(DHD_EXE)
	sudo setcap CAP_NET_ADMIN=eip $^

$(DHD_OBJS): | $(gensrcs)

%.o: %.c
	$(CC) -c $(CFLAGS) -DRWL_SOCKET -DRWL_WIFI -DRWL_DONGLE -o $@ $^

ifeq ($(findstring $(TARGETARCH), "x86 x86_mmx"),)
$(TARGETARCH)/%.o: %.c
	@mkdir -p $(TARGETARCH)
	$(CC) -c $(CFLAGS) -DRWL_SOCKET -DRWL_WIFI -DRWL_DONGLE -o $@ $^
endif

# Report compiler details.
$(call .show_version_and_path,CC,-dumpversion,,GCCVER)

endif # TARGETENV linux

endif # BUILD_TAG

ifneq ($(BCMSTDARG_CFLAGS_OVERRIDE),)
  $(TARGETARCH)/bcmutils.o: CFLAGS += -I$(LINUX_DIR)/include
  $(TARGETARCH)/bcmxtlv.o: CFLAGS += -I$(LINUX_DIR)/include
endif # BCMSTDARG_CFLAGS_OVERRIDE

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
