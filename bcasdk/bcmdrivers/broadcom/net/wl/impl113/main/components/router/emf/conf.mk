# Common build rules for configuration utilities.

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
# $Id: conf.mk 875661 2026-07-02 15:54:44Z $
#

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)

# CROSS is set upstream on make command line.
CROSS :=
CC := $(CROSS)gcc
AR := $(CROSS)ar
STRIP := $(CROSS)strip

CFLAGS := -Os -Wall -Werror -I$(SRCBASE)/include ${WLAN_StdIncPathA} \
  ${WLAN_ComponentIncPathA} -I$(SRCBASE)/common/include \
  -I$(SRCBASE_ROUTER)/shared

CFLAGS += $(USR_CFLAGS)

# Local.
builddir := $(call .stdd,$(CONF_BUILDDIR))
objs := $(addprefix $(builddir),$(OBJS))
installdir := $(call .stdd,$(call \
  .stdd,$(INSTALLDIR))$(call .stdd,$(CONF_TARGET)/$(CONF_INSTALL_SUBDIR)))
target := $(builddir)$(CONF_TARGET)
installed := $(installdir)$(CONF_TARGET)
# Component name for progress messages.
conf_c := $(CONF_TARGET)conf

$(call .basic_cc_rule,$(conf_c),$(builddir))
$(call .generate_mkdir_rules,$(builddir) $(installdir))

.PHONY: all install
ifneq ($(wildcard ./prebuilt),)
  all: | $(builddir)
	$(call .nv_progress,CP prebuilt,$(conf_c))
	-cp prebuilt/$(CONF_TARGET) $(target)

  install: all | $(installdir)
	$(call .nv_progress,INSTALL $(target),$(conf_c))
	-install -m 755 $(target) $(installed)
else
  all: $(target)

  $(target): $(objs) | $$(@D)
	$(call .nv_progress,LD,$(conf_c))
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)
	$(STRIP) $@

  install: $(installed)

  $(installed): $(target) | $$(@D)
	$(call .nv_progress,INSTALL,$(conf_c))
	install -m 755 $< $@
endif  # prebuilt

.PHONY:	clean
clean:
	rm -f $(addprefix $(builddir),*.o *~ core) $(target)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
