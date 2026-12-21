#
# Router dhd_monitor Makefile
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

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)
# Component name for progress messages.
dhd_monitor_c := dhd_monitor

$(call .include,$(TOP)/.config)

CFLAGS += -g -Werror -Wall
CFLAGS += -Wstrict-prototypes
CFLAGS += -I. -I$(TOP)/shared -I$(SRCBASE)/include
CFLAGS += -I$(SRCBASE)/../components/shared
CFLAGS += -I$(SRCBASE)/../components/wlioctl/include
CFLAGS += -I$(SRCBASE)/../components/proto/include
CFLAGS += -I$(SRCBASE)/common/include -I$(SRCBASE)/shared/bcmwifi/include/

ifeq ($(strip $(BCA_HNDROUTER)),)
  CFLAGS += -I$(TOP)/busybox-1.x
endif

ifeq ($(BUILD_BCM_WLAUX),y)
  CFLAGS += -DDM_AUX_DRIVER_SUPPORT
endif

CFLAGS += -DDM_NO_NVRAM_RESTART
CFLAGS += -DCHECK_DUMPS_WHEN_INIT

LDFLAGS += -L$(TOP)/nvram -L$(PLATFORMDIR)/install/nvram/usr/lib -lnvram
LDFLAGS += -L$(TOP)/shared -L$(PLATFORMDIR)/install/shared/usr/lib \
   -lshared -lpthread
LDFLAGS += $(EXTRA_LDFLAGS)

# Can be set upstream.
DHD_BUILDDIR :=
DHD_INSTALL_SUBDIR := usr/sbin
DHD_TARGET := debug_monitor
OBJS := dhd_monitor.o kmem_monitor.o

# Local.
builddir := $(call .stdd,$(DHD_BUILDDIR))
objs := $(addprefix $(builddir),$(OBJS))
installdir := $(call .stdd,$(call .stdd,$(INSTALLDIR))$(DHD_INSTALL_SUBDIR))
target := $(builddir)$(DHD_TARGET)
installed := $(installdir)$(DHD_TARGET)

$(call .basic_cc_rule,$(dhd_monitor_c),$(builddir),,-MMD -MP)
.PRECIOUS: $(objs:%.o=%.d)
$(call .include,$(objs:%.o=%.d),-)
$(call .generate_mkdir_rules,$(builddir) $(installdir))

.PHONY: all
all: $(target)

.PHONY: install
install: $(installed)

$(target): $(objs) | $$(@D)
	$(call .nv_progress,LK,$(dhd_monitor_c))
	$(CC) -o $@ $^ $(LDFLAGS)

$(installed): $(target) | $$(@D)
	$(call .nv_progress,INSTALL,$(dhd_monitor_c))
	install $< $@
	$(STRIP) $@

clean:
	rm -f $(addprefix $(builddir),*.o *.d) $(target) $(installed)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
