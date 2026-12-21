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

mfdir := $(dir $(lastword $(MAKEFILE_LIST)))
include $(abspath $(mfdir)../../../components/bcmutils/make/utils.mk)

# Declare our standard make preferences and crank up strictness.
$(call .bcmstd,1)

CFGDIR := config/
EXE := afcmd
KEYSDIR := keys/
OBJDIR := obj/
OUTDIR := bin/
PBTDIR := prebuilt/
depsdir := deps/

SUBDIRS := src $(addprefix src/,async cjson conffile crypto cutils file \
  host_validation http ios_validation launch logger)

AFCMD_SRC_DIR := src/
ifneq ($(wildcard $(AFCMD_SRC_DIR)),)
  AFCMD_INSTALL_DEP := $(OUTDIR)$(EXE)
endif

ifneq ($(findstring musl,$(TOOLCHAIN_TOP)),)
  AFCMD_STDLIB := musl
else
  AFCMD_STDLIB := glibc
endif

afcmd_pbt_exe := $(EXE)_$(PROFILE_ARCH)_$(AFCMD_STDLIB)

# Make 'all' the default target.
.PHONY: all
all:

ifneq ($(CM_BUILDROOT),)
$(call .sinclude,$(abspath $(BUILD_DIR)/make.common))
$(call .sinclude,$(abspath $(BUILD_DIR)/make.wlan))
else
$(call .include,$(abspath $(BUILD_DIR)/make.common))
$(call .include,$(abspath $(BUILD_DIR)/make.wlan))
endif

ALLOWED_INCLUDE_PATHS += \
  -I. \
  -I$(BUILD_DIR)/userspace/public/include  \
  -I$(BUILD_DIR)/userspace/private/include  \
  -I$(BCM_FSBUILD_DIR)/private/include \
  -I$(BCM_FSBUILD_DIR)/public/include

# Private apps and libs are allowed to link with libraries from the
# private and public directories.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_LIB_DIRS := /lib:/public/lib:/private/lib

.PHONY: conditional_build
ifneq ($(strip $(BUILD_AFC)),)
  conditional_build: $(OUTDIR)$(EXE)
else
  conditional_build:; @:$(info Skipping $(EXE) (not configured))
endif

all: conditional_build

#CFLAGS += -Wall -Werror
CFLAGS += -s -O2
CFLAGS += -D_GNU_SOURCE
ifeq ($(DEBUG_BUILD),1)
CFLAGS += -DDEBUG -DLOGGER_MAX_LEVEL=LOG_LEVEL_TRACE
CFLAGS += -DATTESTATION_ACCEPT_DEVEL_APPS
endif

SRCS := $(wildcard *.c $(foreach fd,$(SUBDIRS),$(fd)/*.c))
OBJS := $(addprefix $(OBJDIR),$(notdir $(SRCS:%.c=%.o)))

IFLAGS := -I. $(addprefix -I,$(SUBDIRS) \
  $(BCM_FSBUILD_DIR)/public/include \
  $(BUILD_DIR)/userspace/private/include \
  $(SRCBASE)/include \
  ../locpold/include \
  $(TOP)/shared)
ifneq ($(CM_BUILDROOT),)
IFLAGS += -I$(SRCBASE)/../../cmwifi/apps/nvram/include
CFLAGS += -DCM_BUILDROOT
endif

LIBS := -lssl -lcrypto -lm -levent -levent_openssl -levhtp -lcbor
LIBS += -ljansson -lcjose -lcrypt -lshared -lnvram
LIB_DIRS := -L$(INSTALL_DIR)/lib -L$(BCM_FSBUILD_DIR)/public/lib \
  -L$(INSTALL_DIR)/shared/usr/lib -L$(abspath $(mfdir)../../router/shared/)
ifneq ($(CM_BUILDROOT),)
LIB_DIRS += -L$(SRCBASE)/../../cmwifi/apps/nvram
endif

INSTALLDIR_AFCMD := $(INSTALLDIR)/afcmd/
INSTALLDIR_AFCMD_BIN := $(INSTALLDIR_AFCMD)usr/sbin/
INSTALLDIR_AFCMD_ETC := $(INSTALLDIR_AFCMD)etc/afc/afcmd/

.PHONY: install
install: $(AFCMD_INSTALL_DEP) | \
  $(INSTALLDIR_AFCMD) $(INSTALLDIR_AFCMD_BIN) \
  $(INSTALLDIR_AFCMD_ETC)
	# If the exe exists, copy it, otherwise die.
	$(if $(wildcard $(PBTDIR)$(afcmd_pbt_exe)), \
	  cp -a $(PBTDIR)$(afcmd_pbt_exe) $(INSTALLDIR_AFCMD_BIN)$(EXE); \
	  chmod +x $(INSTALLDIR_AFCMD_BIN)$(EXE); \
	  $(STRIP) $(INSTALLDIR_AFCMD_BIN)$(EXE), \
	  $(warning WARNING: \
	    No afcmd binary found for PROFILE_ARCH=$(PROFILE_ARCH) \
	    AFCMD_STDLIB=$(AFCMD_STDLIB)))
	cp -a $(CFGDIR)bcm-afcmd.conf $(INSTALLDIR_AFCMD_ETC)afcmd.conf
ifeq ($(RELEASE_BUILD),)
	$(if $(wildcard $(KEYSDIR)), \
	  cp -a -t $(INSTALLDIR_AFCMD_ETC) \
	  $(KEYSDIR)afcm_server_cert.pem \
	  $(KEYSDIR)afcm_server_key.pem \
	  $(KEYSDIR)cacert.pem \
	  $(KEYSDIR)android_integrity_decryption.jwk \
	  $(KEYSDIR)android_integrity_verification.jwk \
	  $(KEYSDIR)android_integrity_adminsdk_key.json \
	  $(KEYSDIR)firebase_adminsdk_key.json,)
endif

# Generate rules for creating all these directories.
$(call .generate_mkdir_rules,$(OUTDIR) $(INSTALLDIR_AFCMD) \
  $(INSTALLDIR_AFCMD_BIN) $(INSTALLDIR_AFCMD_ETC) $(PBTDIR))

# Tell make where to look for *.c files.
vpath %.c $(dir $(SRCS))

# Generate a .c => .o rule with auto-dependency-generation logic.
$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(IFLAGS),,$(OBJDIR),$(depsdir),1)

# Link the final executable.
$(OUTDIR)$(EXE): $(OBJS) | $$(@D) $(PBTDIR)
	$(strip $(CC) -o $@ $(OBJS) \
	  $(BCM_LD_FLAGS) $(BCM_RPATH_LINK_OPTION) $(LIB_DIRS) $(LIBS))
	cp -a $(OUTDIR)$(EXE) $(PBTDIR)$(afcmd_pbt_exe)

.PHONY: clean
clean: cleanups := $(wildcard $(OBJDIR) $(depsdir) $(OUTDIR)$(EXE) \
  $(if $(INSTALLDIR),$(INSTALLDIR_AFCMD)))
clean:
	$(if $(cleanups),@set -x; $(RM) -r $(cleanups))

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: GNUmakefile
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
