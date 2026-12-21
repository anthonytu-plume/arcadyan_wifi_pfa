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
# <<Broadcom-WL-IPTag/Proprietary>>

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../../bcmutils/make/utils.mk
$(call .bcmstd1)
# Component name for progress messages.
eapd_c := eapd

include $(SRCBASE_ROUTER)/.config

INCLUDE += -I. -I.. -I$(SRCBASE)/include ${WLAN_StdIncPathA} \
  -I$(SRCBASE)/../components/shared -I$(SRCBASE)/../components/wlioctl/include \
  -I$(SRCBASE)/../components/proto/include -I$(SRCBASE)/common/include \
  -I$(SRCBASE)/shared -I$(SRCBASE_ROUTER)/shared \
  -I$(SRCBASE_ROUTER)/nas -I$(SRCBASE_ROUTER)/nas/nas_fbt

ifneq ($(CMWIFI),)
  INCLUDE += -I$(SRCBASE)/shared/bcmwifi/include
endif

CFLAGS += $(INCLUDE)
CFLAGS += $(WLAN_ComponentIncPathA)
CFLAGS += -DEAPD_WKSP_AUTO_CONFIG

ifneq ($(CMWIFI),)
  ifneq ($(BUILD_PASSPOINT_R2),)
    CFLAGS += -DNAS_GTK_PER_STA
  endif
endif

# CFLAGS += -DNAS_GTK_PER_STA
CFLAGS += -Wall -DEAPDDUMP -Werror

CFLAGS  += -s

ifneq ($(LINUXDIR),)
  CFLAGS += -Dlinux
endif

# trunk uses bcmcrypto component.
CFLAGS += -DBCMCRYPTO_COMPONENT

ifneq ($(CMWIFI),)
  CFLAGS += -DBCM_NETXL
endif
LDFLAGS += -L$(TOP)/nvram -L$(INSTALLDIR)/nvram/usr/lib -lnvram
LDFLAGS += -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared -lpthread
LDFLAGS += $(EXTRA_LDFLAGS)

vpath %.c $(SRCBASE_ROUTER)/eapd $(SRCBASE)/shared

OBJS = eapd.o eapd_linux.o
OBJS += nas_eap.o wps_eap.o dcs_eap.o

#ifdef BCM_CUSTOM_EVENT
ifeq ($(CONFIG_BCM_CUSTOM_EVENT),y)
  OBJS +=  custom_eventd_eap.o
  CFLAGS += -DBCM_CUSTOM_EVENT
endif
#endif

#ifdef BCM_MEVENT
ifeq ($(CONFIG_BCM_MEVENT),y)
  OBJS += mevent_eap.o
  CFLAGS += -DBCM_MEVENT
endif
#endif

#ifdef BCM_BSD
ifeq ($(CONFIG_BCMBSD),y)
  OBJS += bsd_eap.o
  CFLAGS += -DBCM_BSD
endif
#endif

#ifdef BCM_DRSDBD
ifeq ($(CONFIG_BCMDRSDBD),y)
  OBJS += drsdbd_eap.o
  CFLAGS += -DBCM_DRSDBD
endif
#endif

#ifdef BCM_SSD
ifeq ($(CONFIG_BCMSSD),y)
  OBJS += ssd_eap.o
  CFLAGS += -DBCM_SSD
endif
#endif

#ifdef BCM_EVENTD
ifeq ($(CONFIG_BCMEVENTD),y)
  OBJS += eventd_eap.o
  CFLAGS += -DBCM_EVENTD
endif
#endif

#ifdef BCM_QOSMGMT
OBJS += qosmgmt_eap.o
#endif

ifneq ($(BCM_ECBD),)
  OBJS += ecbd_eap.o
  CFLAGS += -DBCM_ECBD
endif

#ifdef BCM_ASPMD
ifneq (2_6,$(LINUX_VERSION))
  ifeq ($(CONFIG_BCMASPMD),y)
    OBJS += aspm_eap.o
    CFLAGS += -DBCM_ASPMD
  endif
endif
#endif

#ifdef CONFIG_VISUALIZATION
ifeq ($(CONFIG_VISUALIZATION),y)
  OBJS += visdcoll_eap.o
endif
#endif

#ifdef BCM_CEVENT
ifeq ($(CONFIG_BCM_CEVENT),y)
  OBJS += cevent_eap.o
  CFLAGS += -DBCM_CEVENT
endif
#endif

OBJS += rgd_eap.o
CFLAGS += -DBCM_RGD

#ifdef BCM_WBD
ifeq ($(CONFIG_WBD),y)
  OBJS += wbd_eap.o
endif
#endif

#ifdef BCM_LOCPOLD
ifeq ($(CONFIG_AFCD),y)
  OBJS += locpold_eap.o
endif
#endif

# Can be set upstream.
EAPD_BUILDDIR :=
EAPD_INSTALL_SUBDIR := bin
EAPD_TARGET := eapd

# Local.
builddir := $(call .stdd,$(EAPD_BUILDDIR))
objs := $(addprefix $(builddir),$(OBJS))
installdir := $(call .stdd,$(call \
  .stdd,$(INSTALLDIR))$(EAPD_INSTALL_SUBDIR))
target := $(builddir)$(EAPD_TARGET)
installed := $(installdir)$(EAPD_TARGET)

$(call .basic_cc_rule,$(eapd_c),$(builddir))
$(call .generate_mkdir_rules,$(builddir) $(installdir))

.PHONY: all
all: $(target)

.PHONY: install
install: $(installed)

$(target): $(objs) | $$(@D)
	$(call .nv_progress,LD,$(eapd_c))
	$(CC) -o $@ $^ $(LDFLAGS)

$(installed): $(target) | $$(@D)
	$(call .nv_progress,INSTALL,$(eapd_c))
	install $< $@
	$(STRIP) $@

.PHONY: clean
clean:
	rm -f (builddir)*.o $(target)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
