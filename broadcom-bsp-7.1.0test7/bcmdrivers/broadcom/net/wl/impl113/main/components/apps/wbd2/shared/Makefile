#
# Linux WBD Shared Makefile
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
CFLAGS += -I$(BLANKETDIR) -I$(IEEE1905PATH)
CFLAGS	+= $(if $(WLAN_ComponentIncPath),$(WLAN_ComponentIncPath),$(addprefix -I,$(wildcard $(SRCBASE)/shared/bcmwifi/include)))
CFLAGS += -I$(WPA_SUPPLICANT_DIR)/src/common
CFLAGS	+= -O2 -g
ifeq ($(RDK_BUILD),)
LDFLAGS += -L$(SRCBASE)/../components/opensource/jsonc/installbin/lib -L$(BCM_FSBUILD_DIR)/public/lib -ljson-c
endif
LDFLAGS += -L$(WPA_SUPPLICANT_DIR)/wpa_supplicant -L$(PLATFORMDIR)/install/wpa_supplicant/usr/lib -lwpa_client
LDFLAGS += -L$(TOP)/nvram -L$(INSTALLDIR)/nvram/usr/lib -lnvram
LDFLAGS += -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared -lpthread
LDFLAGS += -L$(TOP)/libbcmcrypto -L$(INSTALLDIR)/usr/bin/libbmcrypto -lbcmcrypto
LDFLAGS += -L$(IEEE1905PATH) -L$(INSTALLDIR)/$(IEEE1905DIR)/usr/lib -lieee1905
LDFLAGS += -L$(IEEE1905PATH) -L$(INSTALLDIR)/$(IEEE1905DIR)/usr/lib -li5api

ifneq ($(STB),1)
ifneq ($(CMWIFI),)
CFLAGS += -I$(BUILD_DIR)/userspace/public/libs/openssl/include
LDFLAGS += -L$(INSTALL_DIR)/lib/public  -lcrypto
else
CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib  -lcrypto
endif
else
LDFLAGS += -ldl
LDFLAGS += -pthread
CFLAGS += -I$(OPENSSL_DIR)/include
LDFLAGS += -L$(OPENSSL_DIR)/lib  -lcrypto
endif # STB

LDFLAGS += $(EXTRA_LDFLAGS)

CFLAGS += -Wall -Werror -fPIC -Wno-error=deprecated-declarations
LDFLAGS += -ljson-c

PREBUILTDIR = ../prebuilt
ifeq ($(CM_BUILDROOT),)
TARGET = libwbdshared.so
else
override TARGET = libwbdshared.so
endif # CM_BUILDROOT
WBDINSTALLDIR = $(INSTALLDIR)/wbd

SOURCES = wbd_utils.c wbd_sock_utility.c \
	wbd_json_utility.c wbd_shared.c wbd_ds.c \
	wbd_com.c wbd_tlv.c $(BLANKETDIR)/blanket.c bcm_app_utils.c bcmxtlv.c bcmwifi_rclass.c

SHARED_INC= wbd_sock_utility.h wbd.h \
	wbd_json_utility.h wbd_error.h wbd_tlv.h

ifeq ($(WBD_USE_STUBS), y)
	SOURCES += _wbd_ds.c
endif

ifeq ($(CONFIG_BCM_APPEVENTD), y)
	SOURCES += wbd_appeventd.c
	SHARED_INC += wbd_appeventd.h
endif
OBJS = $(SOURCES:.c=.o)

ifeq ($(BUILD_ASAN), y)
CFLAGS := $(filter-out -O% -g% -s, $(CFLAGS)) -Og -g3
endif

vpath %.c $(SRCBASE)/shared
vpath %.c $(SRCBASE)/shared/bcmwifi/src
vpath %.c $(SRCBASE)/../components/bcmhal/src/

all: $(TARGET)

install: all
	install -m 755 $(TARGET) $(PREBUILTDIR)

clean:
	rm -f *.o *.so $(BLANKETDIR)/*.o $(TARGET)

$(TARGET): $(SHARED_INC) $(OBJS)
	$(CC) -shared -o $(TARGET) $(OBJS)

$(BCMSTDARG_CFLAGS_OVERRIDE)
