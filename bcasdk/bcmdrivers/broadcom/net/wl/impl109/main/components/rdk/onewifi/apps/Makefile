#
#  The Broadcom Wifi user space NL80211 test application program
#
#  Copyright 2026 Broadcom
#
#  This program is the proprietary software of Broadcom and/or
#  its licensors, and may only be used, duplicated, modified or distributed
#  pursuant to the terms and conditions of a separate, written license
#  agreement executed between you and Broadcom (an "Authorized License").
#  Except as set forth in an Authorized License, Broadcom grants no license
#  (express or implied), right to use, or waiver of any kind with respect to
#  the Software, and Broadcom expressly reserves all rights in and to the
#  Software and all intellectual property rights therein.  IF YOU HAVE NO
#  AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
#  WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
#  THE SOFTWARE.
#
#  Except as expressly set forth in the Authorized License,
#
#  1. This program, including its structure, sequence and organization,
#  constitutes the valuable trade secrets of Broadcom, and you shall use
#  all reasonable efforts to protect the confidentiality thereof, and to
#  use this information only in connection with your use of Broadcom
#  integrated circuit products.
#
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
#  "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
#  REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
#  OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
#  DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
#  NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
#  ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
#  CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
#  OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
#
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
#  BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
#  SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
#  IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
#  ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
#  OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
#  NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
#
#  <<Broadcom-WL-IPTag/Proprietary:>>
#
#  $Id: $
#
APP = wlnl_api
OBJS = wlnl_api.o

LIBNL_DIR = $(abspath $(ALLSRCBASE)/main/components/opensource/router_tools/libnl)
LIBS += -lshared -lnl-3 -lnl-genl-3 -lnl-route-3
LIBS += $(USR_LDFLAGS)

CFLAGS += $(USR_CFLAGS)
CFLAGS += -Iinclude
CFLAGS += -I../mods/include
CFLAGS += -I$(LIBNL_DIR)/include
CFLAGS += -I$(ALLSRCBASE)/main/components/wlioctl/include
CFLAGS += -I$(ALLSRCBASE)/main/components/proto/include
CFLAGS += -I$(ALLSRCBASE)/main/components/router/shared

# To compile main/src/dhd/exe/dhdu_nl80211.o
CFLAGS += -DNL80211 -DCONFIG_LIBNL30

# TODO: Remove if no sys in DEPS
SYS_PATH := $(ALLSRCBASE)/sys/src
MAIN_PATH := $(ALLSRCBASE)/main/src

ifneq ($(wildcard $(SYS_PATH)),)
  CFLAGS += -I$(SYS_PATH)/include
  CFLAGS += -I$(SYS_PATH)/dhd/exe
  CFLAGS += -I$(SYS_PATH)/shared/bcmwifi/include

  vpath %.c src $(SYS_PATH)/dhd/exe
else
  CFLAGS += -I$(MAIN_PATH)/include
  CFLAGS += -I$(MAIN_PATH)/dhd/exe
  CFLAGS += -I$(MAIN_PATH)/shared/bcmwifi/include

  vpath %.c src $(MAIN_PATH)/dhd/exe
endif

all: $(APP)

install: all
	install -m 0755 $(APP) $(INSTALL_DIR)/sbin
	$(STRIP) $(INSTALL_DIR)/sbin/$(APP)

clean:
	-rm -f $(APP) *.o

$(APP): $(OBJS)
	$(CC) -o $@ $(OBJS) -s -Os -fomit-frame-pointer -L$(LIBDIR) -lc -lgcc_s $(LIBS)

%.o: %.c
	$(CC) -c $(CFLAGS) -o $@ $<
