# Nvram lib and apps Makefile
#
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

ifneq ($(SUPPORT_NO_WIFI_CMS),y)
LIBS = -lcms_msg $(CMS_COMMON_LIBS) -ldl -lnvram
else
LIBS = -ldl -lnvram
endif
#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(word 1, $(BUILD_DIR))

-include $(BUILD_DIR)/make.common

# Include common, hash, and netlink functions from unfnvram.
UNFNVRAMOBJS = nvram_common.o nvram_hash.o nvram_netlink.o

WIRELESS_DRIVER_PATH:=$(WLSRCBASE)
INC_WIRELESS_DRIVER_PATH:=$(WIRELESS_DRIVER_PATH)/include

#
# Private apps and libs are allowed to include header files from the
# private and public directories.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_INCLUDE_PATHS := -I.\
                         -I$(BUILD_DIR)/userspace/public/include  \
                         -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
                         -I$(BUILD_DIR)/userspace/private/include  \
                         -I$(WL_CMWIFI_DIR)/apps/nvram/include

# obviously, this app needs to access kernel headers
ALLOWED_INCLUDE_PATHS += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)  \
                         -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
                         -I$(INC_BRCMSHARED_PUB_PATH)/$(BRCM_BOARD) \
                         -I$(BUILD_DIR)/shared/broadcom/include/$(BRCM_BOARD) \
                         -I$(BUILD_DIR)/shared/opensource/include/$(BRCM_BOARD) \
                         -I$(INC_WIRELESS_DRIVER_PATH) \
                         -I$(WIRELESS_DRIVER_PATH)/common/include \
                         -I$(WIRELESS_DRIVER_PATH)/bcmcrypto \
                         -I$(WIRELESS_DRIVER_PATH)/shared \
                         -I$(WIRELESS_DRIVER_PATH)/router/shared \
                         -I$(WIRELESS_DRIVER_PATH)/wl/wlcsm_ext/include \
                         -I$(WIRELESS_DRIVER_PATH)/../components/shared

ALLOWED_INCLUDE_PATHS += -I$(WLSRCBASE)/../components/wlioctl/include
ALLOWED_INCLUDE_PATHS += -I$(WLSRCBASE)/../components/proto/include
ALLOWED_INCLUDE_PATHS += -I$(WL_CMWIFI_DIR)/mods/wlcsm_ext/include
ifneq ($(CMWIFI),)
ifneq ($(CMWIFI_RDKB),)
ALLOWED_INCLUDE_PATHS += -I$(LINUXBUILDDIR)/include/rglinux/include
else
ALLOWED_INCLUDE_PATHS += -I$(LINUXDIR)/usr/include
endif # CMWIFI_RDKB
endif # CMWIFI

ifeq ($(DSLCPE_WLCSM_EXT),1)
CFLAGS += -DDSLCPE_WLCSM_EXT
ALLOWED_INCLUDE_PATHS += -I$(WL_CMWIFI_DIR)/libs/wlcsm/include
ifeq ($(UNFNVRAMOBJS),)
# Link to libwlcsm only if UNFNVRAM is not used.
WLCSM_LIB := -L$(INSTALL_DIR)/lib -lwlcsm
LIBS += $(USR_LDFLAGS)
else
LIBS += $(filter-out -lwlcsm, $(USR_LDFLAGS))
endif # UNFNVRAMOBJS
endif # DSLCPE_WLCSM_EXT

CFLAGS += $(USR_CFLAGS)
CFLAGS += $(ALLOWED_INCLUDE_PATHS)
ifeq ($(BUILD_PASSPOINT_R2),y)
CFLAGS += -DPASSPOINT_R2_SUPPORT
endif
ifeq ($(SUPPORT_NO_WIFI_CMS),y)
CFLAGS += -DSUPPORT_NO_WIFI_CMS
endif
ifneq ($(CM_BUILDROOT),)
CFLAGS += -DCM_BUILDROOT
endif

CFLAGS += -fPIC

LIBDIR ?= .
#
# Private apps and libs are allowed to link with libraries from the
# private and public directories.
#
# WARNING: Do not modify this section unless you understand the
# license implications of what you are doing.
#
ALLOWED_LIB_DIRS := /lib:/lib/public:/lib/private

%.o: %.c
	$(CC) -c $(CFLAGS) -o $@ $<

all:  libnvram nvram

dynamic: all

LIBOBJS = nvram_shared.o nvram_ext.o brcm_generic_lock.o

# memcpy_s/memset_s (bcmstdlib_s.c) live outside this component's own tree.
vpath %.c $(WIRELESS_DRIVER_PATH)/shared
LIBOBJS += bcmstdlib_s.o

ifneq ($(UNFNVRAMOBJS),)
CFLAGS += -DUNFNVRAM -I../unfnvram

LIBOBJS += $(UNFNVRAMOBJS)
vpath %.c ../unfnvram
endif # UNFNVRAMOBJS

libnvram: $(LIBOBJS)
	$(LD) -shared -soname libnvram.so -o libnvram.so $(LIBOBJS) -L$(LIBDIR) $(WLCSM_LIB)
	install -m 755 libnvram.so $(INSTALL_DIR)/lib
	$(STRIP) $(INSTALL_DIR)/lib/libnvram.so

main.o: main.c
	$(CC) -c $(filter-out -fPIC, $(CFLAGS)) -o $@ $<

nvram: libnvram main.o
	$(CC) -o $@ main.o -s -Os -fomit-frame-pointer $(CMS_LIB_PATH) -L$(LIBDIR) -L$(EXTRALIBDIR) -lc -lgcc_s $(LIBS)

install: nvram
	install -m 755 libnvram.so $(INSTALL_DIR)/lib
	$(STRIP) $(INSTALL_DIR)/lib/libnvram.so
	install -m 755 nvram $(INSTALL_DIR)/sbin
	$(STRIP) $(INSTALL_DIR)/sbin/nvram

clean:
	-rm -f libnvram.so nvram *.o

#
# Include the rule for making dependency files.
# The '-' in front of the second include suppresses
# error messages when make cannot find the .d files.
# It will just regenerate them.
# See Section 4.14 of Gnu Make.
#

-include $(BUILD_DIR)/make.deprules

#-include $(OBJS:.o=.d)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
