#
# Linux WBD Master Makefile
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
# <<Broadcom-WL-IPTag/Open:>>
#
# $Id: Makefile 853170 2025-03-07 07:06:15Z $
#

include $(SRCBASE_ROUTER)/.config

ifneq ($(NO_BCMINTERNAL), 1)
CFLAGS	+= -DBCMINTERNAL
endif
CFLAGS	+= -DBCMDBG

SHAREDDIR = ../shared
PREBUILTDIR = ../prebuilt
ifeq ($(CM_BUILDROOT),)
TARGET = wbd_master
else
override TARGET = wbd_master
endif # CM_BUILDROOT
WBDINSTALLDIR = $(INSTALLDIR)/wbd
BLANKETDIR = ../blanket
IEEE1905DIR = ieee1905
IEEE1905PATH = ../../$(IEEE1905DIR)

CFLAGS	+= -I. -I$(TOP)/shared -I$(TOP)/bshared/include -I$(SRCBASE)/../components/opensource/jsonc \
		-I$(BCM_FSBUILD_DIR)/public/include/json-c \
		-I$(SRCBASE)/include -I$(SRCBASE)/../components/shared \
		-I$(SRCBASE)/common/include -I$(SRCBASE)/../components/wlioctl/include	\
		-I$(SRCBASE)/common/include/proto -I$(SRCBASE)/../components/shared/proto \
		-I$(SRCBASE)/../components/proto/include

ifeq ($(CONFIG_BCM_APPEVENTD), y)
	CFLAGS += -I$(SRCBASE)/router/appeventd
	CFLAGS += -I$(SRCBASE)/../components/router/appeventd
	CFLAGS += -I$(SRCBASE)/../components/apps/appeventd
endif
CFLAGS += -I$(SHAREDDIR) -I$(IEEE1905PATH) -I$(BLANKETDIR)
CFLAGS	+= $(if $(WLAN_ComponentIncPath),$(WLAN_ComponentIncPath),$(addprefix -I,$(wildcard $(SRCBASE)/shared/bcmwifi/include)))
CFLAGS	+= -O2 -g
ifeq ($(RDK_BUILD),)
LDFLAGS += -L$(SRCBASE)/../components/opensource/jsonc/installbin/lib -L$(BCM_FSBUILD_DIR)/public/lib -ljson-c
endif
LDFLAGS += -L$(WPA_SUPPLICANT_DIR)/wpa_supplicant -L$(PLATFORMDIR)/install/wpa_supplicant/usr/lib -lwpa_client
LDFLAGS += -L$(TOP)/nvram -L$(INSTALLDIR)/nvram/usr/lib -lnvram
LDFLAGS += -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared -lpthread
LDFLAGS += -L$(TOP)/bshared/src -L$(INSTALLDIR)/bshared/usr/lib -lbshared
LDFLAGS += -L$(SHAREDDIR) -L$(INSTALLDIR)/wbd/usr/lib -lwbdshared
LDFLAGS += -lm
LDFLAGS += -L$(TOP)/libbcmcrypto -L$(INSTALLDIR)/usr/bin/libbmcrypto -lbcmcrypto
LDFLAGS += -L$(IEEE1905PATH) -L$(INSTALLDIR)/$(IEEE1905DIR)/usr/lib -lieee1905
LDFLAGS += -L$(IEEE1905PATH) -L$(INSTALLDIR)/$(IEEE1905DIR)/usr/lib -li5api

ifneq ($(STB),1)
ifneq ($(CMWIFI),)
LDFLAGS += -L$(INSTALL_DIR)/lib/public  -lcrypto
else
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib  -lcrypto
endif
else
LDFLAGS += -ldl
LDFLAGS += -pthread
LDFLAGS += -L$(OPENSSL_DIR)/lib  -lcrypto
endif # STB

LDFLAGS += $(EXTRA_LDFLAGS)

ifeq ($(CONFIG_BCM_CEVENT),y)
LDFLAGS += -L$(TOP)/../apps/cevent_app -lceshared
CFLAGS += -DBCM_CEVENT
CFLAGS += -I$(TOP)/../apps/cevent_app          # for ce_shared.h
endif

LDFLAGS += $(BCA_CPEROUTER_WLDATAELD_LDFLAGS)

CFLAGS += -Wall -Werror
LDFLAGS += -ljson-c

ifeq ($(BUILD_ASAN), y)
CFLAGS := $(filter-out -O% -g% -s, $(CFLAGS)) -Og -g3
endif

all: $(TARGET)

MASTER_INC = wbd_master_control.h wbd_master_com_hdlr.h
MASTER_INC += wbd_master_vndr_brcm.h

OBJS = $(MASTER_INC) wbd_master_control.o wbd_master_com_hdlr.o wbd_master.o
OBJS += wbd_master_vndr_brcm.o

install: all
	install $(TARGET) $(PREBUILTDIR)

clean:
	rm -f *.o *.a *.so *.bak $(TARGET) *~

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@  $(LDFLAGS)
