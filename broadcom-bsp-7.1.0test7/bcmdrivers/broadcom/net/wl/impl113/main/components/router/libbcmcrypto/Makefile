# Linux router libbcmcrypto build makefile.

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
# $Id: Makefile 873988 2026-06-08 16:03:24Z $
#

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)
# Component name for progress messages.
libbcmcrypto_c := libbcmcrypto

$(call .include,$(TOP)/.config)

CFLAGS += -Wsign-compare -I. -I../httpd -I$(SRCBASE)/include \
  ${WLAN_StdIncPathA} ${WLAN_ComponentIncPathA} \
  -I$(SRCBASE)/../components/shared \
  -I$(SRCBASE)/../components/wlioctl/include \
  -I$(SRCBASE)/../components/proto/include -I$(SRCBASE)/common/include \
  -Wall -fPIC
# CFLAGS += -g -DDEBUG
CFLAGS += -s
LDFLAGS += -L.

ifeq ($(ARCH),arm64)
  CFLAGS += -DBN64_BIT
endif

# check user arch.
ifeq ($(USER_ARCH),aarch64)
  CFLAGS += -DBN64_BIT
endif

ifeq ($(BUILD_ASAN), y)
  CFLAGS := $(filter-out -O% -g% -s, $(CFLAGS)) -Og -g3
  CFLAGS += -fsanitize=address -fsanitize-recover=address \
    -U_FORTIFY_SOURCE -fno-omit-frame-pointer -fno-common \
    --param asan-instrumentation-with-call-threshold=0 \
    -Wno-stringop-truncation
  LD_FLAGS += -fsanitize=address
  STRIP := /bin/touch
endif

vpath %.c $(WLAN_StdSrcDirsA) $(WLAN_ComponentSrcDirsA)
vpath %.o $(SRCBASE_ROUTER)/libbcmcrypto/prebuilt

OBJS := aes.o aeskeywrap.o rijndael-alg-fst.o dh.o bn.o passhash.o md5.o \
  rc4.o random.o sha2.o sha2x.o
ifneq ($(CONFIG_WPS)$(CONFIG_WSCCMD)$(CONFIG_MFP),)
  OBJS += sha256.o hmac_sha256.o
endif
ifneq ($(CONFIG_WBD),)
  OBJS += siv.o aessiv.o
endif

# Can be set upstream.
LIBBCMCRYPTO_BUILDDIR :=
LIBBCMCRYPTO_INSTALL_SUBDIR := usr/lib
LIBBCMCRYPTO_TARGET := libbcmcrypto.so
ifneq ($(CMWIFI),)
  INSTALLDIR := $(INSTALL_DIR)
endif

# Local.
builddir := $(call .stdd,$(LIBBCMCRYPTO_BUILDDIR))
objs := $(addprefix $(builddir),$(OBJS))
installdir := $(call .stdd,$(call \
  .stdd,$(INSTALLDIR))$(LIBBCMCRYPTO_INSTALL_SUBDIR))
target := $(builddir)$(LIBBCMCRYPTO_TARGET)
installed := $(installdir)$(LIBBCMCRYPTO_TARGET)

$(call .basic_cc_rule,$(libbcmcrypto_c),$(builddir))
$(call .generate_mkdir_rules,$(builddir) $(installdir))

.PHONY: all
all: $(target)

.PHONY: install
install: $(installed)

$(target): $(objs) | $$(@D)
	$(call .nv_progress,LD,$(libbcmcrypto_c))
	$(CC) -shared -o $@ $^

$(installed): $(target) | $$(@D)
	$(call .nv_progress,INSTALL,$(libbcmcrypto_c))
	install -m 755 $< $@
	$(STRIP) $@

clean:
	rm -f $(addprefix $(builddir),*.o *.so)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
