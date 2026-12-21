#***********************************************************************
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
#***********************************************************************

CURR_DIR := $(CURDIR)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(word 1, $(BUILD_DIR))

default_bld:all
-include $(BUILD_DIR)/make.common

export TOP=$(WLSRCBASE)/router

INCLUDE += -I$(WL_CMWIFI_DIR)/mods/wlcsm_ext/include
INCLUDE += -I$(WLSRCBASE)/../components/wlioctl/include
INCLUDE += -I$(WLSRCBASE)/../components/proto/include
INCLUDE += -I$(WLSRCBASE)/wl/wlcsm_ext/include -I./include
INCLUDE += -I. -I.. -I$(WLSRCBASE)/include -I$(WLSRCBASE)/common/include -I$(WLSRCBASE)/shared -I$(WLSRCBASE)/router/shared -I$(WLSRCBASE)/wl/exe -I$(WLSRCBASE)/../components/shared
INCLUDE += -I$(WLSRCBASE)/security/secfrw/include -I$(WLSRCBASE)/supp/include -I$(WLSRCBASE)/shared/bcmwifi/include
ifeq ($(strip $(BUILD_RDKWIFI)),)
ifneq ($(CMWIFI_RDKB),)
INCLUDE += -I$(LINUXBUILDDIR)/include/rglinux/include
else
INCLUDE += -I$(LINUXDIR)/usr/include
endif # CMWIFI_RDKB
endif # BUILD_RDKWIFI

ifneq ($(SUPPORT_NO_WIFI_CMS),y)
INCLUDE += -I$(BUILD_DIR)/userspace/public/include/linux
INCLUDE += -I$(BUILD_DIR)/userspace/public/include
endif
ifneq ($(strip $(BUILD_RDKWIFI)),)
INCLUDE += $(CFLAGS)
CFLAGS := $(INCLUDE)
else
CFLAGS += $(INCLUDE)
endif
CFLAGS += -Wall
CFLAGS += -fPIC

DSLCPE_WLCSM_DEBUG :=0
# enable WLCSM DEBUG also requires to enable WLCSM_DEBUG in kernel file header wlcsm_ext/wlcsm_linux.h
ifeq ($(strip $(DSLCPE_WLCSM_DEBUG)),1)
CFLAGS  += -g
endif
CFLAGS += -DCMWIFI $(USR_CFLAGS)
CFLAGS += -DBCM_CSIMON_AP

LDFLAGS += -L. -L$(INSTALL_DIR)/lib -Wl,-rpath,$(CMS_LIB_RPATH) $(CMS_LIB_PATH) $(USR_LDFLAGS)

vpath %.c $(CURR_DIR)/src
vpath %.c $(WLSRCBASE)/shared/bcmwifi/src/ $(WLSRCBASE)/shared/ $(WLSRCBASE)/../components/bcmhal/src/

WLCSM_FILES = $(foreach x, $(shell find ./src -name \*.c) ,$(notdir $(x)))
WLCSM_OBJS = $(foreach x, $(WLCSM_FILES),$(x:.c=.o))

ifneq ($(strip $(BUILD_RDKWIFI)),)
OBJS = $(filter-out $(BSP_WLCSM_OBJS), $(WLCSM_OBJS)) bcmwifi_channels.o bcm_app_utils.o bcmxtlv.o
else
OBJS += $(WLCSM_OBJS) bcmwifi_channels.o bcm_app_utils.o
endif

STATIC_OBJS := $(filter-out wlcsm_lib_hspot.o, $(OBJS))
all: libwlcsm.so  libwlcsm.a

ifneq ($(strip $(WLCSM_FILES)),)
libwlcsm.so: $(OBJS)
ifeq ($(strip $(BUILD_RDKWIFI)),)
	$(CC) -Os -fPIC -shared -o libwlcsm.so $(OBJS) -lpthread
else
	$(AR) rv libwlcsm_cm.a $(OBJS)
	$(RANLIB) libwlcsm_cm.a
	$(CC) -fPIC -shared -o libwlcsm.so -Wl,--whole-archive libwlcsm.a  libwlcsm_cm.a -Wl,--no-whole-archive -lpthread
	#$(CC) -fPIC -shared -o libwlcsm.so -Wl,--whole-archive libwlcsm_all.a -Wl,--no-whole-archive -lpthread
endif
else
libwlcsm.so:
	cp -f libwlcsm-$(EXT_CPU_ARCH_NAME).so libwlcsm.so
endif
	install -m 755 libwlcsm.so $(INSTALL_DIR)/lib

install: all
	install -m 755 libwlcsm.so $(INSTALL_DIR)/lib

libwlcsm.a: $(STATIC_OBJS)
ifeq ($(strip $(BUILD_RDKWIFI)),)
	$(AR) -cvq $@ $(STATIC_OBJS)
else
	$(info "not needed")
endif

distclean clean:
	-rm -f *.o *.map *.d  *.d.* *.a
	-rm -f libwlcsm.so make.deprules
	-rm -rf doc
	-rm -rf $(CURR_DIR)/include/wlcsm_linux.h
	-rm -rf $(BUILD_DIR)/userspace/private/include/wlcsm_lib_api.h
	-rm -rf $(BUILD_DIR)/userspace/private/include/wlcsm_defs.h
	-rm -f $(INSTALL_DIR)/lib/libwlcsm.so
#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

-include $(BUILD_DIR)/make.deprules

-include $(OBJS:.o=.d)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
