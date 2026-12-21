#
# Linux ieee1905 Makefile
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
# $Id: Makefile 712953 2017-07-27 06:29:01Z $
#

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)
# Component name for progress messages.
ieee1905_c := ieee1905

define usage
Usage: $$(MAKE) -C <this-dir>
Key external variables:
  - TOP, top code directory.
  - SRCBASE, source directory.
  - IEEE1905_BUILDDIR, directory for build artifacts.
  - INSTALLDIR, directory to install results.
  - CC, compiler/linker command.
  - STRIP, strip image command.
  - CFLAGS, compiler flags.
endef

USEBCMUSCHED := 1
IEEE1905_INSTALLDIR := $(INSTALLDIR)/ieee1905

CFLAGS += $(if \
  $(WLAN_ComponentIncPath),$(WLAN_ComponentIncPath),$(addprefix \
  -I,$(wildcard $(SRCBASE)/shared/bcmwifi/include)))
CFLAGS += $(addprefix -I, \
    . \
    $(TOP)/shared \
    $(WPSSOURCE_DIR)/common/include \
    $(addprefix $(SRCBASE)/, \
      include \
      include/bcmcrypto \
      ../components/bcmcrypto/include \
      ../components/wlioctl/include \
      ../components/proto/include \
      ../components/shared/proto \
      common/include/proto) \
    $(WPSSOURCE_DIR)/brcm_apps/include) \
  $(WLAN_StdIncPathA)
CFLAGS += -Wall -Werror -O2 -g -fPIC \
  -DWIRELESS -DSUPPORT_BRIDGE_DEDICATED_PORT -DSUPPORT_FBCTL \
  -DSUPPORT_IEEE1905_AUTO_WDS -DSUPPORT_FCCTL -DWANDEV_SUPPORT
ifeq ($(USEBCMUSCHED),1)
  CFLAGS += -DUSEBCMUSCHED
endif #USEBCMUSCHED

# For Plugfest branch only. TODO: Remove in production branch.
ifeq ($(BUILD_WLAN_TESTBED_AP),y)
  CFLAGS += -DMULTIAP_PLUGFEST
endif

# CFLAGS += -DSUPPORT_IEEE1905_FM -DIEEE1905_KERNEL_MODULE_PB_SUPPORT
# CFLAGS += -DSUPPORT_ETHSWCTL

LDFLAGS := $(EXTRA_LDFLAGS) \
  -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared -lpthread \
  -L$(TOP)/nvram -L$(INSTALLDIR)/nvram/usr/lib -lnvram \
  -L$(TOP)/libbcmcrypto -L$(INSTALLDIR)/libbcmcrypto/usr/lib -lbcmcrypto

ifeq ($(BUILD_ASAN),y)
  CFLAGS := $(filter-out -O% -g% -s,$(CFLAGS)) -Og -g3 \
    -fsanitize=address -fsanitize-recover=address \
    -U_FORTIFY_SOURCE -fno-omit-frame-pointer -fno-common \
    --param asan-instrumentation-with-call-threshold=0 \
    -Wno-stringop-truncation
  LDFLAGS += -fsanitize=address
  STRIP := /bin/touch
endif

LI5_LIB	:= libi5api.so
LI5_LIB_OBJS:= i5api.o

IEEE1905_LIB := libieee1905.so
IEEE1905_LIB_SRCS := $(wildcard ieee*.c)
IEEE1905_LIB_OBJS := $(sort $(IEEE1905_LIB_SRCS:.c=.o))

I5_EXE	:= i5ctl
I5_EXE_SRCS	:= $(wildcard i5ctl*.c)
I5_EXE_OBJS	:= $(sort $(I5_EXE_SRCS:.c=.o))

# Can be set upstream.
IEEE1905_BUILDDIR :=
IEEE1905_INSTALL_SUBDIR_LIB := usr/lib
IEEE1905_INSTALL_SUBDIR_BIN := usr/sbin

# Local.
builddir := $(call .stdd,$(IEEE1905_BUILDDIR))
installdir := $(call .stdd,$(IEEE1905_INSTALLDIR))
targets :=
installed :=

# Evaluate install target.
# $(call .install_target,<target_name>)
# Eg. if target name $1 is ieee1905_lib and installdir is cc/dd/:
# return cc/dd/$(IEEE1905_INSTALL_SUBDIR_LIB)/$(notdir $(ieee1905_lib)) =
#   cc/dd/usr/lib/libieee1905.so
.install_target = $(if $($1),$(installdir)$(IEEE1905_INSTALL_SUBDIR_$(if \
  $(findstring lib,$1),LIB,BIN))/$(notdir $($1)))

# Set up and accumulate build and install targets.
# $(call .st_targets,<target_name>)
# The shell construct converts target name to upper case.
# Eg. if target name $1 is ieee1905_lib and builddir is aa/bb:
# $$(t_upper) = IEEE1905_LIB
# $$($$(t_upper)) = $(IEEE1905_LIB) = libieee1905.so
# $$($$(t_upper)_OBJS) = $(IEEE1905_LIB_OBJS) = ieee1905.o ieee1905_aessiv.o ...
# ieee1905_lib = aa/bb/libieee1905.so
# ieee1905_lib_objs = aa/bb/ieee1905.o ieee1905_aessiv.o \
#   aa/bb/ieee1905_aessiv.o ...
define .set_targets
$(eval \
  t_upper := $$(shell w=$1;echo $$$${w^^*})
  $1_objs := $$(addprefix $(builddir),$$($$(t_upper)_OBJS))
  $1 := $$(addprefix $(builddir),$$($$(t_upper)))
  targets += $$($1)
  installed += $$(call .install_target,$1)
)
endef

# Loader rule.
# $(call .ld_rule,<target_name>,<deps>,<flags>,<ld_flags>)
define .ld_rule
$(eval \
  $$($1): $$($1_objs) $2 | $$$$(@D)
	$$(call .nv_progress,LD,$(ieee1905_c))
	$(CC) $3 -o $$@ $$^ $4
)
endef

# Install rule.
# $(call .inst_rule,<target_name>)
define .inst_rule
$(eval \
  $$(call .install_target,$1): $$($1) | $$$$(@D)
	$$(call .nv_progress,INSTALL,$(ieee1905_c))
	install $$< $$@
	$(STRIP) $$@
)
endef

# List of target variable names.
# Eg. $(ieee1905_lib) evaluates to $(builddir)libieee1905.so after
# calling .set_targets.
target_names := ieee1905_lib i5_exe li5_lib

# Set targets and their dependencies.
$(foreach tn,$(target_names),$(call .set_targets,$(tn)))

# Set loader rules.
$(call .ld_rule,li5_lib,,-shared)
$(call .ld_rule,ieee1905_lib,$(li5_lib),-shared,$(LDFLAGS))
$(call .ld_rule,i5_exe,$(li5_lib),,$(LDFLAGS))

# Set install rules.
$(foreach tn,$(target_names),$(call .inst_rule,$(tn)))

$(call .basic_cc_rule,$(ieee1905_c),$(builddir))
$(call .generate_mkdir_rules,$(builddir) $(dir $(installed)))

.PHONY: all
all: $(targets)

.PHONY: install
install: $(installed)

.PHONY: clean
clean:
	rm -f $(addprefix $(builddir),*.o) $(targets)

.PHONY: help
help:
	@$(info $(usage))

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
