#
# milli_httpd Makefile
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
# $Id: Makefile 864130 2025-11-14 17:47:08Z $
#

include $(abspath $(TOP)/.config)

CFLAGS += -DLINUX26
CFLAGS += -DAUTOFW_PORT_DEPRECATED

CFLAGS += -Wall -Werror

CFLAGS += -I. -I$(TOP)/shared \
  -I$(TOP)/www/broadcom/cgi -I$(SRCBASE_SYS)/include \
  -I$(SRCBASE)/include ${WLAN_StdIncPathA} \
  -I$(SRCBASE_SYS)/../components/shared \
  -I$(SRCBASE_SYS)/../components/wlioctl/include \
  -I$(SRCBASE_SYS)/../components/proto/include \
  -I$(SRCBASE_SYS)/common/include
CFLAGS += $(if $(WLAN_ComponentIncPathA),$(WLAN_ComponentIncPathA), \
  $(addprefix -I,$(wildcard $(SRCBASE_SYS)/shared/bcmwifi/include)))

# For customer backwards compatibility, for now we keep CONFIG_WSCCMD
# here and can be removed when all customers migrate to new SDK
# (no CONFIG_WSCCMD in configuration files).
ifneq ($(CONFIG_WPS)$(CONFIG_WSCCMD),)
  CFLAGS += -I$(SRCBASE)/../components/apps/wps/brcm_apps/include
endif

ifneq ($(strip $(BCA_HNDROUTER)),)
  CFLAGS += -I$(BUILD_DIR)/userspace/public/include
  CFLAGS += -I$(BUILD_DIR)/userspace/public/include/linux
endif

#CFLAGS += -g -DDEBUG
CFLAGS += -s
LDFLAGS += -L$(TOP)/nvram \
  -L$(INSTALLDIR)/nvram/usr/lib -lnvram -L$(TOP)/libbcmcrypto \
  -L$(INSTALLDIR)/libbcmcrypto/usr/lib -lbcmcrypto -L$(TOP)/shared \
  -L$(INSTALLDIR)/shared/usr/lib -lshared -lpthread
LDFLAGS += $(EXTRA_LDFLAGS)

OBJS := bcmstdlib_s.o cgi.o cgi_common.o cgi_filter.o cgi_firmware.o \
  cgi_forward.o cgi_index.o cgi_internal.o cgi_lan.o cgi_media.o cgi_radio.o \
  cgi_security.o cgi_ssid.o cgi_status.o cgi_storage.o cgi_wan.o cgi_wps.o \
  ej.o httpd.o cgi_cpuload.o cgi_charts.o
PRE_LINK_TARGETS :=
PRE_CLEAN_TARGETS :=
IQOS_GUI_SRC :=
PREBUILT_OBJS :=
ifneq ($(LINUX_VERSION),2_6)
  ifeq ($(CONFIG_TREND_IQOS),y)
    ifneq ($(wildcard $(IQOS_DIR)),)
      PRE_LINK_TARGETS += $(IQOS_DIR)/lib/libiqos_interface.a
      PRE_CLEAN_TARGETS += iqos_interface_clean
      IQOS_SRCS := $(IQOS_DIR)/src/interface
      CFLAGS += -I$(IQOS_SRCS)
      CFLAGS += -I$(SRCBASE)/../components/opensource/jsonc/installbin/include/json-c
      LDFLAGS += -L$(TOP)/../../components/opensource/jsonc/installbin/lib
      LDFLAGS += -L$(INSTALLDIR)/libjsonc/usr/lib -ljson-c
      ifneq ($(wildcard $(TOP)/www/broadcom/cgi/cgi_iqos.c),)
        OBJS += cgi_iqos.o
        IQOS_GUI_SRC = cgi_iqos.c
      else
        PREBUILT_OBJS += cgi_iqos.o
      endif
      vpath %.c $(IQOS_SRCS)
    endif # IQOS_DIR
  endif # CONFIG_TREND_IQOS
endif # LINUX_VERSION

ifneq ($(CMWIFI),)
  CFLAGS += -I$(WL_CMWIFI_DIR)/libs/wlcsm/include
  LDFLAGS += -L$(INSTALL_DIR)/lib
endif # CMWIFI

# Adding Passpoint_gui.c dependency
ifeq ($(CONFIG_HSPOT),y)
  INCLUDE += -I$(PASSPOINT_DIR)/pkt
  INCLUDE += -I$(PASSPOINT_ROUTER)/shared/
  CFLAGS += $(INCLUDE)
  vpath %.c $(PASSPOINT_ROUTER)/shared/
  OBJS += passpoint_gui.o
endif

ifneq ($(LINUX_VERSION),2_6)
  ifeq ($(CONFIG_VISUALIZATION),y)
    OBJS += vis_gui.o
  endif

  ifeq ($(CONFIG_WBD),y)
    OBJS += cgi_wbd.o
  endif
endif # LINUX_VERSION

ifeq ($(CONFIG_EZC),y)
  OBJS += ezc.o
endif

ifneq ($(CONFIG_AIRIQ),)
  CFLAGS += -DWL_AIR_IQ
endif # CONFIG_AIRIQ

vpath %.c $(TOP)/shared $(SRCBASE)/shared
vpath %.c $(TOP)/www/broadcom/cgi
vpath %.o $(SRCBASE_ROUTER)/httpd/prebuilt

.PHONY: all
all: httpd $(if $(CMWIFI),,libwifihttp.so)

CFLAGS += -fPIC
NONE_LIB_OBJS := cgi.o cgi_filter.o cgi_firmware.o cgi_forward.o cgi_index.o \
  cgi_internal.o cgi_lan.o cgi_status.o cgi_wan.o httpd.o iqos_gui.o
LIB_OBJS :=$(filter-out $(NONE_LIB_OBJS),$(OBJS))

libwifihttp.so: $(LIB_OBJS) $(PRE_LINK_TARGETS)
	$(CC) $(LDFLAGS) -shared -o $@ $^ -Wl,-Tlinkerscript.ld

clean: $(PRE_CLEAN_TARGETS)
	rm -f $(OBJS) *~ httpd *.so

cgi_iqos.o: $(IQOS_GUI_SRC)
ifneq ($(wildcard cgi_iqos.c),)
	$(CC) $(CFLAGS) -c -o $@ $<
endif

install: all
ifneq ($(CMWIFI),)
	install -D httpd $(INSTALL_DIR)/sbin/httpd_wlan
	$(STRIP) $(INSTALL_DIR)/sbin/httpd_wlan
else ifeq ($(strip $(USE_EXTERNAL_HTTPD)),)
	install -D httpd $(INSTALLDIR)/usr/sbin/httpd
	$(STRIP) $(INSTALLDIR)/usr/sbin/httpd
else
	install -d $(INSTALLDIR)/lib
	install -m 755 libwifihttp.so $(INSTALLDIR)/lib
	$(STRIP) $(INSTALLDIR)/lib/libwifihttp.so
endif # CMWIFI

ifeq ($(strip $(USE_EXTERNAL_HTTPD)),)
httpd: $(OBJS) $(PREBUILT_OBJS) $(PRE_LINK_TARGETS)
	$(CC) -o $@ $^ $(CFLAGS) $(LDFLAGS)
else
httpd:
	@echo "external httpd is used"
endif

$(IQOS_DIR)/lib/libiqos_interface.a:
ifneq ($(wildcard $(IQOS_DIR)/src),)
	+$(MAKE) -C $(IQOS_DIR)/src/interface -I$(IQOS_DIR)/tdts/include
endif

iqos_interface_clean:
ifneq ($(wildcard $(IQOS_DIR)/src),)
	+$(MAKE) -C $(IQOS_DIR)/src/interface clean
endif

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
