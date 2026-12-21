#
# Linux QoS Management Application Makefile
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
# <<Broadcom-WL-IPTag/Proprietary>>
#
# $Id:  $
#

CFLAGS	+= -I. -I$(TOP)/shared -I$(SRCBASE_SYS)/include -I$(SRCBASE)/include -I$(SRCBASE_SYS)/../components/bcmhal/include
CFLAGS	+= -I$(SRCBASE)/../components/bcmhal/include -I$(SRCBASE)/../components/shared -I$(WLAN_ComponentIncPathA) -I$(SRCBASE_SYS)/common/include
CFLAGS	+= -Wall -Werror -Wunused
CFLAGS	+= -Wl,--build-id=md5

ifeq ($(CONFIG_QOSMGMT_MULTIAP),y)
CFLAGS += -DBCM_SMART_HAUL
CFLAGS   += -I$(TOP)/../apps/ieee1905
CFLAGS   += -I$(TOP)/../apps/appeventd
endif
CFLAGS	+= $(if $(WLAN_ComponentIncPathA),$(WLAN_ComponentIncPathA),$(addprefix -I,$(wildcard $(SRCBASE_SYS)/shared/bcmwifi/include)))
CFLAGS	+= -g -O2
LDFLAGS += -L$(TOP)/nvram -L$(INSTALLDIR)/nvram/usr/lib -lnvram
LDFLAGS += -L$(TOP)/shared -L$(INSTALLDIR)/shared/usr/lib -lshared
ifeq ($(CONFIG_QOSMGMT_MULTIAP),y)
LDFLAGS += -L$(TOP)/libbcmcrypto -L$(INSTALLDIR)/libbcmcrypto/usr/lib -lbcmcrypto
LDFLAGS += -L$(TOP)/../apps/ieee1905 -L$(INSTALLDIR)/ieee1905/usr/lib -lieee1905 -li5api
endif
LDFLAGS += $(EXTRA_LDFLAGS)

ifneq ($(CONFIG_EAP),y)
CFLAGS	+= -DENABLE_BACKTRACE
endif

ifeq ($(BUILD_NF_TABLES),y)
CFLAGS += -DSUPPORT_NF_TABLES
endif

vpath %.c $(SRCBASE_SYS)/shared $(SRCBASE)/shared $(WLAN_ComponentSrcDirsA) $(SRCBASE)/../components/bcmhal/src $(SRCBASE_SYS)/../components/bcmhal/src

all: qosmgmtd qm_cli

OBJS = qm_main.o qm_utils.o qm_qosmap.o qm_asr.o qm_reload.o

ifeq ($(CONFIG_QOSMGMT_MSCS_DISABLED),y)
CFLAGS	+= -DBCM_QOSMGMT_MSCS_DISABLED
else
OBJS	+= qm_mscs.o
endif

CFLAGS	+= -DBCM_QOSMGMT_R1

ifeq ($(BCM_QOSMGMT_REL), 2)
CFLAGS	+= -DBCM_QOSMGMT_R2
OBJS	+= qm_scs.o qm_dscp.o
endif
OBJS	+= qm_llapi_cmn.o
ifeq ($(CONFIG_QOSMGMT_MULTIAP),y)
OBJS	+= qm_mesh.o
OBJS	+= qm_mesh_utils.o
OBJS	+= qm_mlo_sh_utils.o
OBJS	+= qm_mlo_sh_algo.o
endif

CFLAGS	+= -DBCM_QOSMGMT_R4
OBJS	+= qm_dar.o

install: all
	install -d $(INSTALLDIR)/usr/sbin/
	install qosmgmtd $(INSTALLDIR)/usr/sbin/
	install qm_cli $(INSTALLDIR)/usr/sbin/

clean:
	rm -f *.o *.a *.so qosmgmtd qm_cli

${OBJS}: qm_main.h qm_utils.h qm_qosmap.h qm_mscs.h qm_asr.h qm_scs.h qm_dscp.h qm_llapi_cmn.h qm_mesh_utils.h qm_cli.h qm_mesh.h qm_mlo_sh_utils.h qm_mlo_sh_algo.h qm_reload.h qm_dar.h

qosmgmtd: bcmutils.o bcmstdlib_s.o ${OBJS}
	@echo "Compiling QoS Management App"
	$(CC) $(CFLAGS) $^ -o $@  $(LDFLAGS)

qm_cli: bcmstdlib_s.o qm_cli.o
	@echo "Compiling QoS Management CLI App"
	$(CC) $(CFLAGS) $^ -o $@  $(LDFLAGS)

$(BCMSTDARG_CFLAGS_OVERRIDE)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
