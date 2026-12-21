#
# Broadcom Linux Router Makefile
#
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
# $Id: Makefile 866732 2026-01-22 19:36:30Z $
#
#  FILE-CSTYLED <- Local cstyle exception string for Makefile

include .config
include .config.plt

CPU ?=
MAKE_ARGS ?=

ARCH = mips
PLT ?= mipsel

# Get ARCH from PLT argument
ifneq ($(findstring arm64,$(PLT)),)
ARCH := arm64
else ifneq ($(findstring arm,$(PLT)),)
ARCH := arm
endif

ifeq ($(CONFIG_STBAP),y)
.NOTPARALLEL:
ARCH := $(PLT)
endif

# uClibc wrapper
ifeq ($(CONFIG_UCLIBC),y)
PLATFORM := $(PLT)-uclibc
else ifeq ($(CONFIG_GLIBC),y)
PLATFORM := $(PLT)-glibc
else
PLATFORM := $(PLT)
endif
TARGET_PLT ?= $(if $(filter aarch64-linux,$(PLT)),$(PLT),$(PLT)-linux)

# Source bases
export PLATFORM LIBDIR USRLIBDIR LINUX_VERSION

export BCM_KVERSIONSTRING := $(subst _,.,$(LINUX_VERSION))

WLAN_ComponentsInUse := avs awd bcmcrypto bcmdrv bcmwifi clm clm-api ppr math
include ../../src/makefiles/WLAN_Common.mk

export SRCBASE := $(WLAN_SrcBaseA)
export BASEDIR := $(WLAN_TreeBaseA)
export TOP = $(CURDIR)
export WLAN_ComponentSrcDirsA
export WLAN_ComponentIncPathA
export WLAN_StdSrcDirsA
export WLAN_StdIncPathA

ifeq ($(CMWIFI),)
ifeq ($(CONFIG_STBAP),y)
export  LINUXDIR := $(LINUX)
else
export	LINUXDIR ?= $(SRCBASE)/linux/linux
endif # CONFIG_STBAP
endif # CMWIFI
SUBMAKE_SETTINGS  ?= SRCBASE=$(SRCBASE)

# top level "sys" src path which has all files from trunk.
export SRCBASE_ROUTER := $(abspath $(BASEDIR)/components/router)
export SRCBASE_MAIN   := $(abspath $(SRCBASE))

export SRCBASE_SYS    := $(abspath $(SRCBASE)/../../sys/src)

# Opensource bases
OPENSOURCE_BASE_DIR := $(BASEDIR)/components/opensource
LIBJSONC_DIR := $(OPENSOURCE_BASE_DIR)/jsonc

ifeq ($(CONFIG_STBAP),y)
export LIBNL_DIR := $(STBAP_LIBNL_PATH)
export PKG_CONFIG_PATH := $(LIBNL_DIR)/lib/pkgconfig:$(PKG_CONFIG_PATH)
else
export LIBNL_DIR := $(abspath $(OPENSOURCE_BASE_DIR)/router_tools/libnl)
export PKG_CONFIG_PATH := $(LIBNL_DIR)/install/lib/pkgconfig:$(PKG_CONFIG_PATH)
endif # CONFIG_STBAP
HOSTAPD_DIR := $(OPENSOURCE_BASE_DIR)/router_tools/hostapd
export WPA_SUPPLICANT_DIR := $(OPENSOURCE_BASE_DIR)/router_tools/wpa_supplicant
IW_DIR := $(OPENSOURCE_BASE_DIR)/router_tools/iw

ifeq ($(CONFIG_STBAP),y)
# Opensource base for openssl
ifeq ($(PLT),arm)
export ARCH=arm
export MACHINE=arm
else
export ARCH=aarch64
export MACHINE=aarch64
endif
export OPENSSL_DIR := $(STBAP_OPENSSL_PATH)

NICTARGET ?= debug
ifeq ($(WLTEST),1)
NICTARGET := debug
else
ifeq ($(NO_BCMINTERNAL),1)
NICTARGET := nodebug
endif
endif # WLTEST

# Emf, igs and dpsta Driver Directories
export EMFSOURCE_DIR := $(BASEDIR)/components/router/emf/emf

export EMF_EXTRA_SYMBOLS=$(EMFSOURCE_DIR)/../igs/obj-igs-$(LINUXVER)/Module.symvers
export KBUILD_EXTRA_SYMBOLS=${BASEDIR}/Module.symvers

# DHD Driver  Directories
export DHDSOURCE_DIR := $(BASEDIR)/../sys/src/dhd/linux
ifeq ($(PLT),arm)
export DHD_STBAP_NONSECDMA_TARGET := dhd-stbap-armv7l
export DHD_STBAP_SECDMA_TARGET := dhd-stbap-secdma-armv7l
else
export DHD_STBAP_NONSECDMA_TARGET := dhd-stbap-armv8
export DHD_STBAP_SECDMA_TARGET := dhd-stbap-secdma-armv8
endif

# NIC Driver  Directories
export NICSOURCE_DIR := $(BASEDIR)/src/wl/linux
ifeq ($(PLT),arm)
export NIC_STBAP_SECDMA_TARGET := $(NICTARGET)-stbap-secdma-armv7l
export NIC_STBAP_NONSECDMA_TARGET := $(NICTARGET)-stbap-armv7l
else
export NIC_STBAP_SECDMA_TARGET := $(NICTARGET)-stbap-secdma-armv8
export NIC_STBAP_NONSECDMA_TARGET := $(NICTARGET)-stbap-armv8
endif
endif # CONFIG_STBAP

export WBDSOURCE_DIR := $(BASEDIR)/components/apps/wbd2
export IEEE1905SOURCE_DIR := $(BASEDIR)/components/apps/ieee1905

# AFCD Directories
export AFCDSOURCE_DIR := $(BASEDIR)/components/apps/afcd

# AFCMD Directories
AFCMD_DIR := $(BASEDIR)/components/apps/afcmd
AFCMDSOURCE_DIR := $(AFCMD_DIR)/src

# GPSD Directories
export GPSDSOURCE_DIR := $(BASEDIR)/components/apps/gpsd

# LOCPOLD Directories
LOCPOLD_DIR := $(BASEDIR)/components/apps/locpold
LOCPOLDSOURCE_DIR := $(LOCPOLD_DIR)/src

# QoS Management Directories
export QOSMGMTD_DIR := $(BASEDIR)/components/apps/qosmgmt

# WPS Directories
export WPSSOURCE_DIR := $(BASEDIR)/components/apps/wps

# appeventd Directories
APPEVENTD_BASE_DIR := $(BASEDIR)/components/apps/appeventd

# BSD Directories
BSD_BASE_DIR := $(BASEDIR)/components/apps/bsd

# Passpoint Directories
export PASSPOINT_DIR := $(BASEDIR)/components/apps/hspot
export PASSPOINT_ROUTER := $(PASSPOINT_DIR)/router
export PASSPOINT_AP_DIR := $(PASSPOINT_ROUTER)/hspot_ap
# Air-IQ Directory
export AIRIQ_DIR := $(BASEDIR)/components/apps/airiq

#
# Cross-compile environment variables
#

# Build platform
export BUILD := i386-pc-linux-gnu
export HOSTCC := gcc

ifeq ($(PLATFORM),mipsel)
export CROSS_COMPILE := mipsel-linux-
export CONFIGURE := ./configure mipsel-linux --build=$(BUILD)
export TOOLCHAIN := $(shell cd $(dir $(shell which $(CROSS_COMPILE)gcc))/../mipsel-linux && pwd -P)
endif

ifeq ($(PLATFORM),arm-uclibc)
export CROSS_COMPILE := arm-brcm-linux-uclibcgnueabi-
export CONFIGURE := ./configure arm-linux --build=$(BUILD)
export TOOLCHAIN := $(shell cd $(dir $(shell which $(CROSS_COMPILE)gcc))/.. && pwd -P)
export CFLAGS += -fno-strict-aliasing
SUBMAKE_SETTINGS += ARCH=$(ARCH)
EXTRA_LDFLAGS := -lgcc_s
endif

ifeq ($(PLATFORM),arm-glibc)
ifneq ($(CONFIG_STBAP),y)
export CROSS_COMPILE ?= arm-buildroot-linux-gnueabi-
else
export CROSS_COMPILE ?= arm-linux-
endif # CONFIG_STBAP
export CONFIGURE := ./configure arm-linux --build=$(BUILD)
export TOOLCHAIN := $(shell cd $(dir $(shell which $(CROSS_COMPILE)gcc))/../.. && pwd -P)
export CFLAGS += -fno-strict-aliasing
export CFLAGS += -fcommon
SUBMAKE_SETTINGS += ARCH=$(ARCH)
EXTRA_LDFLAGS := -lgcc_s
endif

ifneq ($(strip $(BCA_HNDROUTER)),)
export CFLAGS += -DBCA_HNDROUTER $(USR_CFLAGS)
export CCFLAGS += $(USR_CFLAGS)
ifneq ($(strip $(BUILD_MCAST_PROXY)),)
CFLAGS += -DMCPD_PROXY
endif

ifeq ($(PROFILE_ARCH),aarch64)
export EXTRA_LDFLAGS := -lgcc_s $(USR_LDFLAGS) -Wl,-rpath=/usr/lib
else
export EXTRA_LDFLAGS := -lgcc_s $(USR_LDFLAGS)
endif
endif

ifeq ($(PLATFORM),arm64-glibc)
export CROSS_COMPILE ?= aarch64-linux-gnu-
export CONFIGURE := ./configure  aarch64-linux-gnu --build=$(BUILD)
export TOOLCHAIN := $(shell cd $(dir $(shell which $(CROSS_COMPILE)gcc))/../.. && pwd -P)
export CFLAGS += -fno-strict-aliasing
export CFLAGS += -Wno-pointer-to-int-cast
export CFLAGS += -Wno-int-to-pointer-cast
export CFLAGS += -fcommon
SUBMAKE_SETTINGS += ARCH=$(ARCH)
EXTRA_LDFLAGS := -lgcc_s
TARGET_PLT=aarch64-linux-gnu
endif

ifeq ($(CONFIG_STBAP),y)
ifeq ($(PLT),arm64)
export CFLAGS += -DBN64_BIT
endif
endif

ifeq ($(CONFIG_RTR_OPTIMIZE_SIZE),y)
export CFLAGS += -Os
export OPTCFLAGS = -Os
else
export CFLAGS += -O2
export OPTCFLAGS = -O2
endif

#look at driver configuration
WLCFGDIR=$(SRCBASE)/wl/config

ifeq ($(CONFIG_NVRAM),y)
export CFLAGS += -DBCMNVRAM
endif

ifeq ($(CONFIG_BCMWPA2),y)
export CFLAGS += -DBCMWPA2
endif

# BCA_HNDROUTER mfg flag
ifneq ($(BUILD_HND_MFG),)
export BUILD_MFG := 1
export WLTEST := 1
endif

ifeq ($(CONFIG_DHDAP),y)
export CONFIG_DHDAP
export CFLAGS += -D__CONFIG_DHDAP__

# Revisit this to elimanate SRCBASE_DHD if sys is pruned and unified to main
ifeq ($(and $(wildcard $(SRCBASE)/dongle/bin),$(wildcard $(SRCBASE)/dhd/exe)),)
  export SRCBASE_DHD := $(SRCBASE)/../../sys/src
else
  export SRCBASE_DHD := $(SRCBASE)
endif

ifeq ($(CONFIG_LBR_AGGR), y)
export CONFIG_LBR_AGGR
endif

ifneq ($(BRCM_WLAN_DNGL_NUM_BSS),)
export CONFIG_DNGL_NUM_BSS := $(BRCM_WLAN_DNGL_NUM_BSS)
endif

# include toplevel Make for firmware
include Makefile.fw
endif

ifeq ($(CONFIG_RSDB),y)
export CFLAGS += -D__CONFIG_RSDB__
endif

ifeq ($(CONFIG_GMAC3),y)
export CFLAGS += -D__CONFIG_GMAC3__
endif

ifeq ($(CONFIG_STBAP),y)
export CFLAGS += -D__CONFIG_STBAP__
endif

ifeq ($(PLT),arm)
ifeq ($(CONFIG_PORT_BONDING),y)
export CFLAGS += -DPORT_BONDING
endif
endif

ifeq ($(CONFIG_NFC),y)
# WPS_NFC
export CFLAGS += -D__CONFIG_NFC__
endif

ifeq ($(CONFIG_EMF),y)
export CFLAGS += -D__CONFIG_EMF__
export CONFIG_EMF_ENABLED := $(CONFIG_EMF)
endif

ifeq ($(CONFIG_IGMP_PROXY),y)
export CFLAGS += -D__CONFIG_IGMP_PROXY__
endif

ifeq ($(CONFIG_WL_ACI),y)
export CFLAGS += -D__CONFIG_WL_ACI__
endif

ifeq ($(CONFIG_TRAFFIC_MGMT_RSSI_POLICY),y)
export CFLAGS += -DTRAFFIC_MGMT_RSSI_POLICY
endif

ifneq ($(and $(NO_BCMINTERNAL), $(NO_BCMDBG)),)
obj-$(CONFIG_UTELNETD) += utelnetd
endif

ifeq ($(CONFIG_SOUND),y)
export CFLAGS += -D__CONFIG_SOUND__
endif

ifeq ($(CONFIG_VOIP),y)
export CFLAGS += -DBCMVOIP
endif

ifeq ($(CONFIG_SQUASHFS), y)
ROOT_IMG := target.squashfs
else
ROOT_IMG := target.cramfs
endif

ifeq ($(CONFIG_WAPI),y)
export CFLAGS += -DBCMWAPI_WAI -DBCMWAPI_WPI
endif

ifeq ($(CONFIG_PHYMON_UTILITY),y)
export CFLAGS += -DPHYMON
endif

CRAMFSDIR := cramfs

ifeq ($(CONFIG_EXTACS),y)
export CFLAGS += -DEXT_ACS
endif

ifeq ($(CONFIG_BCMESCAND),y)
export CFLAGS += -DBCM_ESCAND
endif

ifeq ($(CONFIG_BCMBSD),y)
export CFLAGS += -DBCM_BSD
endif

ifeq ($(CONFIG_BCMSSD),y)
export CFLAGS += -DBCM_SSD
endif

ifeq ($(RDKB),y)
# only used by RDKB or RDKM builds
export CFLAGS += -DBCM_ECBD
export BCM_ECBD := 1
endif

ifeq ($(RDKB_ONE_WIFI),y)
export CFLAGS += -DRDKB_ONE_WIFI
endif

ifeq ($(CONFIG_BCMEVENTD),y)
export CFLAGS += -DBCM_EVENTD
endif

ifeq ($(CONFIG_TOAD),y)
export CFLAGS += -D__CONFIG_TOAD__
endif

ifeq ($(CONFIG_BCM_APPEVENTD),y)
export CFLAGS += -DBCM_APPEVENTD
endif

ifeq ($(CONFIG_BCM_MEVENTD),y)
export CFLAGS += -DBCM_MEVENTD
endif

ifeq ($(CONFIG_MFP),y)
export CFLAGS += -DMFP
endif

ifeq ($(CONFIG_BCMDRSDBD),y)
export CFLAGS += -DBCM_DRSDBD
endif

ifeq ($(CONFIG_MOCA),y)
export CFLAGS += -DBCM_MOCA
endif

ifeq ($(CONFIG_BCM_CEVENT),y)
obj-y += cevent_app
CEVENT_APP_DIR := $(BASEDIR)/components/apps/cevent_app
export CFLAGS += -D__CONFIG_BCM_CEVENT__ -DBCM_CEVENT
export CONFIG_BCM_CEVENT
endif

ifeq ($(CONFIG_HSPOT),y)
export CFLAGS += -DNAS_GTK_PER_STA -DHSPOT_OSEN
ifeq ($(strip $(BCA_CPEROUTER)),)
export ICONPATH := /www/hspot
else
export ICONPATH := /webs/wlrouter/hspot
endif
export CFLAGS += -DICONPATH=\"$(ICONPATH)\"
endif

ifeq ($(CONFIG_WBD),y)
export CONFIG_WBD
export CFLAGS += -DBCM_WBD -DMULTIAP
ifeq ($(CONFIG_AFCD),y)
LOCPOLD_COND_DEP += wbd
export LOCPOLD_MESH_SUPPORT := y
endif
ifeq ($(CONFIG_QOSMGMT),y)
CONFIG_QOSMGMT_MULTIAP := y
export CFLAGS += -DBCM_QOSMGMT_MULTIAP
export CONFIG_QOSMGMT_MULTIAP
endif
endif

ifeq ($(CONFIG_SIGMA),y)
export CFLAGS += -D__CONFIG_SIGMA__
endif

ifeq ($(CONFIG_MINI_ROUTER), y)
export CFLAGS += -D__CONFIG_ROUTER_MINI__
endif

ifeq ($(CONFIG_WNM), y)
export CFLAGS += -DWLWNM
endif

ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),2.6.36),TRUE)
ifeq ($(CONFIG_BCMASPMD),y)
export CFLAGS += -DBCM_ASPMD
endif # ASPMD
endif # wlan_version_ge

ifeq ($(CONFIG_FBT),y)
export	CFLAGS += -DWLHOSTFBT
endif # CONFIG_FBT

ifeq ($(CONFIG_QOSMGMT),y)
ifeq ($(BCM_RDP),y)
$(warning WARNING => qosmgmt mscs is not supported in 3rd gen Runner based platform)
CONFIG_QOSMGMT_MSCS_DISABLED := y
export CFLAGS += -DBCM_QOSMGMT_MSCS_DISABLED
export CONFIG_QOSMGMT_MSCS_DISABLED
endif # BCM_RDP

export CFLAGS += -DBCM_QOSMGMT
export CONFIG_QOSMGMT
export CFLAGS += -DBCM_QOSMGMT_R1
ifeq ($(BCM_QOSMGMT_REL),2)
export CFLAGS += -DBCM_QOSMGMT_R2
export CFLAGS += -DBCM_QOSMGMT_R3
export BCM_QOSMGMT_R3 := 1
endif
endif # CONFIG_QOSMGMT

ifeq ($(BUILD_NF_TABLES),y)
export BUILD_NF_TABLES
endif # BUILD_NF_TABLES

ifeq ($(BUILD_HND_EAP),y)
export	CFLAGS += -DBCM_SKB_FREE_OFFLOAD
endif

ifeq ($(CONFIG_AFCD), y)
export CFLAGS += -DBCM_LOCPOLD
endif

ifeq ($(CONFIG_DEBUG_MONITOR),y)
  export CONFIG_DEBUG_MONITOR
endif # CONFIG_DEBUG_MONITOR

ifneq ($(CMWIFI),)
export CC ?= $(CROSS_COMPILE)gcc
else
export CC := $(CROSS_COMPILE)gcc
endif # CMWIFI
export AR := $(CROSS_COMPILE)ar
export AS := $(CROSS_COMPILE)as
export LD := $(CROSS_COMPILE)ld
export NM := $(CROSS_COMPILE)nm
export RANLIB := $(CROSS_COMPILE)ranlib
export STRIP := $(CROSS_COMPILE)strip
export SIZE := $(CROSS_COMPILE)size

export MKSYM := $(shell which $(TOP)/misc/mksym.pl)

#
# Install and target directories
#

export PLATFORMDIR := $(TOP)/$(PLATFORM)
export INSTALLDIR := $(PLATFORMDIR)/install
export TARGETDIR := $(PLATFORMDIR)/target
ifeq ($(CONFIG_STBAP),y)
export INSTALL_DIR := $(PLATFORMDIR)/install
export STBAP_TARGET_DIR := $(PLATFORMDIR)/stbap_binaries_${LINUXVER}
endif # CONFIG_STBAP

define STRIP_DEBUG_SYMBOLS
	@dbgsymf=$(basename $(1))_dbgsym$(suffix $(1)); \
	if [ ! -e "$${dbgsymf}" -o "$(1)" -nt "$${dbgsymf}" ]; then \
	   echo "#- $0"; \
	   ls -ln $1 | awk '{printf "Orig  size: %10d bytes, %s\n",$$5,$$NF}'; \
	   cp -p -v $1 $$dbgsymf; $(STRIP) -d $(1); touch $$dbgsymf; \
	   ls -ln $1 | awk '{printf "Strip size: %10d bytes, %s\n",$$5,$$NF}'; \
	fi
endef

# DHD AP support (PCIe full dongle)
obj-$(CONFIG_DHDAP) += dhd
# for bca builds, dongle is built directly
ifeq ($(CONFIG_STBAP),y)
ifneq ($(FW_CLEAN),n)
obj-$(CONFIG_DHDAP) += pciefd
endif
else
ifeq ($(strip $(BCA_HNDROUTER)),)
obj-$(CONFIG_DHDAP) += pciefd
endif
endif # CONFIG_STBAP

#PCIe FD images in target file system
ifneq ($(BCM_EXTFDIMAGE_PATH),)
obj-$(CONFIG_DHDAP) += extfdimg
endif

# always build libbcmcrypto
obj-y += libbcmcrypto

#
# Configuration
#

obj-$(CONFIG_NVRAM) += nvram
obj-$(CONFIG_SHARED) += shared
obj-$(CONFIG_LIBBCM) += libbcm
obj-$(CONFIG_BSHARED) += bshared
ifeq ($(RDK_BUILD),)
obj-$(CONFIG_HTTPD) += httpd
endif
obj-$(CONFIG_RC) += rc
ifeq ($(PLT),arm)
ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),2.6.36),TRUE)
ifneq ($(wildcard $(IQOS_DIR)),)
obj-$(CONFIG_TREND_IQOS) += libjsonc
endif
endif
endif
obj-$(CONFIG_WBD) += libjsonc ieee1905 wbd
obj-$(CONFIG_AFCD) += locpold afcd afcmd
obj-$(CONFIG_GPSD) += gpsd
obj-$(CONFIG_QOSMGMT) += qosmgmtd
obj-$(CONFIG_WWW) += www
obj-$(CONFIG_WLCONF) += wlconf
obj-$(CONFIG_HSPOT) += hspot_ap
obj-$(CONFIG_NTP) += ntpclient
obj-$(CONFIG_DEBUG_MONITOR) +=  debug_monitor
obj-$(CONFIG_UTILS) += utils
obj-$(CONFIG_WLEXE) += wlexe
obj-$(CONFIG_VLAN) += vlan
obj-$(CONFIG_EMF) += emf
obj-$(CONFIG_EMF) += igs
#if defined(EXT_ACS)
obj-$(CONFIG_EXTACS) += acsdv2
ACSDV2_DIR := $(BASEDIR)/components/apps/acsdv2
#endif
#if defined(BCM_ESCAND)
ESCAND_DIR := $(BASEDIR)/components/apps/escand
obj-$(CONFIG_BCMESCAND) += escand
#endif
#if defined(BCM_BSD)
obj-$(CONFIG_BCMBSD) += bsd
#endif
#if defined(BCM_SSD)
obj-$(CONFIG_BCMSSD) += ssd
#endif
#if defined(BCM_ECBD)
ifeq ($(RDKB),y)
obj-y += ecbd
endif
#endif
#if defined(BCM_EVENTD)
obj-$(CONFIG_BCMEVENTD) += eventd
#endif
#if defined(TOAD)
obj-$(CONFIG_TOAD) += toad
#endif
#if defined(BCM_APPEVENTD)
obj-$(CONFIG_BCM_APPEVENTD) += appeventd
#endif
#if defined(BCM_MEVENTD)
obj-$(CONFIG_BCM_MEVENTD) += meventd
#endif

obj-$(CONFIG_VMSTAT) += vmstat
obj-$(BUILD_BRCM_HOSTAPD) += libnl
obj-$(BUILD_BRCM_HOSTAPD) += hostapd
obj-$(BUILD_BRCM_HOSTAPD) += wpa_supplicant
obj-$(BUILD_BRCM_HOSTAPD) += iw

# BUZZZ tools: function call tracing, performance monitoring, event history
obj-$(CONFIG_BUZZZ) += buzzz

# CONFIG_EAP is an Enterprise AP indication exported to
# other non-driver related modules, for example, the
# CLI command parser (wl.exe)
ifeq ($(CONFIG_EAP),y)
export CONFIG_EAP
export CFLAGS += -DWL_EAP_AP
# export CFLAGS += -DWL_PROXDETECT
obj-y += tpdump
else
# BCM949408EAP platform builds (linux 4.1.x) require different check
ifeq ($(BUILD_HND_EAP),y)
export CONFIG_EAP := y
export CFLAGS += -DWL_EAP_AP
# export CFLAGS += -DWL_PROXDETECT
endif
endif

ifeq ($(CONFIG_BCMESCAND),y)
export CFLAGS += -DWL_SCAN_TX
export CFLAGS += -DWL_SCAN_BEACON_DELAY
export CFLAGS += -DWL_SCAN_DATA_SNOOP
endif

ifeq ($(BUILD_BRCM_AIRIQ),y)
export CONFIG_AIRIQ := y
endif
ifneq ($(RDK_BUILD),y)
obj-$(CONFIG_AIRIQ) += airiq
endif

ifeq ($(BUILD_BRCM_HOSTAPD),y)
export CFLAGS += -DCONFIG_HOSTAPD
endif

ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),2.6.36),TRUE)
ifeq ($(CONFIG_TREND_IQOS),y)

ifeq (4_1_0,$(LINUX_VERSION))
ifneq ($(strip $(BCA_HNDROUTER)),)
ifeq ($(strip $(BCA_CPEROUTER)),)
ifeq ($(BRCM_CHIP),4908)
export IQOS_DIR := $(BASEDIR)/components/vendor/trend/iqos
endif #4908
else ifneq ($(and $(BCA_CPEROUTER),$(BUILD_BSTREAM_IQOS)),)
export IQOS_DIR := $(BASEDIR)/components/vendor/trend/iqos
export BCA_IQOS_DIR := $(BUILD_DIR)/bcmdrivers/broadcom/char/biqos
endif
endif #BCA_HNDROUTER
endif #4_1_0

ifneq ($(wildcard $(IQOS_DIR)),)
obj-$(CONFIG_TREND_IQOS) += iqos
obj-$(CONFIG_TREND_IQOS) += bcmiqosd
# Speedtest_cli
obj-$(CONFIG_TREND_IQOS) += speedtest-cli
# curl
ifeq ($(strip $(BUILD_BSTREAM_IQOS)),)
obj-$(CONFIG_TREND_IQOS) += curl
endif
export CFLAGS += -D__CONFIG_TREND_IQOS__ -DCONFIG_TREND_IQOS_ENABLED
endif # IQOS_DIR

endif # CONFIG_TREND_IQOS=y
endif # BCM_KVERSIONSTRING > 2.6.36

#Air-IQ
.PHONY: airiq
airiq:
ifneq ($(CONFIG_AIRIQ),)
ifneq ($(wildcard $(AIRIQ_DIR)),)
	+$(MAKE) -C $(AIRIQ_DIR)
endif
endif

.PHONY: airiq-install
airiq-install:
ifneq ($(CONFIG_AIRIQ),)
ifneq ($(wildcard $(AIRIQ_DIR)),)
	+$(MAKE) -C $(AIRIQ_DIR) install INSTALLDIR=$(INSTALLDIR)/airiq
endif
endif

.PHONY: airiq-clean
airiq-clean:
ifneq ($(CONFIG_AIRIQ),)
ifneq ($(wildcard $(AIRIQ_DIR)),)
	+$(MAKE) -C $(AIRIQ_DIR) clean
endif
endif
ifeq ($(BUILD_RDKWIFI),y)
export CONFIG_WLDM := y
obj-y += ecbd
export CFLAGS += -DBCM_ECBD
export BCM_ECBD := 1
endif

# WL Data Model lib and app
ifeq ($(BUILD_BRCM_WLDM),y)
export CONFIG_WLDM := y
endif

obj-$(CONFIG_WLDM) += wldm
WLDM_DIR := $(BASEDIR)/components/apps/wldm

ifeq ($(BAS_WLHAL),y)
  include $(abspath $(BASEDIR)/components/bas_hal/wlhalexe/bas_wlhalexe.mk)
endif

.PHONY: wldm
wldm:
ifneq ($(wildcard $(WLDM_DIR)),)
	+$(MAKE) -C $(WLDM_DIR)
endif

.PHONY: wldm-install
wldm-install:
ifneq ($(wildcard $(WLDM_DIR)),)
	+$(MAKE) -C $(WLDM_DIR) install INSTALLDIR=$(INSTALLDIR)
endif

.PHONY: wldm-clean
wldm-clean:
ifneq ($(wildcard $(WLDM_DIR)),)
	+$(MAKE) -C $(WLDM_DIR) clean
endif
# End of WL Data Model

# always build eap dispatcher
obj-y += eapd/linux
.PHONY: eapd
eapd:
	+$(MAKE) -C eapd/linux

.PHONY: eapd-clean
eapd-clean:
	+$(MAKE) -C eapd/linux clean

.PHONY: eapd-install
eapd-install:
	+$(MAKE) -C eapd/linux install

export CONFIG_CSIMOND := y

ifeq ($(CONFIG_CSIMOND),y)
obj-y += csimond
endif

ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),2.6.36),TRUE)
obj-$(CONFIG_BCMASPMD) += aspmd
endif

export WLAUX_CUSTOMER := eap
WLAUX_APP_DIR := $(BASEDIR)/../aux/apps/components/wlexe
obj-$(BUILD_BCM_WLAUX) += wlaux
obj-$(BUILD_BCM_WLAUX) += wlauxapp
WLAUX_FLAGS := TARGETENV=linuxarm_access CUSTOMER=$(WLAUX_CUSTOMER)

obj-clean := $(foreach obj,$(obj-y) $(obj-n),$(obj)-clean)
obj-install := $(foreach obj,$(obj-y),$(obj)-install)

# separate the libraries which need to be built first
obj-prelibs =$(filter nvram libbcmcrypto shared bshared libbcm libjsonc pciefd, $(obj-y))

# remaining libraries that are built next
obj-postlibs := $(filter-out $(obj-prelibs), $(obj-y))

ifeq ($(WLTEST),1)
export CFLAGS += -DWLTEST
endif

ifeq ($(CONFIG_WLEXE),y)
export CONFIG_WLEXE
export RWL ?= 0
WLEXE_DIR := $(SRCBASE)/wl/exe
endif

ifeq ($(CONFIG_STBAP),y)
export CFLAGS	+= -DSTBAP
export CFLAGS += -D__CONFIG_STBAP__
export CFLAGS	+= -DSTB
export STB := 1
endif # CONFIG_STBAP

export BUILD_WLAN_TESTBED_AP

ifeq ($(BUILD_WLAN_TESTBED_AP),y)
export CFLAGS += -DTESTBED_AP_11BE
endif

# Following export values will be used in components/opensource/router_tools/hostapd/hostapd

#
# Basic rules
#

# Following export values will be used in wl/config/wlconfig_apdef
export CONFIG_MFP
export CONFIG_HSPOT
export CONFIG_WNM
export CONFIG_FBT
export CONFIG_MBO_AP

.PHONY: all
all: version check_kernel_config obj_prelibs
	+$(MAKE) $(MAKE_ARGS) post_preplibs

.PHONY: obj_prelibs
obj_prelibs:
	+$(MAKE) parallel=true $(MAKE_ARGS) ARCH=$(ARCH) $(obj-prelibs)

.PHONY: obj_postlibs
obj_postlibs:
	+$(MAKE) parallel=true $(MAKE_ARGS) ARCH=$(ARCH) $(obj-postlibs)

.PHONY: post_preplibs
post_preplibs:  obj_postlibs
        # Also build kernel

ifeq ($(CONFIG_STBAP),y)
	# skip building kernel
	@true
	+$(MAKE) $(MAKE_ARGS) stbap-modules
else
ifneq ($(strip $(BCA_HNDROUTER)),)
	# skip building kernel
	@true
else
ifneq ($(BUILD_MFG), 1)
	+$(MAKE) -C ${LINUXDIR} --eval .NOTPARALLEL: $(SUBMAKE_SETTINGS) zImage
	+$(strip $(MAKE) CONFIG_SQUASHFS=$(CONFIG_SQUASHFS) \
	  -C $(SRCBASE_ROUTER)/compressed ARCH=$(ARCH))
endif # BUILD_MFG
	+if grep -q "CONFIG_MODULES=y" $(LINUXDIR)/.config ; then \
	  $(MAKE) -C ${LINUXDIR} --eval .NOTPARALLEL: ARCH=$(ARCH) modules \
	fi
	# Preserve the debug versions of these and strip for release
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/vmlinux)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/wl/wl.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/et/et.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/ctf/ctf.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/dhd/dhd.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/bcm57xx/bcm57xx.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/emf/emf.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/igs/igs.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/net/dpsta/dpsta.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/connector/cn.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/scsi/scsi_wait_scan.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/usb/host/xhci-hcd.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/usb/host/ehci-hcd.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/drivers/usb/host/ohci-hcd.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/lib/libcrc32c.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/net/sched/sch_tbf.ko)
	$(call STRIP_DEBUG_SYMBOLS,$(LINUXDIR)/net/sched/sch_hfsc.ko)
endif # BCA_HNDROUTER
endif # CONFIG_STBAP

ifneq ("$(wildcard $(SRCBASE)/include/Makefile)","")
# well, we should always be able to use the BOM, but right now, the last build step on
# the build machine doesn't have it, so we rerun if we have a Makefile
# with option to reuse_version so epivers.h is not overwritten but only appended if needed

EPIVERS_OPTION = REUSE_VERSION=1

#ifdef WL_EAP_AP
ifneq ($(BUILD_HND_EAP),)
EPIVERS_OPTION += EXTRAVER="ESDK"
endif
#endif

.PHONY: version
version:
	+$(MAKE) -C $(SRCBASE)/include $(EPIVERS_OPTION)
	+$(MAKE) -C $(SRCBASE_SYS)/include $(EPIVERS_OPTION)
ifeq ($(CONFIG_DHDAP),y)
	+$(MAKE) -C $(SRCBASE_DHD)/include $(EPIVERS_OPTION)
	+$(MAKE) pciefd-version
endif

endif # end of Makefile-availability check

ifeq ($(CONFIG_STBAP),y)
.PHONY: nvram
nvram: shared

.PHONY: apps
apps: obj_prelibs obj_postlibs

.PHONY: apps_config
apps_config:
	+$(MAKE) -C config
	./config/conf -o ./config/Config

.PHONY: apps_clean
apps_clean: $(obj-clean)
	rm -rf $(TARGETDIR)
endif # CONFIG_STBAP

.PHONY: router-clean
router-clean: $(obj-clean) config-clean
ifeq ($(CONFIG_STBAP),y)
	+$(MAKE) $(MAKE_ARGS) stbap-modules-clean
	rm  $(BASEDIR)/components/router/.config.plt
endif # CONFIG_STBAP
	rm -rf $(TARGETDIR)
	rm -f $(PLATFORMDIR)/linux.trx $(PLATFORMDIR)/linux-gzip.trx
	rm -f $(PLATFORMDIR)/vmlinuz $(PLATFORMDIR)/vmlinuz-gzip
	rm -f $(PLATFORMDIR)/target.cramfs $(PLATFORMDIR)/target.squashfs

.PHONY: clean
clean: router-clean
ifeq ($(strip $(BCA_HNDROUTER)),)
ifneq ($(CONFIG_STBAP),y)
	@echo cleaning LINUXDIR = $(LINUXDIR)
	# we need to pass some conf file for cleaning 2.6. The kbuild clean doesn't seem to
	# to load the .config the way our wl Makefile is expecting.
	+$(MAKE) -C $(LINUXDIR) $(SUBMAKE_SETTINGS) CONFIG_WL_CONF=wlconfig_lx_router_ap clean
	+$(MAKE) -C $(SRCBASE_ROUTER)/compressed ARCH=$(ARCH) clean
	+$(MAKE) -C $(BASEDIR)/components/cfe/build/broadcom/bcm947xx ARCH=$(ARCH) clean
endif # CONFIG_STBAP
endif # BCA_HNDROUTER
	+[ ! -f $(SRCBASE)/tools/misc/Makefile ] || $(MAKE) -C $(SRCBASE)/tools/misc clean

.PHONY: distclean mrproper
distclean mrproper: clean
	rm -f .config .config.plt $(LINUXDIR)/.config

ifneq ($(CONFIG_STBAP),y)
install package: $(filter-out lib-install,$(obj-install)) check_kernel_config
else
apps_install: $(filter-out lib-install,$(obj-install))
endif
	# Install binaries into target directory
ifneq ($(strip $(BCA_HNDROUTER)),)
	for dir in $(wildcard $(patsubst %,$(INSTALLDIR)/%,$(obj-y))) ; do \
	    (cd $${dir} && tar --exclude="*_saved-*" -cpf - .) | (cd $(INSTALL_DIR) && tar xpf -) \
	done
else
	install -d $(TARGETDIR)
	for dir in $(wildcard $(patsubst %,$(INSTALLDIR)/%,$(obj-y))) ; do \
	    (cd $${dir} && tar cpf - .) | (cd $(TARGETDIR) && tar xpf -) \
	done

ifeq ($(CONFIG_STBAP),y)
install package: apps_install stbap-modules-install check_kernel_config
endif
	# optimize the crypto library by removing unneeded symbols
	$(if $(wildcard libbcmcrypto),+$(MAKE) -C libbcmcrypto optimize)
ifneq ("$(CONFIG_WAPI)$(CONFIG_WAPI_IAS)","")
	# optimize the OPENSSL library by removing unneeded symbols
endif
ifneq ($(CONFIG_STBAP),y)
	# Install (and possibly optimize) C library
	+$(MAKE) lib-install
	# Install modules into filesystem
	if grep -q "CONFIG_MODULES=y" $(LINUXDIR)/.config ; then \
	    $(MAKE) -C $(LINUXDIR) $(SUBMAKE_SETTINGS) \
		modules_install DEPMOD=/bin/true INSTALL_MOD_PATH=$(TARGETDIR) ; \
	fi
	find $(TARGETDIR) -name "wl_*.ko" | xargs rm -rf
	# Prepare filesystem
	cd $(TARGETDIR) && $(TOP)/misc/rootprep.sh

ifeq ($(CONFIG_SQUASHFS), y)
	# Make sure mksquashfs 3.0 is used
	+$(MAKE) -C squashfs mksquashfs
	squashfs/mksquashfs $(TARGETDIR) $(PLATFORMDIR)/$(ROOT_IMG) -noappend -all-root
else # CONFIG_SQUASHFS
	# Make sure mkcramfs-2.0 is used
	+$(MAKE) -C $(CRAMFSDIR) mkcramfs
	# '-u 0 -g 0' will set the uid and gid of all the files to 0 (root)
	# These options are currently only available on our version of mkcramfs
	$(CRAMFSDIR)/mkcramfs -u 0 -g 0 $(TARGETDIR) $(PLATFORMDIR)/$(ROOT_IMG)
endif # CONFIG_SQUASHFS

	# Package kernel and filesystem
ifeq ($(BUILD_MFG), 1)
	cd $(TARGETDIR) ; \
	find . | cpio -o -H newc | gzip > $(LINUXDIR)/usr/initramfs_data.cpio.gz
	ls -l $(LINUXDIR)/usr/initramfs_data.cpio.gz
	+$(MAKE) -C ${LINUXDIR} --eval .NOTPARALLEL: $(SUBMAKE_SETTINGS) zImage
	+$(strip ($(MAKE) CONFIG_SQUASHFS=$(CONFIG_SQUASHFS) \
	  -C $(SRCBASE_ROUTER)/compressed ARCH=$(ARCH))
else # BUILD_MFG
	cp $(SRCBASE_ROUTER)/compressed/vmlinuz $(PLATFORMDIR)/
	trx -o $(PLATFORMDIR)/linux.trx $(PLATFORMDIR)/vmlinuz $(PLATFORMDIR)/$(ROOT_IMG)
	cp $(SRCBASE_ROUTER)/compressed/vmlinuz-gzip $(PLATFORMDIR)/
	trx -o $(PLATFORMDIR)/linux-gzip.trx $(PLATFORMDIR)/vmlinuz-gzip $(PLATFORMDIR)/$(ROOT_IMG)
endif # BUILD_MFG
	# Pad self-booting Linux to a 64 KB boundary
	cp $(SRCBASE_ROUTER)/compressed/zImage $(PLATFORMDIR)/
	dd conv=sync bs=64k < $(PLATFORMDIR)/zImage > $(PLATFORMDIR)/linux.bin
	# Append filesystem to self-booting Linux
	cat $(PLATFORMDIR)/$(ROOT_IMG) >> $(PLATFORMDIR)/linux.bin
endif # BCA_HNDROUTER
endif # CONFIG_STBAP

# sibling target is specific for release build scripts used. src/router/misc/toplevel-release.mk will do it.
# Create linux-ap.trx or linux-apsta.trx and copy to $(SIBLING_INSTALL_DIR) foldir.
sibling:
ifneq ($(BUILD_MFG), 1)
	if grep -q "CONFIG_WL_USE_AP=y" $(LINUXDIR)/.config ; then \
                cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
                sed -e "s/CONFIG_WL_USE_AP=y/# CONFIG_WL_USE_AP is not set/g" $(LINUXDIR)/.config.chk | \
                sed -e "s/# CONFIG_WL_USE_APSTA is not set/CONFIG_WL_USE_APSTA=y/g" > \
                $(LINUXDIR)/.config ; \
                rm -f $(LINUXDIR)/.config.chk ; \
		cp $(SIBLING_INSTALL_DIR)/linux.trx $(SIBLING_INSTALL_DIR)/linux-ap.trx ; \
		$(MAKE) oldconfig ; \
		$(MAKE) wps-clean ; \
		$(MAKE) all ; \
		$(MAKE) install ; \
		cp $(PLATFORMDIR)/linux.trx $(SIBLING_INSTALL_DIR)/linux-apsta.trx ; \
		cp $(PLATFORMDIR)/linux-gzip.trx $(SIBLING_INSTALL_DIR)/linux-apsta-gzip.trx ; \
	elif grep -q "CONFIG_WL_USE_APSTA=y" $(LINUXDIR)/.config ; then \
                cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
                sed -e "s/CONFIG_WL_USE_APSTA=y/# CONFIG_WL_USE_APSTA is not set/g" $(LINUXDIR)/.config.chk | \
                sed -e "s/# CONFIG_WL_USE_AP is not set/CONFIG_WL_USE_AP=y/g" > \
                $(LINUXDIR)/.config ; \
                rm -f $(LINUXDIR)/.config.chk ; \
		cp $(SIBLING_INSTALL_DIR)/linux.trx $(SIBLING_INSTALL_DIR)/linux-apsta.trx ; \
		$(MAKE) oldconfig ; \
		$(MAKE) wps-clean ; \
		$(MAKE) all ; \
		$(MAKE) install ; \
		cp $(PLATFORMDIR)/linux.trx $(SIBLING_INSTALL_DIR)/linux-ap.trx ; \
		cp $(PLATFORMDIR)/linux-gzip.trx $(SIBLING_INSTALL_DIR)/linux-ap-gzip.trx ; \
	fi
endif
	# MFG will not build TRX
	@true;

#
# Configuration rules
#

conf mconf:
	+$(MAKE) -C config LINUXDIR=${LINUXDIR}
	@LINUXDIR=${LINUXDIR} ./config/$@ ./config/Config
ifeq ($(strip $(BCA_HNDROUTER)),)
ifneq ($(CONFIG_STBAP),y)
	# Also configure kernel
	+$(MAKE) LINUXDIR=${LINUXDIR} k$@
endif # CONFIG_STBAP
endif

.PHONY: oldconf
oldconf: .config
	+$(MAKE) -C config LINUXDIR=${LINUXDIR}
	@LINUXDIR=${LINUXDIR} ./config/conf -o ./config/Config
ifeq ($(strip $(BCA_HNDROUTER)),)
ifneq ($(CONFIG_STBAP),y)
	# Also configure kernel
	+$(MAKE) LINUXDIR=${LINUXDIR} k$@
endif # CONFIG_STBAP
endif

.PHONY: kconf
kconf:
	+$(MAKE) -C $(LINUXDIR) $(SUBMAKE_SETTINGS) config

.PHONY: kmconf
kmconf: check_kernel_config
	+$(MAKE) -C $(LINUXDIR) $(SUBMAKE_SETTINGS) menuconfig

koldconf: check_kernel_config
	+$(MAKE) -C $(LINUXDIR) $(SUBMAKE_SETTINGS) oldconfig

# Convenience
.PHONY: config
config: conf

.PHONY: menuconfig
menuconfig: mconf

.PHONY: oldconfig
oldconfig: oldconf

# Platform file
.config.plt:
	@echo "PLT=$(PLT)" > $@
	@echo "LINUX_VERSION=$(LINUX_VERSION)" >> $@

# Default configurations
.config:
ifneq ($(CONFIG_STBAP),y)
ifneq ($(strip $(BCA_CPEROUTER)),)
	cp config/defconfig-4.1-vista-dhdap-bca-cperouter $@
else
ifneq ($(strip $(BCA_HNDROUTER)),)
ifneq ($(strip $(BUILD_HND_NIC)),)
	cp config/defconfig-4.1-vista-router $@
else
ifneq ($(strip $(CMWIFI)),)
	cp config/defconfig-cmwifi-dhdap $@
else
	cp config/defconfig-4.1-vista-dhdap-router $@
endif # CMWIFI
endif
else
	cp config/defconfig-2.6 $@
endif
endif
	+$(MAKE) SRCBASE=$(SRCBASE) LINUXDIR=$(LINUXDIR) oldconfig
endif # CONFIG_STBAP

ifneq ($(CONFIG_STBAP),y)
$(LINUXDIR)/.config:
ifeq ($(CMWIFI),)
	cp $(LINUXDIR)/arch/$(ARCH)/defconfig-2.6-bcm947xx $@
endif # not CMWIFI
endif # CONFIG_STBAP

ifneq ($(CONFIG_STBAP),y)
# Overwrite Kernel .config
.PHONY: check_kernel_config
check_kernel_config: $(LINUXDIR)/.config
endif # CONFIG_STBAP
ifeq ($(strip $(BCA_HNDROUTER)),)
ifneq ($(CONFIG_STBAP),y)
	cp $(LINUXDIR)/.config $(LINUXDIR)/.config.tmp
endif # CONFIG_STBAP
ifeq ($(CONFIG_SQUASHFS), y)
	if ! grep -q "CONFIG_SQUASHFS=y" $(LINUXDIR)/.config ; then \
		cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
		sed -e "s/CONFIG_CRAMFS=y/# CONFIG_CRAMFS is not set/g" $(LINUXDIR)/.config.chk | \
		sed -e "s/# CONFIG_SQUASHFS is not set/CONFIG_SQUASHFS=y/g" > \
		$(LINUXDIR)/.config ; \
		rm -f $(LINUXDIR)/.config.chk ; \
	fi
endif
ifeq ($(CONFIG_CRAMFS), y)
	if ! grep -q "CONFIG_CRAMFS=y" $(LINUXDIR)/.config ; then \
		cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
		sed -e "s/CONFIG_SQUASHFS=y/# CONFIG_SQUASHFS is not set/g" $(LINUXDIR)/.config.chk | \
		sed -e "s/# CONFIG_CRAMFS is not set/CONFIG_CRAMFS=y/g" > \
		$(LINUXDIR)/.config ; \
		rm -f $(LINUXDIR)/.config.chk ; \
	fi
endif
ifeq ($(CONFIG_SHRINK_MEMORY), y)
	if ! grep -q "CONFIG_SHRINKMEM=y" $(LINUXDIR)/.config ; then \
		cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
		sed -e "s/# CONFIG_SHRINKMEM is not set/CONFIG_SHRINKMEM=y/g" $(LINUXDIR)/.config.chk > \
		$(LINUXDIR)/.config ; \
		rm -f $(LINUXDIR)/.config.chk ; \
	fi
else
	if grep -q "CONFIG_SHRINKMEM=y" $(LINUXDIR)/.config ; then \
		cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
		sed -e "s/CONFIG_SHRINKMEM=y/# CONFIG_SHRINKMEM is not set/g" $(LINUXDIR)/.config.chk > \
		$(LINUXDIR)/.config ; \
		rm -f $(LINUXDIR)/.config.chk ; \
	fi
endif
	# Do not override CONFIG_PLAT_MUX_CONSOLE if CONFIG_NFC is disable, others may enable it.
ifeq ($(CONFIG_NFC), y)
	if ! grep -q "CONFIG_PLAT_MUX_CONSOLE=y" $(LINUXDIR)/.config ; then \
		cp $(LINUXDIR)/.config $(LINUXDIR)/.config.chk ; \
		sed -e "s/# CONFIG_PLAT_MUX_CONSOLE is not set/CONFIG_PLAT_MUX_CONSOLE=y/g" $(LINUXDIR)/.config.chk > \
		$(LINUXDIR)/.config ; \
		rm -f $(LINUXDIR)/.config.chk ; \
	fi
endif
	# Make kernel config again if changed
	$(if $(shell [ ! cmp ${LINUXDIR}/.config ${LINUXDIR}/.config.tmp >/dev/null 2>&1 ] && echo "y"), \
	+$(MAKE) -C ${LINUXDIR} $(SUBMAKE_SETTINGS) oldconfig < /dev/null \
	)
endif # BCA_HNDROUTER

#
# Overrides
#

.PHONY: rc
ifeq ($(BUILD_BRCM_HOSTAPD),y)
rc: shared wpa_supplicant
else
rc: shared
endif
	+$(MAKE) -C rc LINUXDIR=$(LINUXDIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" all

.PHONY: rc-install
rc-install: rc
	+$(MAKE) -C rc LINUXDIR=$(LINUXDIR) INSTALLDIR=$(INSTALLDIR)/rc install

.PHONY: lib-install
lib-install:
	+$(MAKE) -C lib LX_VERS=$(LINUX_VERSION) INSTALLDIR=$(INSTALLDIR)/lib ARCH=$(ARCH) install

.PHONY: wlauxapp
wlauxapp:
	+$(MAKE) -C $(WLAUX_APP_DIR) $(WLAUX_FLAGS)

.PHONY: wlauxapp-clean
wlauxapp-clean:
	+$(MAKE) -C $(WLAUX_APP_DIR) $(WLAUX_FLAGS) clean

.PHONY: wlauxapp-install
wlauxapp-install:
	+$(MAKE) -C $(WLAUX_APP_DIR) $(WLAUX_FLAGS) INSTALL_DIR=$(INSTALL_DIR)/usr/sbin release_bins

.PHONY: www
www:
	+$(MAKE) -C www/$(CONFIG_VENDOR) INSTALLDIR=$(INSTALLDIR)/www

.PHONY: www-install
www-install:
ifneq ($(CONFIG_STBAP),y)
	+$(MAKE) -C www/$(CONFIG_VENDOR) install INSTALLDIR=$(INSTALLDIR)/www
else
	+$(MAKE) -C www/$(CONFIG_VENDOR) install INSTALLDIR=$(INSTALLDIR)/www PLT=arm
endif

.PHONY: www-clean
www-clean:
	+$(MAKE) -C www/$(CONFIG_VENDOR) clean INSTALLDIR=$(INSTALLDIR)/www

#ifdef __CONFIG_TREND_IQOS__
ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),2.6.36),TRUE)
ifeq ($(CONFIG_TREND_IQOS),y)
ifneq ($(wildcard $(IQOS_DIR)),)
ifeq ($(wildcard $(BCA_IQOS_DIR)),)
.PHONY: iqos-install
iqos-install:
	+$(MAKE) -C $(IQOS_DIR) install INSTALLDIR=$(INSTALLDIR)/iqos
.PHONY: iqos-clean
iqos-clean:
	+$(MAKE) -C $(IQOS_DIR) clean
endif

CURL_DIR := $(OPENSOURCE_BASE_DIR)/curl

.PHONY: curl
curl:
	+$(MAKE) -C $(CURL_DIR)

.PHONY: curl-install
curl-install:
	+$(MAKE) -C $(CURL_DIR) install INSTALLDIR=$(INSTALLDIR)/curl

.PHONY: curl-clean
curl-clean:
	+$(MAKE) -C $(CURL_DIR) clean
endif
endif
endif
#endif /* __CONFIG_TREND_IQOS__ */

.PHONY: ieee1905
ieee1905: libbcmcrypto
ifeq ($(CONFIG_WBD), y)
ifneq ($(wildcard $(IEEE1905SOURCE_DIR)),)
	+$(MAKE) -C $(IEEE1905SOURCE_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif
endif

.PHONY: ieee1905-install
ieee1905-install:
ifeq ($(CONFIG_WBD), y)
ifneq ($(wildcard $(IEEE1905SOURCE_DIR)),)
	+$(MAKE) -C $(IEEE1905SOURCE_DIR) CROSS=$(CROSS_COMPILE) install
endif
endif

.PHONY: ieee1905-clean
ieee1905-clean:
ifeq ($(CONFIG_WBD), y)
ifneq ($(wildcard $(IEEE1905SOURCE_DIR)),)
	+$(MAKE) -C $(IEEE1905SOURCE_DIR) CROSS=$(CROSS_COMPILE) clean
endif
endif

.PHONY: wbd
wbd: ieee1905 cevent_app libjsonc wpa_supplicant
ifeq ($(CONFIG_WBD), y)
ifneq ($(wildcard $(WBDSOURCE_DIR)),)
	+$(MAKE) -C $(WBDSOURCE_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"

endif
endif

.PHONY: wbd-install
wbd-install:
ifeq ($(CONFIG_WBD),y)
	+$(MAKE) -C $(WBDSOURCE_DIR) CROSS=$(CROSS_COMPILE) install
endif

.PHONY: wbd-clean
wbd-clean:
ifeq ($(CONFIG_WBD),y)
ifneq ($(wildcard $(WBDSOURCE_DIR)),)
	+$(MAKE) -C $(WBDSOURCE_DIR) CROSS=$(CROSS_COMPILE) clean
endif
endif

.PHONY: afcd
afcd:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCDSOURCE_DIR)),)
	+$(MAKE) -C $(AFCDSOURCE_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif
endif

.PHONY: afcd-install
afcd-install:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCDSOURCE_DIR)),)
	+$(MAKE) -C $(AFCDSOURCE_DIR) CROSS=$(CROSS_COMPILE) install
endif
endif

.PHONY: afcd-clean
afcd-clean:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCDSOURCE_DIR)),)
	+$(MAKE) -C $(AFCDSOURCE_DIR) CROSS=$(CROSS_COMPILE) clean
endif
endif

ifneq ($(strip $(BUILD_AFC)),)
# afcmd is dependent on CONFIG_AFCD
.PHONY: afcmd
afcmd:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCMDSOURCE_DIR)),)
	+$(MAKE) -C $(AFCMD_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif
endif

.PHONY: afcmd-install
afcmd-install:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCMD_DIR)),)
	+$(MAKE) -C $(AFCMD_DIR) CROSS=$(CROSS_COMPILE) install
endif
endif

.PHONY: afcmd-clean
afcmd-clean:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(AFCMDSOURCE_DIR)),)
	+$(MAKE) -C $(AFCMD_DIR) CROSS=$(CROSS_COMPILE) clean
endif
endif

.PHONY: gpsd-install
gpsd-install:
ifeq ($(CONFIG_AFCD), y)
ifeq ($(CONFIG_GPSD), y)
ifneq ($(wildcard $(GPSDSOURCE_DIR)),)
	+$(MAKE) -C $(GPSDSOURCE_DIR) CROSS=$(CROSS_COMPILE) install
endif
endif
endif

# locpold is dependent on CONFIG_AFCD
.PHONY: locpold
locpold: $(LOCPOLD_COND_DEP)
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(LOCPOLDSOURCE_DIR)),)
	+$(MAKE) -C $(LOCPOLD_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif
endif

.PHONY: locpold-install
locpold-install: locpold
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(LOCPOLD_DIR)),)
	+$(MAKE) -C $(LOCPOLD_DIR) CROSS=$(CROSS_COMPILE) install
endif
endif

.PHONY: locpold-clean
locpold-clean:
ifeq ($(CONFIG_AFCD), y)
ifneq ($(wildcard $(LOCPOLDSOURCE_DIR)),)
	+$(MAKE) -C $(LOCPOLD_DIR) CROSS=$(CROSS_COMPILE) clean
endif
endif

endif # BUILD_AFC

.PHONY: qosmgmtd
qosmgmtd: ieee1905
	@echo "QoS Management Application Build"
	+$(MAKE) -C $(QOSMGMTD_DIR) CROSS=$(CROSS_COMPILE) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"

.PHONY: qosmgmtd-install
qosmgmtd-install:
	@echo "QoS Management Application Build install"
	+$(MAKE) -C $(QOSMGMTD_DIR) INSTALLDIR=$(INSTALLDIR)/qosmgmtd install

.PHONY: qosmgmtd-clean
qosmgmtd-clean:
	@echo "QoS Management Application clean"
	+$(MAKE) -C $(QOSMGMTD_DIR) CROSS=$(CROSS_COMPILE) clean

#if defined(PREBUILD)
ifeq ($(WLTEST),1)
BMAC_FIRM =ag-nodis-mfgtest
else
BMAC_FIRM =ag-nodis
endif

ifneq ($(CONFIG_DHDAP),)
.PHONY: extfdimg
extfdimg : $(SRCBASE_DHD)/dongle/bin
ifneq ($(BCM_EXTFDIMAGE_PATH),)
#pciefd should make the images into dhd shared
#check if extfdimages are present in the dhd
	@true
endif

.PHONY: extfdimg-clean
extfdimg-clean :
ifneq ($(BCM_EXTFDIMAGE_PATH),)
	rm -r $(INSTALLDIR)/extfdimg/$(BCM_EXTFDIMAGE_PATH)
endif

.PHONY: extfdimg-install
extfdimg-install :
ifneq ($(strip $(BUILD_HND_NIC)),)
# Not building pcie dongle fw images shortens build time
else
ifeq ($(CMWIFI),)
ifneq ($(BCM_EXTFDIMAGE_PATH),)
	install -d $(INSTALLDIR)/extfdimg/$(BCM_EXTFDIMAGE_PATH)
	cp -r $(SRCBASE_DHD)/dongle/bin/* $(INSTALLDIR)/extfdimg/$(BCM_EXTFDIMAGE_PATH)
endif
endif
endif
endif

.PHONY: dhd
dhd:
ifeq ($(CONFIG_DHDAP),y)
ifneq ($(wildcard $(SRCBASE_DHD)/dhd/exe),)
ifeq ($(CMWIFI_RDKB),)
	+$(MAKE) -C $(SRCBASE_DHD)/dhd/exe TARGET_PREFIX=$(CROSS_COMPILE)
else
	+$(MAKE) -C $(SRCBASE_DHD)/dhd/exe CC="$(CC)"
endif # CMWIFI_RDKB
endif # Check dhd/exe exists
endif # CONFIG_DHDAP

.PHONY: dhd-clean
dhd-clean :
ifneq ($(wildcard $(SRCBASE_DHD)/dhd/exe),)
	+$(MAKE) -C $(SRCBASE_DHD)/dhd/exe TARGET_PREFIX=$(CROSS_COMPILE) clean
endif

.PHONY: dhd-install
dhd-install :
ifeq ($(strip $(BUILD_HND_NIC)),)
ifeq ($(CONFIG_DHDAP),y)
ifneq ($(wildcard $(SRCBASE_DHD)/dhd/exe),)
	install -d $(INSTALLDIR)/dhd/usr/sbin
	install $(SRCBASE_DHD)/dhd/exe/dhd$(TARGETARCH) $(INSTALLDIR)/dhd/usr/sbin/dhd
	$(STRIP) $(INSTALLDIR)/dhd/usr/sbin/dhd
endif
endif # CONFIG_DHDAP
endif # BUILD_HND_NIC

ifeq ($(CONFIG_DEBUG_MONITOR),y)
.PHONY: debug_monitor
debug_monitor: shared
	+$(MAKE) -C dhd_monitor LINUXDIR=$(LINUXDIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" debug_monitor

.PHONY: debug_monitor-install
debug_monitor-install: debug_monitor
	+$(MAKE) -C dhd_monitor INSTALLDIR=$(INSTALLDIR)/debug_monitor install

.PHONY: debug_monitor-clean
debug_monitor-clean:
	+$(MAKE) -C dhd_monitor clean
endif

$(LIBJSONC_DIR)/configure:
	cd $(LIBJSONC_DIR) && \
          autoreconf --force --install

$(LIBJSONC_DIR)/Makefile: $(LIBJSONC_DIR)/configure
	cd $(LIBJSONC_DIR) && \
        CC="$(CC)" ./configure \
            --target=$(TARGET_PLT) \
            --host=$(TARGET_PLT) \
            --disable-oldname-compat \
            --enable-static=no \
            --prefix=$(LIBJSONC_DIR)/installbin

ifeq ($(RDK_BUILD)$(RDKB),)
.PHONY: libjsonc
libjsonc: $(LIBJSONC_DIR)/Makefile
	+$(MAKE) -C $(LIBJSONC_DIR)
	+$(MAKE) -C $(LIBJSONC_DIR) install-strip

.PHONY: libjsonc-install
libjsonc-install:
	install -d $(INSTALLDIR)/libjsonc/usr/lib
	cp -rf $(LIBJSONC_DIR)/installbin/lib/libjson-c.so* $(INSTALLDIR)/libjsonc/usr/lib

.PHONY: libjsonc-clean
libjsonc-clean: $(LIBJSONC_DIR)/Makefile
	+$(MAKE) -C $(LIBJSONC_DIR) distclean

else
libjsonc libjsonc-clean libjsonc-install:
	@echo "no need for libjsonc for RDK_BUILD!"
endif

.PHONY: hspot_ap
hspot_ap:
ifeq ($(CONFIG_HSPOT),y)
	+$(MAKE) -C $(PASSPOINT_AP_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: hspot_ap-install
hspot_ap-install:
ifeq ($(CONFIG_HSPOT),y)
	+$(MAKE) -C $(PASSPOINT_AP_DIR) INSTALLDIR=$(INSTALLDIR)/hspot_ap install EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: hspot_ap-clean
hspot_ap-clean:
ifeq ($(CONFIG_HSPOT),y)
	+$(MAKE) -C $(PASSPOINT_AP_DIR) clean EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: appeventd
appeventd:
ifeq ($(CONFIG_BCM_APPEVENTD),y)
	+$(MAKE) -C $(APPEVENTD_BASE_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: appeventd-install
appeventd-install:
ifeq ($(CONFIG_BCM_APPEVENTD),y)
	+$(MAKE) -C $(APPEVENTD_BASE_DIR) INSTALLDIR=$(INSTALLDIR)/appeventd install EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: appeventd-clean
appeventd-clean:
ifeq ($(CONFIG_BCM_APPEVENTD),y)
	+$(MAKE) -C $(APPEVENTD_BASE_DIR) clean EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: bsd
bsd: cevent_app bshared
ifeq ($(CONFIG_BCMBSD),y)
	+$(MAKE) -C $(BSD_BASE_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: bsd-install
bsd-install:
ifeq ($(CONFIG_BCMBSD),y)
	+$(MAKE) -C $(BSD_BASE_DIR) INSTALLDIR=$(INSTALLDIR)/bsd install EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

.PHONY: bsd-clean
bsd-clean:
ifeq ($(CONFIG_BCMBSD),y)
	+$(MAKE) -C $(BSD_BASE_DIR) clean EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
endif

#if defined(EXT_ACS)
ifeq ($(CONFIG_EXTACS),y)
.PHONY: acsdv2
acsdv2: cevent_app
	+$(MAKE) -C $(ACSDV2_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" all
.PHONY: acsdv2-install
acsdv2-install: acsdv2
	+$(MAKE) -C $(ACSDV2_DIR) INSTALLDIR=$(INSTALLDIR)/acsdv2 install
.PHONY: acsdv2-clean
acsdv2-clean:
	+$(MAKE) -C $(ACSDV2_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" clean
endif
#endif

#if defined(BCM_ESCAND)
ifeq ($(CONFIG_BCMESCAND),y)
.PHONY: escand
escand:
	+$(MAKE) -C $(ESCAND_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" all
.PHONY: escand-install
escand-install: escand
	+$(MAKE) -C $(ESCAND_DIR) INSTALLDIR=$(INSTALLDIR)/escand install
.PHONY: escand-clean
escand-clean:
	+$(MAKE) -C $(ESCAND_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" clean
endif
#endif

ifeq ($(CONFIG_CSIMOND),y)
CSIMOND_DIR := $(BASEDIR)/components/router/csimond
.PHONY: csimond
csimond:
	+$(MAKE) -C $(CSIMOND_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" all
.PHONY: csimond-install
csimond-install: csimond
	+$(MAKE) -C $(CSIMOND_DIR) INSTALLDIR=$(INSTALLDIR)/csimond install
.PHONY: csimond-clean
csimond-clean:
	+$(MAKE) -C $(CSIMOND_DIR) EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" clean
endif

ifeq ($(CONFIG_BCM_CEVENT),y)
.PHONY: cevent_app
cevent_app:
	+$(MAKE) -C $(CEVENT_APP_DIR) all EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
.PHONY: cevent_app-install
cevent_app-install: cevent_app
	+$(MAKE) -C $(CEVENT_APP_DIR) install EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" INSTALLDIR=$(INSTALLDIR)/cevent_app
.PHONY: cevent_app-clean
cevent_app-clean:
	+$(MAKE) -C $(CEVENT_APP_DIR) clean EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)"
else
.PHONY: cevent_app
cevent_app:
endif

ifeq ($(CONFIG_IPV6),y)
DOIPV6=1
else
DOIPV6=0
endif

ntpclient-install:
	install -D ntpclient/ntpclient $(INSTALLDIR)/ntpclient/usr/sbin/ntpclient
	$(STRIP) $(INSTALLDIR)/ntpclient/usr/sbin/ntpclient

wlconf: shared

.PHONY: vlan
vlan:
	+$(MAKE) -C vlan CROSS=$(CROSS_COMPILE) STRIPTOOL=$(STRIP)

.PHONY: vlan-intsll
vlan-install:
	+$(MAKE) -C vlan CROSS=$(CROSS_COMPILE) STRIPTOOL=$(STRIP) INSTALLDIR=$(INSTALLDIR) install

.PHONY: vlan-clean
vlan-clean:
	+$(MAKE) -C vlan clean

.PHONY: buzzz
buzzz:
	+$(MAKE) -C buzzz CROSS=$(CROSS_COMPILE) STRIPTOOL=$(STRIP)

.PHONY: buzzz-install
buzzz-install:
	install -d $(TARGETDIR)
	+$(MAKE) -C buzzz CROSS=$(CROSS_COMPILE) STRIPTOOL=$(STRIP) INSTALLDIR=$(INSTALLDIR) install

.PHONY: buzzz-clean
buzzz-clean:
	+$(MAKE) -C buzzz clean

.PHONY: emf
emf:
ifeq ($(CMWIFI_RDKB),)
	+$(MAKE) -C emf/emfconf EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" CROSS=$(CROSS_COMPILE)
else
	+$(MAKE) -C emf/emfconf EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" CROSS=$(CROSS_COMPILE) CC="$(CC)"
endif # CMWIFI_RDKB

.PHONY: emf-install
emf-install:
ifeq ($(CONFIG_EMF),y)
	install -d $(TARGETDIR)
	+$(MAKE) -C emf/emfconf CROSS=$(CROSS_COMPILE) INSTALLDIR=$(INSTALLDIR) install
endif

.PHONY: emf-clean
emf-clean:
	+$(MAKE) -C emf/emfconf clean

.PHONY: igs
igs:
ifeq ($(CMWIFI_RDKB),)
	+$(MAKE) -C emf/igsconf EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" CROSS=$(CROSS_COMPILE)
else
	+$(MAKE) -C emf/igsconf EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" CROSS=$(CROSS_COMPILE) CC="$(CC)"
endif # CMWIFI_RDKB

.PHONY: igs-install
igs-install:
ifeq ($(CONFIG_EMF),y)
	install -d $(TARGETDIR)
	+$(MAKE) -C emf/igsconf CROSS=$(CROSS_COMPILE) INSTALLDIR=$(INSTALLDIR) install
endif

.PHONY: igs-clean
igs-clean:
	+$(MAKE) -C emf/igsconf clean

ifeq ($(CONFIG_STBAP),y)
.PHONY: stbap-modules
stbap-modules: emfdriver igsdriver dhddriver nicdriver

.PHONY: stbap-modules-clean
stbap-modules-clean: emfdriver-clean igsdriver-clean dhddriver-clean nicdriver-clean

.PHONY: emfdriver
emfdriver:
	+$(MAKE) -C $(EMFSOURCE_DIR) STBLINUX=1 ARCH=${PLT} WLARCH=${PLT} LINUXDIR=${LINUX} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS= CONFIG_STBAP=y

.PHONY: igsdriver
igsdriver:
	+$(MAKE) -C $(EMFSOURCE_DIR)/../igs STBLINUX=1 ARCH=${PLT} WLARCH=${PLT} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS= CONFIG_STBAP=y

.PHONY: nicdriver
nicdriver:
	+$(MAKE) -C $(NICSOURCE_DIR) ARCH=${PLT} WLARCH=${PLT} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS=  STBLINUX=1 ${NIC_STBAP_SECDMA_TARGET}
	+$(MAKE) -C $(NICSOURCE_DIR) ARCH=${PLT} WLARCH=${PLT} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS=  STBLINUX=1 ${NIC_STBAP_NONSECDMA_TARGET}

.PHONY: dhddriver
dhddriver:
	cat ${EMF_EXTRA_SYMBOLS}  > ${KBUILD_EXTRA_SYMBOLS}
	+$(MAKE) -C $(DHDSOURCE_DIR) -f Makefile.stbap LINUXVER=$(LINUXVER) CONFIG_STBAP=y LINUXDIR=$(LINUXDIR) CROSS_COMPILE=$(CROSS_COMPILE) ARCH=${PLT} EXTRA_LDFLAGS= $(DHD_STBAP_NONSECDMA_TARGET)
	+$(MAKE) -C $(DHDSOURCE_DIR) -f Makefile.stbap LINUXVER=$(LINUXVER) CONFIG_STBAP=y LINUXDIR=$(LINUXDIR) CROSS_COMPILE=$(CROSS_COMPILE) ARCH=${PLT} EXTRA_LDFLAGS= $(DHD_STBAP_SECDMA_TARGET)

.PHONY: emfdriver-clean
emfdriver-clean:
	+$(MAKE) -C $(EMFSOURCE_DIR) ARCH=${PLT} WLARCH=${PLT} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS= clean

.PHONY: igsdriver-clean
igsdriver-clean:
	+$(MAKE) -C $(EMFSOURCE_DIR)/../igs ARCH=${PLT} WLARCH=${PLT} LINUXVER=${LINUX_VERSION} EXTRA_LDFLAGS=  clean

.PHONY: nicdriver-clean
nicdriver-clean:
	+$(MAKE) -C $(NICSOURCE_DIR) clean

.PHONY: dhddriver-clean
dhddriver-clean:
	+$(MAKE) -C $(DHDSOURCE_DIR) -f Makefile.stbap clean

.PHONY: stbap-modules-install
stbap-modules-install:
	install -d $(TARGETDIR)/lib/modules
	cp $(EMFSOURCE_DIR)/obj-emf-$(LINUX_VERSION)/emf.ko $(TARGETDIR)/lib/modules
	cp $(EMFSOURCE_DIR)/../igs/obj-igs-$(LINUX_VERSION)/igs.ko $(TARGETDIR)/lib/modules
	cp $(NICSOURCE_DIR)/obj-$(NIC_STBAP_SECDMA_TARGET)-$(LINUX_VERSION)/wl.ko $(TARGETDIR)/lib/modules/wl_secdma.ko
	cp $(NICSOURCE_DIR)/obj-$(NIC_STBAP_NONSECDMA_TARGET)-$(LINUX_VERSION)/wl.ko $(TARGETDIR)/lib/modules
	cp $(DHDSOURCE_DIR)/$(DHD_STBAP_SECDMA_TARGET)-$(LINUX_VERSION)/dhd.ko $(TARGETDIR)/lib/modules/dhd_secdma.ko
	cp $(DHDSOURCE_DIR)/$(DHD_STBAP_NONSECDMA_TARGET)-$(LINUX_VERSION)/dhd.ko $(TARGETDIR)/lib/modules
endif # CONFIG_STBAP

tpdump: dummy

.PHONY: tcpdump-install
tpdump-install:
ifeq ($(CONFIG_EAP),y)
	echo "Installing src/tools/scripts/tpdump to /usr/sbin/tpdump"
	install -d $(TARGETDIR)/usr/sbin
	install -D $(SRCBASE)/tools/scripts/tpdump $(TARGETDIR)/usr/sbin/tpdump
endif

.PHONY: wlexe
wlexe:
ifeq ($(CONFIG_WLEXE),y)
ifneq ($(wildcard $(WLEXE_DIR)/GNUmakefile),)
ifneq ($(CONFIG_STBAP),y)
ifeq ($(ARCH),arm)
ifeq ($(CMWIFI_RDKB),)
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=arm_le ARCH_SFX= TARGET_PREFIX=$(CROSS_COMPILE)
else
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=arm_le ARCH_SFX= TARGET_PREFIX=$(CROSS_COMPILER) CC="$(CC)"
endif # CMWIFI_RDKB
else ifeq ($(ARCH),arm64)
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=$(ARCH) CC="$(CC)" ARCH_SFX="" TARGET_PREFIX=$(CROSS_COMPILE)
else
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=mips ARCH_SFX= TARGET_PREFIX=$(CROSS_COMPILE)
endif
	[ -d wlexe ] || install -d wlexe
	install $(WLEXE_DIR)/wl wlexe
ifeq ($(ARCH),arm)
	install $(WLEXE_DIR)/socket_noasd/arm_le/wl_server_socket wlexe
else ifeq ($(ARCH),arm64)
	install $(WLEXE_DIR)/socket_noasd/arm64/wl_server_socket wlexe
else
	install $(WLEXE_DIR)/socket_noasd/mips/wl_server_socket wlexe
endif
else
ifeq ($(PLT),arm)
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=arm_le ARCH_SFX="" TARGET_PREFIX=$(CROSS_COMPILE)
else
	+$(MAKE) -C $(WLEXE_DIR) TARGETARCH=${PLT} CC=$(CROSS_COMPILE)gcc
endif
	[ -d wlexe ] || install -d wlexe
ifeq ($(PLT),arm)
	install $(WLEXE_DIR)/wl wlexe
else
	install $(WLEXE_DIR)/wlarm64 wlexe
endif

ifeq ($(PLT),arm)
	install $(WLEXE_DIR)/socket_noasd/arm_le/wl_server_socket wlexe
else
	install $(WLEXE_DIR)/socket_noasd/arm64/wl_server_socketarm64 wlexe
endif
endif # CONFIG_STBAP

endif
endif

.PHONY: wlexe-clean
wlexe-clean:
ifneq ($(wildcard $(WLEXE_DIR)/GNUmakefile),)
	+$(MAKE) -C $(WLEXE_DIR) TARGET_PREFIX=$(CROSS_COMPILE) clean
	$(RM) wlexe/wl
	$(RM) wlexe/wl_server_socket
endif

.PHONY: wlexe-install
wlexe-install:
ifeq ($(CONFIG_WLEXE),y)
ifneq ($(wildcard $(WLEXE_DIR)/GNUmakefile),)
ifneq ($(CONFIG_STBAP),y)
	[ ! -d wlexe ] || install -D -m 755 wlexe/wl $(INSTALLDIR)/wlexe/usr/sbin/wl
	[ ! -d wlexe ] || install -D -m 755 wlexe/wl_server_socket $(INSTALLDIR)/wlexe/usr/sbin/wl_server_socket
else
ifeq ($(PLT),arm)
	[ ! -d wlexe ] || install -D -m 755 wlexe/wl $(INSTALLDIR)/wlexe/usr/sbin/wl
	[ ! -d wlexe ] || install -D -m 755 wlexe/wl_server_socket $(INSTALLDIR)/wlexe/usr/sbin/wl_server_socket
else
	[ ! -d wlexe ] || install -D -m 755 wlexe/wlarm64 $(INSTALLDIR)/wlexe/usr/sbin/wl
	[ ! -d wlexe ] || install -D -m 755 wlexe/wl_server_socketarm64 $(INSTALLDIR)/wlexe/usr/sbin/wl_server_socket
endif
endif # CONFIG_STBAP
	[ ! -d wlexe ] || $(STRIP) $(INSTALLDIR)/wlexe/usr/sbin/wl
	[ ! -d wlexe ] || $(STRIP) $(INSTALLDIR)/wlexe/usr/sbin/wl_server_socket
endif
endif

ifneq ($(CONFIG_STBAP),y)
$(LIBNL_DIR)/Makefile:
	(cd $(LIBNL_DIR); \
		autoreconf --force --install && \
		./configure \
		CC="$(CC)" \
		--host=$(TARGET_PLT) \
		--build=$(BUILD) \
		--prefix=$(LIBNL_DIR)/install)

ifeq ($(RDK_BUILD)$(RDKB)$(BCA_CPEROUTER_LIBNL),)
.PHONY: libnl
libnl: $(LIBNL_DIR)/Makefile
	+$(MAKE) -C $(LIBNL_DIR)
ifeq ($(CM_BUILDROOT),)
	+$(MAKE) -C $(LIBNL_DIR) install
else
	+$(MAKE) -C $(LIBNL_DIR) install INSTALL=install
endif # CM_BUILDROOT

.PHONY: libnl-install
libnl-install: libnl
	install -d $(INSTALL_DIR)/lib/gpl
	cp -rf $(LIBNL_DIR)/install/lib/* $(INSTALL_DIR)/lib/gpl/
	find $(INSTALL_DIR)/lib/gpl -name "libnl*.la" -delete
	find $(INSTALL_DIR)/lib/gpl -name "libnl*.pc" -delete
	find $(INSTALL_DIR)/lib/gpl -name "libnl*.a" -delete

.PHONY: libnl-clean
libnl-clean:
	+$(MAKE) -C $(LIBNL_DIR) distclean
else
libnl libnl-clean libnl-install:
	@echo "no need for libnl for RDKB build"
endif

endif # CONFIG_STBAP

$(HOSTAPD_DIR)/hostapd/.config: $(HOSTAPD_DIR)/hostapd/brcm.config
	cp $(HOSTAPD_DIR)/hostapd/brcm.config $(HOSTAPD_DIR)/hostapd/.config;

.PHONY: hostapd
hostapd: libnl shared cevent_app $(HOSTAPD_DIR)/hostapd/.config
	+$(MAKE) -C $(HOSTAPD_DIR)/hostapd

.PHONY: hostapd-install
hostapd-install:
	install -d $(INSTALLDIR)/hostapd/usr/sbin
	cp -rf $(HOSTAPD_DIR)/hostapd/hostapd $(INSTALLDIR)/hostapd/usr/sbin
	cp -rf $(HOSTAPD_DIR)/hostapd/hostapd_cli $(INSTALLDIR)/hostapd/usr/sbin
	cp -rf $(HOSTAPD_DIR)/hostapd/sae_pk_gen $(INSTALLDIR)/hostapd/usr/sbin

.PHONY: hostapd-clean
hostapd-clean:
	+$(MAKE) -C $(HOSTAPD_DIR)/hostapd clean

$(WPA_SUPPLICANT_DIR)/wpa_supplicant/.config: $(WPA_SUPPLICANT_DIR)/wpa_supplicant/brcm.config
	cp $(WPA_SUPPLICANT_DIR)/wpa_supplicant/brcm.config $(WPA_SUPPLICANT_DIR)/wpa_supplicant/.config;

.PHONY: wpa_supplicant
wpa_supplicant: libnl shared cevent_app $(WPA_SUPPLICANT_DIR)/wpa_supplicant/.config
	+$(MAKE) -C $(WPA_SUPPLICANT_DIR)/wpa_supplicant

.PHONY: wpa_supplicant-install
wpa_supplicant-install:
	install -d $(INSTALLDIR)/wpa_supplicant/usr/sbin
	install -d $(INSTALLDIR)/wpa_supplicant/usr/lib
	cp -rf $(WPA_SUPPLICANT_DIR)/wpa_supplicant/wpa_supplicant $(INSTALLDIR)/wpa_supplicant/usr/sbin
	cp -rf $(WPA_SUPPLICANT_DIR)/wpa_supplicant/wpa_cli $(INSTALLDIR)/wpa_supplicant/usr/sbin
	cp -rf $(WPA_SUPPLICANT_DIR)/wpa_supplicant/libwpa_client.so $(INSTALLDIR)/wpa_supplicant/usr/lib

.PHONY: wpa_supplicant-clean
wpa_supplicant-clean:
	+$(MAKE) -C $(WPA_SUPPLICANT_DIR)/wpa_supplicant clean

.PHONY: iw
iw: libnl
	+$(MAKE) -C $(IW_DIR)

.PHONY: iw-install
iw-install:
	install -d $(INSTALLDIR)/iw/usr/sbin
	cp -rf $(IW_DIR)/iw $(INSTALLDIR)/iw/usr/sbin

.PHONY: pcienic
pcienic: LINUX-4.1_DIR := $(abspath $(BASEDIR)/../../../../../../kernel/linux-4.1)
pcienic:
	+$(strip $(MAKE) -C $(LINUX-4.1_DIR)) -j8 ARCH=arm64 \
	CROSS_COMPILE=aarch64-buildroot-linux-gnu- \
	M=../../bcmdrivers/broadcom/net/wl/bcm94908/main/components/router/hnd_wl \
	EXTRA_CFLAGS="$(shell cat $(BASEDIR)/components/router/hnd_wl/wlflags.tmp)" \
	OSLLX=1 SIUTILS=1 \
	modules

ifneq ($(CMWIFI),)
ifeq ($(call wlan_version_ge,$(BCM_KVERSIONSTRING),5.15.0),TRUE)
export BCMSTDARG_CFLAGS_OVERRIDE = bcmutils.o bcmxtlv.o: CFLAGS += -I$(LINUX_DIR)/include
endif # BCM_KVERSIONSTRING >= 5.15.0
endif # CMWIFI

#
# Generic rules
#

%:
	+$(if $(wildcard $*/),$(MAKE) -C $* EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" ARCH=$(ARCH),@true)

%-clean:
	[ ! -d $* ] || $(MAKE) -C $* INSTALLDIR=$(INSTALLDIR)/$* clean

%-install:
	+$(if $(wildcard $*/), \
	  $(MAKE) -C $* install EXTRA_LDFLAGS="$(EXTRA_LDFLAGS)" INSTALLDIR=$(INSTALLDIR)/$*, \
	  @true \
	 )

$(obj-y) $(obj-n) $(obj-clean) $(obj-install): dummy

ifeq ($(CONFIG_STBAP),y)
.PHONY: stbap-pkg
stbap-pkg:
	install -d $(STBAP_TARGET_DIR)/etc
	install -d $(STBAP_TARGET_DIR)/etc/init.d
	install -d $(STBAP_TARGET_DIR)/sbin
	install -d $(STBAP_TARGET_DIR)/usr/sbin
	install -d $(STBAP_TARGET_DIR)/bin
	install -d $(STBAP_TARGET_DIR)/usr/lib
	install -d $(STBAP_TARGET_DIR)/lib/firmware/brcm
ifeq ($(PLT),arm64)
	install -d $(STBAP_TARGET_DIR)/lib64
	cp -r ${BASEDIR}/components/router/${PLT}-glibc/target/usr/lib/* ${STBAP_TARGET_DIR}/lib64
	cp ${BASEDIR}/components/router/${PLT}-glibc/target/lib/libnv2hapdcfg.so ${STBAP_TARGET_DIR}/lib64
else
	install -d $(STBAP_TARGET_DIR)/lib
	cp -r ${BASEDIR}/components/router/${PLT}-glibc/target/usr/lib/* ${STBAP_TARGET_DIR}/lib
endif
	cp $(BASEDIR)/src/shared/nvram/stbap_nvram.txt ${STBAP_TARGET_DIR}/etc/nvrams_ap_default.txt
	cp $(BASEDIR)/src/shared/nvram/stbap_nvram_non7278.txt ${STBAP_TARGET_DIR}/etc/nvrams_ap_default_non7278.txt
	cp ${BASEDIR}/components/router/rc/stbap_init.sh ${STBAP_TARGET_DIR}/sbin/stbap_init.sh
	chmod 777 ${STBAP_TARGET_DIR}/sbin/stbap_init.sh
	cp ${BASEDIR}/components/router/rc/stbap_init_non7278.sh ${STBAP_TARGET_DIR}/sbin/stbap_init_non7278.sh
	chmod 777 ${STBAP_TARGET_DIR}/sbin/stbap_init_non7278.sh
	cp ${BASEDIR}/components/router/rc/stbhotplug ${STBAP_TARGET_DIR}/sbin
	chmod 777 ${STBAP_TARGET_DIR}/sbin/stbhotplug
	cp ${BASEDIR}/components/router/rc/stbap_rcS ${STBAP_TARGET_DIR}/etc/init.d/rcS
	chmod 755 ${STBAP_TARGET_DIR}/etc/init.d/rcS
	cp ${BASEDIR}/components/router/${PLT}-glibc/target/sbin/rc ${STBAP_TARGET_DIR}/sbin
	cp ${BASEDIR}/components/router/${PLT}-glibc/target/sbin/wps_pbcd ${STBAP_TARGET_DIR}/sbin
	cp ${BASEDIR}/components/router/${PLT}-glibc/target/usr/sbin/* ${STBAP_TARGET_DIR}/usr/sbin
	cp ${BASEDIR}/components/router/${PLT}-glibc/target/bin/* ${STBAP_TARGET_DIR}/bin
	cp -r ${BASEDIR}/components/router/${PLT}-glibc/target/lib ${STBAP_TARGET_DIR}/
ifeq ($(WLTEST),1)
	if [ ! -e ${STBAP_TARGET_DIR}/lib/firmware/brcm/*.bin ]; then \
		cp ${BASEDIR}/firmware_mfg/* $(STBAP_TARGET_DIR)/lib/firmware/brcm; \
	fi
else
	if [ ! -e ${STBAP_TARGET_DIR}/lib/firmware/brcm/*.bin ]; then \
		cp ${BASEDIR}/firmware_prd/* $(STBAP_TARGET_DIR)/lib/firmware/brcm; \
	fi
endif
	cp -r ${BASEDIR}/components/router/${PLT}-glibc/target/www ${STBAP_TARGET_DIR}/
	tar -C ${PLT}-glibc/stbap_binaries_${LINUXVER} -czf target_stbap_binaries_${PLT}_${LINUXVER}.tar.gz ./
	mv target_stbap_binaries_${PLT}_${LINUXVER}.tar.gz ${PLT}-glibc/
	rm -rf ${STBAP_TARGET_DIR}
endif # CONFIG_STBAP

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
