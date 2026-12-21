# Makefile for wl.exe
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
# $Id: GNUmakefile 878933 2026-09-14 02:36:00Z $

# Work out the directory of this file.
mfdir := $(dir $(lastword $(MAKEFILE_LIST)))

include $(abspath $(mfdir)/../../../components/bcmutils/make/utils.mk)

# Derive the top of the original checkout.
WL_TOP := $(call .stdd,$(call .find_up,.,.wlbase .gclient))

# Enable use of $$(@D).
.SECONDEXPANSION:

WLAN_ComponentsInUse := bcmwifi ppr math bcmcrypto
$(call .include,$(abspath $(mfdir)../../makefiles)/WLAN_Common.mk)

SRCBASE := $(WLAN_SrcBaseR)

# Ensure this has a trailing / even when overridden from the cmdline.
override OBJDIR  := $(call .stdd,$(or $(OBJDIR),obj/))

# Derive TARGETARCH etc.
$(call .include,$(abspath $(SRCBASE)/Makerules))

CFLAGS += $(WLAN_StdIncPathR) $(WLAN_ComponentIncPathR)

ifeq ($(CONFIG_WLEXE),y)
  CFLAGS += -fno-strict-aliasing -O2 -s
else
  CFLAGS += -fno-strict-aliasing -O2
endif

# Use newer 11ac ratespec for wl command line
CFLAGS += -DD11AC_IOTYPES

# Enable WL11AC_160 for utility code
CFLAGS += -DWL11AC_160

# Use opaque PPR structures
CFLAGS += -DPPR_API

#ifdef WLCNT
CFLAGS += -DWLCNT
#endif

#ifdef WL_POLL_IDLE_STA
CFLAGS += -DWL_POLL_IDLE_STA
#endif

#ifdef WL_KEY_CACHE
CFLAGS += -DWL_KEY_CACHE
#endif

#ifdef WIFI_ACT_FRAME
CFLAGS += -DWIFI_ACT_FRAME
#endif

ifeq ($(WLTEST),1)
  CFLAGS += -DWLTEST
endif

# binary compatible to mfgtest firmware
ifneq ($(BCA_CPEROUTER),)
  CFLAGS += -DWLTEST -DBCA_CPEROUTER
endif

ifeq ($(PCIE_MFGTEST),1)
  CFLAGS += -DPCIE_MFGTEST
endif

#ifdef WDS_FREXP
CFLAGS += -DWDS_FREXP
#endif

ifeq ($(DWDS),1)
  CFLAGS += -DWDS_FREXP
endif

ifneq ($(findstring $(TARGETENV),linux linuxarm linuxarm64 linuxarm_le),)

#ifdef WLP2P
  CFLAGS += -DWLP2P
#endif

#ifdef WLP2PO
  CFLAGS += -DWLP2PO
#endif

#ifdef WLANQPO
  CFLAGS += -DWLANQPO
#endif

#ifdef WL_PROXDETECT
  CFLAGS += -DWL_PROXDETECT
#endif

#ifdef WL_PASN
CFLAGS += -DWL_PASN
#endif

#ifdef FTM
CFLAGS += -DFTM
#endif

# FCC 7G Demo
ifeq ($(FCC7G),1)
  CFLAGS += -DWLFCC7G
endif

# netlink driver interface
ifeq ($(NL80211),1)
  CFLAGS += -DNL80211
endif

ifeq ($(CONFIG_QOSMGMT_MSCS_DISABLED),y)
  CFLAGS += -DBCM_QOSMGMT_MSCS_DISABLED
endif

#ifdef WLWNM
CFLAGS += -DWLWNM
#endif

#if defined(WLBSSLOAD_REPORT)
CFLAGS += -DWLBSSLOAD_REPORT
#endif

#ifdef WLRCC
CFLAGS += -DWLRCC
#endif

#ifdef WL_MBO
CFLAGS += -DWL_MBO
#endif

#ifdef WL_OCE
CFLAGS += -DWL_OCE
#endif

#ifdef WL_QOSMGMT
CFLAGS += -DWL_QOSMGMT
#endif

#ifdef WL_LSAD
CFLAGS += -DWL_LSAD
#endif

#ifdef WL_ESP
CFLAGS += -DWL_ESP
#endif

#ifdef WLADPS
CFLAGS += -DWLADPS
#endif

#ifdef WL_ECOUNTERS
CFLAGS += -DWL_ECOUNTERS
#endif

#ifdef BCM_CSIMON_AP
CFLAGS += -DBCM_CSIMON_AP
#endif

#ifdef WL_STA_SCB_TIMEOUT
CFLAGS += -DWL_STA_SCB_TIMEOUT
#endif

#ifdef WL_WME_DYN
CFLAGS += -DWL_WME_DYN
#endif

#ifdef WL_SCAN_BEACON_DELAY
CFLAGS += -DWL_SCAN_BEACON_DELAY
#endif

#ifdef WL_SCAN_TX
CFLAGS += -DWL_SCAN_TX
#endif

#ifdef WL_PER_VAP_CONFIG_RATESET
CFLAGS += -DWL_PER_VAP_CONFIG_RATESET
#endif

#ifdef WL_PER_VAP_CONFIG
CFLAGS += -DWL_PER_VAP_CONFIG
#endif

#ifdef WL_CUST_EVENT_HNDLR
CFLAGS += -DWL_CUST_EVENT_HNDLR
#endif

#ifdef WL_WCM
CFLAGS += -DWL_WCM
#endif

ifeq ($(WL_SAS),1)
  CFLAGS += -DWLSAS
endif

ifeq ($(CONFIG_EAP),y)
  CFLAGS += -DWL_EAP_PER_VAP_CONFIG
  CFLAGS += -DWL_EAP_EMSGLVL
  CFLAGS += -DWL_EAP_TPDUMP
  CFLAGS += -DWL_EAP_AP
  CFLAGS += -DWL_EAP_MONITOR
  CFLAGS += -DWL_EAP_STATS
  CFLAGS += -DWL_EAP_DROP_RX_MGMT_RSSI
  CFLAGS += -DWL_EAP_FIPS_LOOPBACK
  CFLAGS += -DWL_EAP_SNR
  CFLAGS += -DWL_POLL_IDLE_STA
  CFLAGS += -DWL_PKTDROP_STATS
  CFLAGS += -DWL_EAP_NOISE_MEASUREMENTS
  CFLAGS += -DWL_CUSTOM_SCAN
endif

ifeq ($(BUILD_BRCM_OPENWRT),y)
  CFLAGS += -DWL_WMM_BSS_STATS
endif

ifeq ($(CONFIG_AIRIQ),y)
  CFLAGS += -DWL_AIR_IQ
endif

ifeq ($(BUILD_BRCM_UNFWLCFG),y)
  CFLAGS += -DWL_UNFNVRAM
endif

# antgain6g
CFLAGS += -DWL_PLATCFG -DWL_ANTGAIN6G_SUBBANDS_3

# We need to make some exemptions in x86 to compile with -Werror
# Reason being are some bugs in GCC that aren't fixed yet:
# https://gcc.gnu.org/bugzilla/show_bug.cgi?id=99578
# for stringop-overflow.
# We need an extra comparison besides TARGETARCH
# because older GCC versions don't have -Wstringop-overflow
# So check whether GCC is version 8 or higher.
# The main goal here is to have -Werror in any target
# for wl userland code

# Report compiler details.
$(call .show_version_and_path,CC,-dumpversion,,GCCVER)

# extra warnings
GCC_VERSION := $(shell $(CC) -dumpversion)
CFLAGS += -Wextra -Wall -Werror -Wno-pragmas
ifneq ($(call .version_ge,$(GCC_VERSION),8),)
  CFLAGS += -Wno-stringop-overflow -Wno-stringop-truncation -Wno-format-overflow
  ifneq ($(call .version_ge,$(GCC_VERSION),9),)
    CFLAGS += -Wno-address-of-packed-member
  endif # Check for GCC 9
endif # Check for GCC 8
ifneq ($(call .version_ge,$(GCC_VERSION),15),)
  # Code predates GCC15/C23 stricter checks; warnings are expected
  CFLAGS += -Wno-error=discarded-qualifiers -Wno-error=calloc-transposed-args -Wno-error=unterminated-string-initialization
endif # Check for GCC 15

CFLAGS += -DLINUX
# These were added for router support. A better solution should be possible.
ifneq (,$(wildcard $(SRCBASE)/../../main/components/math/include))
  CFLAGS += -I$(SRCBASE)/../../main/components/math/include
endif
ifneq (,$(wildcard $(SRCBASE)/../../main/components/bcmcrypto/include))
  CFLAGS += -I$(SRCBASE)/../../main/components/bcmcrypto/include
endif

# Needed to find generated headers such as epivers.h.
CFLAGS += -I$(OBJDIR)

# Add any ccflags-y that were specified on the make command line.
CFLAGS += $(ccflags-y)

# Discard "MMX" qualifications on x86 so that any
# TARGETARCH matching x86_mmx* becomes just "x86".
ifeq ($(findstring x86_mmx,$(TARGETARCH)),x86_mmx)
  override TARGETARCH = x86
endif

# ASD is obsolete but the _noasd extension is preserved for compatibility.
NOASDDIR    = _noasd/
RWL        ?= 1
ifeq ($(RWL),0)
  override RWL :=
endif

RWL_DONGLE        ?= 1
RWL_SOCKET        ?= 1
RWL_WIFI          ?= 1
RWL_SERIAL        ?= 1

ifneq ($(RWL_DONGLE),0)
  RWL_SERVERS += $(SERVER_DONGLE)
endif
ifneq ($(RWL_SOCKET),0)
  RWL_SERVERS += $(SERVER_SOCKET)
endif
ifneq ($(RWL_WIFI),0)
  RWL_SERVERS += $(SERVER_WIFI)
endif
ifneq ($(RWL_SERIAL),0)
  RWL_SERVERS += $(SERVER_SERIAL)
endif

ifneq ($(BCMSTDARG_CFLAGS_OVERRIDE),)
$(OBJDIR)wl$(NOASDDIR)$(TARGETARCH)/bcmutils.o: bcmutils.c
	$(CC) -o $@ -c $(CFLAGS) -I$(LINUX_DIR)/include $<

$(OBJDIR)wl$(NOASDDIR)$(TARGETARCH)/bcmxtlv.o: bcmxtlv.c
	$(CC) -o $@ -c $(CFLAGS) -I$(LINUX_DIR)/include $<
endif # BCMSTDARG_CFLAGS_OVERRIDE

WL_OBJS := bcm_app_utils.o bcm_math.o bcmstdlib_s.o bcmutils.o bcmwifi_channels.o \
  bcmwifi_rates.o bcmxtlv.o md5.o miniopt.o sha2.o sha2x.o wlc_ppr.o wlu.o wlu_client_shared.o \
  wlu_cmd.o wlu_common.o wlu_iov.o wlu_linux.o wlu_pipe.o wlu_pipe_linux.o \
  wlu_rates_matrix.o wlu_subcounters.o
SERVER_OBJS := bcmstdlib_s.o shellproc_linux.o wlu_pipe.o wlu_pipe_linux.o wlu_server_linux.o \
  wlu_server_shared.o
WLM_OBJS := $(sort $(WL_OBJS)) wlm.o

WL_OBJS += wluc_phy.o
WL_OBJS += wluc_wnm.o
WL_OBJS += wluc_cac.o
WL_OBJS += wluc_rrm.o
WL_OBJS += wluc_pkt_filter.o
WL_OBJS += wluc_mfp.o
WL_OBJS += wluc_ota_test.o
WL_OBJS += wluc_bssload.o
WL_OBJS += wluc_stf.o
WL_OBJS += wluc_offloads.o
WL_OBJS += wluc_tpc.o
WL_OBJS += wluc_keep_alive.o
WL_OBJS += wluc_ap.o
WL_OBJS += wluc_omn.o
WL_OBJS += wluc_ampdu.o
WL_OBJS += wluc_ampdu_cmn.o
WL_OBJS += wluc_bcn_prot.o
WL_OBJS += wluc_bmac.o
WL_OBJS += wluc_ht.o
WL_OBJS += wluc_wds.o
WL_OBJS += wluc_keymgmt.o
WL_OBJS += wluc_scan.o
WL_OBJS += wluc_obss.o
WL_OBJS += wluc_prot_obss.o
WL_OBJS += wluc_lq.o
WL_OBJS += wluc_mlo.o
WL_OBJS += wluc_seq_cmds.o
WL_OBJS += wluc_btcx.o
WL_OBJS += wluc_led.o
WL_OBJS += wluc_interfere.o
WL_OBJS += wluc_ltecx.o
WL_OBJS += wluc_otp.o
WL_OBJS += bcm_math.o
WL_OBJS += wluc_perf_utils.o

ifneq ($(filter -DWLP2PO, $(CFLAGS)),)
  WL_OBJS += wluc_p2po.o
endif

ifneq ($(findstring WLANQPO,$(CFLAGS)),)
  WL_OBJS += wluc_anqpo.o
endif

ifneq ($(filter -DWLP2P,$(CFLAGS)),)
  WL_OBJS += wluc_p2p.o
endif

ifneq ($(findstring WL_PROXDETECT,$(CFLAGS)),)
  WL_OBJS += wluc_proxd.o
endif

ifneq ($(findstring WL_PASN,$(CFLAGS)),)
  WL_OBJS += wluc_pasn.o
endif

WL_OBJS += wluc_he.o
WL_OBJS += wluc_twt.o

WL_OBJS += wluc_eht.o
WL_OBJS += wluc_uhr.o

ifneq ($(findstring WL_WCM,$(CFLAGS)),)
  WL_OBJS += wluc_wcm.o
endif

ifneq ($(findstring WLSAS,$(CFLAGS)),)
  WL_OBJS += wluc_sas.o
endif

ifneq ($(findstring WL_MBO,$(CFLAGS)),)
  WL_OBJS += wluc_mbo.o
endif

ifneq ($(findstring WL_OCE,$(CFLAGS)),)
  WL_OBJS += wluc_oce.o
endif

ifneq ($(findstring WL_QOSMGMT,$(CFLAGS)),)
  WL_OBJS += wluc_qosmgmt.o
endif

ifneq ($(findstring WL_LSAD,$(CFLAGS)),)
  WL_OBJS += wluc_lsa.o
endif

ifneq ($(findstring WL_ESP,$(CFLAGS)),)
  WL_OBJS += wluc_esp.o
endif

ifneq ($(findstring WL_ECOUNTERS,$(CFLAGS)),)
  WL_OBJS += wluc_ecounters.o
endif

# antgain6g
WL_OBJS += wluc_platcfg.o

# include build settings for nl80211 support
ifeq ($(NL80211),1)
  $(call .include,$(abspath netlink.inc))
endif

# Prefix $(OBJDIR)<type>/TARGETARCH to produced .obj files
WL_OBJS      := $(WL_OBJS:%.o=$(OBJDIR)wl$(NOASDDIR)$(TARGETARCH)/%.o)
DONGLE_OBJS  := $(SERVER_OBJS:%.o=$(OBJDIR)dongle$(NOASDDIR)$(TARGETARCH)/%.o)
SOCKET_OBJS  := $(SERVER_OBJS:%.o=$(OBJDIR)socket$(NOASDDIR)$(TARGETARCH)/%.o)
WIFI_OBJS    := $(SERVER_OBJS:%.o=$(OBJDIR)wifi$(NOASDDIR)$(TARGETARCH)/%.o)
SERIAL_OBJS  := $(SERVER_OBJS:%.o=$(OBJDIR)serial$(NOASDDIR)$(TARGETARCH)/%.o)
WLM_OBJS     := $(WLM_OBJS:%.o=$(OBJDIR)wlm/$(TARGETARCH)/%.o)

# Derive a final list of all known objects.
OBJS         := $(sort $(WL_OBJS) $(DONGLE_OBJS) $(SOCKET_OBJS) \
  $(WIFI_OBJS) $(SERIAL_OBJS) $(WLM_OBJS))

# Include any dependency files which currently exist.
-include $(foreach o,$(OBJS),$(dir $o)/.$(notdir $o))

# TODO: Move final built objects to respective TARGETARCH dirs as well
# Final exe names
ifneq ($(TARGETARCH),x86)
  ARCH_SFX = $(TARGETARCH)
endif
WL_EXE       := wl$(ARCH_SFX)
SERVER_SOCKET = socket$(NOASDDIR)$(TARGETARCH)/wl_server_socket$(ARCH_SFX)
SERVER_DONGLE = dongle$(NOASDDIR)$(TARGETARCH)/wl_server_dongle$(ARCH_SFX)
SERVER_WIFI   = wifi$(NOASDDIR)$(TARGETARCH)/wl_server_wifi$(ARCH_SFX)
SERVER_SERIAL = serial$(NOASDDIR)$(TARGETARCH)/wl_server_serial$(ARCH_SFX)
WLM_SO       := wlm/$(TARGETARCH)/wlm$(ARCH_SFX).so

# Using the /tools/bin toolchain tends to implant an "rpath" in executables
# pointing back into the /tools structure which can cause automount delays
# or failures in the field. Use this to suppress rpath.
LDFLAGS += -Wl,-rpath=

INSTALL_DIR ?= apps

vpath %.c $(WLAN_StdSrcDirsR) $(WLAN_ComponentSrcDirsR)
vpath %.c $(SRCBASE)/../../main/components/math/src
vpath %.c $(SRCBASE)/../../main/components/bcmcrypto/src

.PHONY: all
all:  build_deps $(WL_EXE)

# Build servers for all
all: servers

.PHONY: build_deps
build_deps:

.PHONY: wlm
wlm: $(WLM_SO)

.PHONY: servers
servers: $(RWL_SERVERS)

# Generate rules to create directories for all objects mentioned below.
MKDIRS := $(addsuffix $(NOASDDIR)$(TARGETARCH),wl dongle socket wifi serial)
MKDIRS += $(addprefix $(OBJDIR),$(MKDIRS))
MKDIRS += $(addsuffix /$(TARGETARCH),wlm)
MKDIRS += $(INSTALL_DIR)
$(call .generate_mkdir_rules,$(MKDIRS))

# Compilation targets

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) \
  $(if $(RWL),-DRWL_SOCKET -DRWL_DONGLE -DRWL_WIFI -DRWL_SERIAL),, \
  $(OBJDIR)wl$(NOASDDIR)$(TARGETARCH)/, \
  $(OBJDIR)wl$(NOASDDIR)$(TARGETARCH)/deps/,1)

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) -DRWL_DONGLE,, \
  $(OBJDIR)dongle$(NOASDDIR)$(TARGETARCH)/, \
  $(OBJDIR)dongle$(NOASDDIR)$(TARGETARCH)/deps/,1)

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) -DRWL_SOCKET,, \
  $(OBJDIR)socket$(NOASDDIR)$(TARGETARCH)/, \
  $(OBJDIR)socket$(NOASDDIR)$(TARGETARCH)/deps/,1)

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) -DRWL_WIFI,, \
  $(OBJDIR)wifi$(NOASDDIR)$(TARGETARCH)/, \
  $(OBJDIR)wifi$(NOASDDIR)$(TARGETARCH)/deps/,1)

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) -DRWL_SERIAL,, \
  $(OBJDIR)serial$(NOASDDIR)$(TARGETARCH)/, \
  $(OBJDIR)serial$(NOASDDIR)$(TARGETARCH)/deps/,1)

$(call .generate_c2o_rules,$(CC),$(CFLAGS) $(ASD_CFLAGS) \
  -fPIC -DRWL_DONGLE -DRWL_SOCKET -DRWL_WIFI -DRWL_SERIAL -DWLMSO,, \
  $(OBJDIR)wlm/$(TARGETARCH)/, \
  $(OBJDIR)wlm/$(TARGETARCH)/deps/,1)

# Final link targets
$(WL_EXE): $(WL_OBJS)
	$(strip $(CC) -o $@ $^ $(LDFLAGS) $(LIBS))

# Define the standard rule to generate epivers.h on demand.
$(call .make_epivers, \
  $(SRCBASE)/include/epivers.h, \
  $(OBJDIR)epivers.h, \
  $(WL_TOP)$(WLAN_VERSION_SCRIPT), \
  gensrcs, \
  $(SRCBASE), \
  --bsp --custom --legacy, \
  $(SRCBASE)/tools/build/svndata.txt, \
  $(SRCBASE)/.. \
)

# Order-only prerequisites are used to ensure that generated sources are
# created before any compilation begins.
$(OBJS): | $(gensrcs)

# net_priv target is for building the dhd with NET_ADMIN privilege
# (i.e. to avoid running as root).
# note: The 'setcap' command is availble from the libcap2-bin package
# note: linux < 2.6.33 doesn't support Security File Capabilities by default
.PHONY: net_priv
net_priv: $(WL_EXE)
	sudo setcap CAP_NET_ADMIN=eip $^

$(SERVER_DONGLE): $(DONGLE_OBJS) | $$(@D) build_deps
	$(strip $(CC) $(LDFLAGS) -o $@ $^ $(ASD_LDFLAGS))

$(SERVER_SOCKET): $(SOCKET_OBJS) | $$(@D) build_deps
	$(strip $(CC) $(LDFLAGS) -o $@ $^ $(ASD_LDFLAGS))

$(SERVER_WIFI): $(WIFI_OBJS) | $$(@D) build_deps
	$(strip $(CC) $(LDFLAGS) -o $@ $^ $(ASD_LDFLAGS))

$(SERVER_SERIAL): $(SERIAL_OBJS) | $$(@D) build_deps
	$(strip $(CC) $(LDFLAGS) -o $@ $^ $(ASD_LDFLAGS))

$(WLM_SO): $(WLM_OBJS) | $$(@D)
	$(strip $(CC) $(LDFLAGS) -shared -o $@ $^)

wldefs: wlmain.o
	$(CC) $(LDFLAGS) -o $@ $<

.PHONY: release_bins
release_bins: | $(INSTALL_DIR)
	$(INSTALL) -v $(WL_EXE) $(INSTALL_DIR)
	$(INSTALL) -v $(SERVER_SOCKET) $(INSTALL_DIR)
	$(INSTALL) -v $(SERVER_DONGLE) $(INSTALL_DIR)
	$(INSTALL) -v $(SERVER_WIFI) $(INSTALL_DIR)
	$(INSTALL) -v $(SERVER_SERIAL) $(INSTALL_DIR)

.PHONY: clean
clean: cleanups := $(wildcard $(WL_EXE) $(OBJDIR:%/=%) *$(NOASDDIR:%/=%))
clean:
	$(if $(cleanups),$(RM) -r $(cleanups))

endif # TARGETENV linux

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: GNUmakefile
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
