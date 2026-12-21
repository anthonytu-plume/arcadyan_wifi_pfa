# Linux router shared code Makefile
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
# $Id: Makefile 875898 2026-07-08 09:32:28Z $
#

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)
# Component name for progress messages.
shared_c := shared

include $(abspath $(SRCBASE_ROUTER)/.config)

CFLAGS += -Wall -Werror -Wunused

CFLAGS += -I. -I../httpd \
  -I$(SRCBASE)/include \
  ${WLAN_StdIncPathA} \
  -I$(SRCBASE)/../components/shared \
  -I$(SRCBASE)/../components/wlioctl/include \
  -I$(SRCBASE)/../components/proto/include \
  -I$(SRCBASE)/common/include \
  $(WLAN_ComponentIncPathA)

ifneq ($(strip $(BCA_HNDROUTER)),)
  CFLAGS += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
  CFLAGS += -I$(INC_BRCMSHARED_PUB_PATH)/$(BRCM_BOARD)
endif

ifneq ($(CMWIFI),)
  CFLAGS += -I$(WL_CMWIFI_DIR)/include
endif

ifeq ($(RDKB_ONE_WIFI),y)
  CFLAGS += -DRDKB_ONE_WIFI
endif

CFLAGS += -DCONFIG_PASN

ifneq (2_4,$(LINUX_VERSION))
  ifeq ($(strip $(BCA_HNDROUTER)),)
    ifneq ($(CONFIG_STBAP),y)
      CFLAGS += -I$(LINUXDIR)/include
    endif # CONFIG_STBAP
  endif
  CFLAGS += -DLINUX26
  ifneq (2_6,$(LINUX_VERSION))
    CFLAGS += -DAUTOFW_PORT_DEPRECATED
  endif
endif

CFLAGS += -fPIC
CFLAGS += -s -pthread
#CFLAGS += -g -DDEBUG -pthread

ifeq ($(CONFIG_RTR_OPTIMIZE_SIZE),y)
  CFLAGS  += -Os
else
  CFLAGS  += -O2
endif

LDFLAGS += -L.

ifeq ($(CONFIG_BCM_CEVENT),y)
  CFLAGS += -DBCM_CEVENT
endif

OBJS := \
  appevent_util.o \
  bcm_usched.o \
  bcmstdlib_s.o \
  bcmutils.o \
  bcmwifi_channels.o \
  bcmwifi_rates.o \
  bcmxtlv.o \
  common_utils.o \
  confmtd_utils.o \
  defaults.o \
  linux_timer.o \
  nvparse.o \
  qosmap_utils.o \
  shutils.o \
  socket_utils.o \
  wl.o \
  wl_linux.o \
  wlif_utils.o

ifeq ($(CONFIG_WBD),y)
  OBJS += wbd_rc_shared.o
  OBJS += wbd_qmd_shared.o
endif

# Adding passpoint_nvparse.c dependency
ifeq ($(CONFIG_HSPOT),y)
  vpath %.c $(PASSPOINT_ROUTER)/shared/
  INCLUDE += -I$(PASSPOINT_DIR)/pkt
  INCLUDE += -I$(PASSPOINT_ROUTER)/shared/
  CFLAGS += $(INCLUDE)
  OBJS += passpoint_nvparse.o
endif

# NOTE: Actually all builds use the new 11ac ratespec/chanspec.
CFLAGS += -DD11AC_IOTYPES
vpath %.c $(WLAN_StdSrcDirsA) $(WLAN_ComponentSrcDirsA)
vpath %.c $(SRCBASE)/../../main/src/shared/

# Can be set upstream.
BUILDDIR :=
LIBSHARED := libshared.so
# Local.
builddir := $(call .stdd,$(BUILDDIR))
installdir := $(INSTALLDIR)/usr/lib/
target := $(builddir)$(LIBSHARED)
installed := $(installdir)$(LIBSHARED)

$(BCMSTDARG_CFLAGS_OVERRIDE)

$(call .basic_cc_rule,$(shared_c),$(builddir))
$(call .generate_mkdir_rules,$(builddir) $(installdir))

.PHONY: all
all: $(target)

$(target): $(addprefix $(builddir),$(OBJS)) | $$(@D)
	$(call .nv_progress,LD,$(shared_c))
	$(CC) -shared -o $@ $^ -lpthread

.PHONY: install
install: $(installed)

$(installed): $(target) | $$(@D)
	install -m 755 $^ $@
	$(STRIP) $@

.PHONY: clean
clean:
	rm -f $(addprefix $(builddir),$(OBJS)) $(target) $(installed)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
