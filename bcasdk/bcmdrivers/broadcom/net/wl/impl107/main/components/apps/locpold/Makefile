#
# Linux Makefile to build geo location policy daemon (locpold), lib, ...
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

define usage

Usage: make [CFLAGS=...] [INSTALLDIR=...] [SRCBASE=...] [TOP=...]
  Location policy daemon depends on other components, such as bcmutils.
  Need to pass CFLAGS, INSTALLDIR and SRCBASE as command line arguments.

  Set LOCPOL_LIB_STATIC=y for static lib instead of shared lib allowing the
  developer to just replace locpold on the router rather than requiring a web
  update.

  CFLAGS  - Platform and processor specific flags and paths to external
            components header files.
  SRCBASE - Source base of external components
  TOP     - path to components/router
  INSTALLDIR - Destination location to install the daemon and shared libraries.
endef

mfdir := $(dir $(lastword $(MAKEFILE_LIST)))
include $(abspath $(mfdir)../../../components/bcmutils/make/utils.mk)

# Declare our standard make preferences and crank up strictness.
$(call .bcmstd,1)

# Require CFLAGS, INSTALLDIR, and SRCBASE are set.
$(foreach var,CFLAGS INSTALLDIR SRCBASE TOP,$(if $($(var)),,\
  $(error Error: $(var) is unset. $(usage))))

LOCPOL_BIN_DIR := bin/
LOCPOL_DEP_DIR := deps/
LOCPOL_SRC_DIR := src/
LOCPOL_INC_DIR := include/
LOCPOL_PBT_DIR := prebuilt/

LOCPOLD_NAME := locpold
LOCPOLD_INSTALLDIR := $(INSTALLDIR)/$(LOCPOLD_NAME)/
LOCPOLD := $(LOCPOL_BIN_DIR)$(LOCPOLD_NAME)

ifneq ($(findstring musl,$(TOOLCHAIN_TOP)),)
  LOCPOLD_STDLIB := musl
else
  LOCPOLD_STDLIB := glibc
endif

# PROFILE_ARCH comes from the top level makefile.
LOCPOLD_PBT_BIN := $(LOCPOLD_NAME)_$(PROFILE_ARCH)_$(LOCPOLD_STDLIB)
LOCPOLD_PBT := $(LOCPOL_PBT_DIR)$(LOCPOLD_PBT_BIN)

ifeq ($(CM_BUILDROOT),)
TARGET := $(LOCPOLD)
else
override TARGET  := $(LOCPOLD)
endif # CM_BUILDROOT

IFLAGS += \
  -I$(call .chopd,$(LOCPOL_INC_DIR)) \
  -I$(TOP)/shared \
  -I$(SRCBASE)/include \
  -I$(SRCBASE)/common/include \
  -I$(SRCBASE)/common/include/proto \
  -I$(SRCBASE)/../components/bcmhal/include \
  -I$(SRCBASE)/../components/proto/include \
  -I$(SRCBASE)/../components/shared \
  -I$(SRCBASE)/../components/shared/proto \
  -I$(SRCBASE)/../components/wlioctl/include \
  -I$(SRCBASE)/../components/math/include \
  -I$(BCM_FSBUILD_DIR)/public/include

ifeq ($(LOCPOLD_MESH_SUPPORT),y)
  IFLAGS += -I$(SRCBASE)/../components/apps/ieee1905
  IFLAGS += -I$(SRCBASE)/../components/apps/wbd2/hld
endif

IFLAGS += $(if $(WLAN_ComponentIncPath),$(WLAN_ComponentIncPath),$(addprefix \
  -I,$(wildcard $(SRCBASE)/shared/bcmwifi/include)))
CFLAGS += $(IFLAGS)

CFLAGS += -DBCMDBG -g -s -O2 -Wall -Werror -fPIC

ifeq ($(LOCPOLD_MESH_SUPPORT),y)
  CFLAGS += -DLOCPOL_MESH
endif

ifneq ($(NO_BCMINTERNAL), 1)
  CFLAGS += -DBCMINTERNAL
endif

LDFLAGS += $(EXTRA_LDFLAGS)
ifneq ($(BCM_FSBUILD_DIR),)
LDFLAGS += -L$(BCM_FSBUILD_DIR)/lib -L$(BCM_FSBUILD_DIR)/public/lib \
  -L$(BCM_FSINSTALL_DIR)/lib
endif
LDFLAGS += -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared
LDFLAGS += -L$(TOP)/nvram -lnvram -lm
LDFLAGS += -L$(TOP)/libbcmcrypto -lbcmcrypto

ifeq ($(LOCPOLD_MESH_SUPPORT),y)
  LDFLAGS += -L$(SRCBASE)/../components/apps/ieee1905 -lieee1905 -li5api
  LDFLAGS += -L$(SRCBASE)/../components/apps/wbd2/hld -lwbdhld
endif

ifneq ($(or $(RDK_BUILD),$(CM_BUILDROOT)),)
  LDFLAGS += -ljson-c
endif

vpath %.c $(SRCBASE)/shared/bcmwifi/src $(LOCPOL_SRC_DIR)

LOCPOL_SRCS := \
  locpol.c \
  locpol_config.c \
  locpol_nmea.c \
  locpol_nvram.c \
  locpol_sched.c \
  locpol_sm.c \
  locpol_socket.c \
  locpol_utils.c \
  locpold.c

ifeq ($(LOCPOLD_MESH_SUPPORT),y)
  LOCPOL_SRCS += locpol_mesh.c
endif

LOCPOL_OBJS := $(patsubst %.c,$(LOCPOL_BIN_DIR)%.o,$(LOCPOL_SRCS))

ifneq ($(wildcard $(LOCPOL_SRC_DIR)),)
  LOCPOLD_INSTALL_DEP := $(TARGET)
endif

$(call \
  .generate_mkdir_rules,$(addprefix $(LOCPOLD_INSTALLDIR),usr/sbin) \
  $(LOCPOL_PBT_DIR))
$(call \
  .generate_c2o_rules,$(CC),$(CFLAGS) $(IFLAGS),,$(LOCPOL_BIN_DIR), \
  $(LOCPOL_DEP_DIR),1)

.PHONY: all
all:

$(LOCPOLD): $(LOCPOL_OBJS) | $$(@D) $(LOCPOL_PBT_DIR)
	$(CC) -o $@ $(LOCPOL_OBJS) $(LDFLAGS)
# Copy the binary into the prebuilt folder.
	cp -a $(LOCPOLD) $(LOCPOLD_PBT)

all: $(TARGET)

.PHONY: install
install: $(LOCPOLD_INSTALL_DEP) | \
  $(addprefix $(LOCPOLD_INSTALLDIR),usr/sbin) $(LOCPOL_PBT_DIR)
# Now copy to router install directory from prebuilt.
	$(info searching for locpold in $(LOCPOLD_PBT))
	$(if $(wildcard $(LOCPOLD_PBT)), \
	  cp -a $(LOCPOLD_PBT) $(LOCPOLD_INSTALLDIR)usr/sbin/$(LOCPOLD_NAME); \
	  chmod +x $(LOCPOLD_INSTALLDIR)usr/sbin/$(LOCPOLD_NAME); \
	  $(STRIP) $(LOCPOLD_INSTALLDIR)usr/sbin/$(LOCPOLD_NAME), \
	  $(warning WARNING: No locpold binary found for \
	    PROFILE_ARCH=$(PROFILE_ARCH) \
	    LOCPOLD_STDLIB=$(LOCPOLD_STDLIB)))

.PHONY: clean
clean:
	$(RM) -r bin

.PHONY: help
help:
	@$(info $(usage))

.PHONY: docs
docs:
	doxygen ./docs/doxy.cfg

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: GNUmakefile
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
