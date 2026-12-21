#
# Broadcom 802.11bn Networking Device Driver Configuration file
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
# $Id: $
#
# NOTE: This file is for the 6718a0 RAM
# NOTE: This file is a simple copy of the 6726b0 version with
#       no changes so it may require updates to be correct
#

# basic common code
WL=1

# Basic modes
STA=1
AP=1
APSTA=1

# promisc mode
PROMISC=1
WL_MONITOR=1

ADV_PS_POLL=1

# Bluetooth coex stuff
BCMECICOEX=1
# OBSS COEX
WLCOEX=1
# 2 wire coex interface to BT chip
BTC2WIRE=0

# supported OTP type
BCMIPXOTP=1

# Enabling PSK does not make sense for an AP chip
#BCMAUTH_PSK=1
#BCMSUP_PSK=1

WL11AX=1
WL11BE=1
WL11BN=1
UHRDEMO=1
ifeq ($(WLMLO),1)
WL_MLO=1
endif
ifeq ($(WLDMLO),1)
WL_DMLO=1
# MLO Graceful recovery - Temporary Flag for development
BCMMLO_GR=1
endif

# regulatory domains
WL11D=1
WL11N=1
# tallies for debug
WLCNT=1
# Call Admission Control, QoS / 802.11e related
#WLCAC=1

WLAMSDU=1
WLAMSDU_TX=1

# This is by default enabled for APSTA/BTAMP, need not explicitly enable.
#WLRM=1

# radio measurements
WIFI_ACT_FRAME=1
#PACKET_FILTER=1
#PACKET_FILTER2=1

# avoid chip overheating by entering sleep mode on (too) high throughput.
#RECEIVE_THROTTLE=1
DELTASTATS=1

# debug tallies
WLCNTSCB=1
BCMOTP=1
KEEP_ALIVE=1
NO_BCMINTERNAL=1

# multi BSS (AP feature)
MBSS=1
# wireless distribution service, AP feature.
WDS=1
WL11AC=1
WL11AC_160=1
# transmit beam forming
WLTXBF=1
# tx power per rate
PPR_API=1

# For Voice Enterprise(VE)
# radio resource management
WL11K=1
WL11K_AP=1
WL11K_ALL_MEAS=1

# Enable WiFi Blanking for WiFi8 boards with 43840/6718
WIFIBLANKING=1

# driver resident supplicant / fast roaming / 802.11r
WLFBT=1
# 11v wireless radio management info
WLWNM=1
WLSCANCACHE=1

# radar avoidance
WL11H=1

ifeq ($(MFGTEST),1)
BCMNVRAMW=1
BCMNVRAMR=0
else
BCMNVRAMW=0
BCMNVRAMR=1
endif

AMPDU_HOSTREORDER=1

# security / initialization vector related
#BRCMAPIVTW=1

# proximity detection service
#WL_PROXDETECT=1
# improve interworking with external networks
#WL11U=1
# peer to peer offloading
#P2PO=1
# 802.11u ANQP offload / hot spot
#ANQPO=1
L2_FILTER=0
# packet chaining to reduce per-packet overhead
PKTC_DONGLE=1
PKTC_TX_DONGLE=1
# external supplicant to handle fast-roaming properly. Opportunistic Key Caching.
#WL_OKC=1

# 11w (increase security of management frames)
BCMCCMP=1
MFP=1
BCMGCMP=1

BCMSROM=1

# PCIe Latency Tolerance Reporting (LTR)
#WL_LTR=1 changed after ROM release. WL_LTR should be disabled for firmware builds.

BCMPHYCORENUM=4
BCMRADIOREV=0x0
BCMRADIOVER=0x0
ifeq ($(BCMQT_PHYLESS),1)
BCMRADIOID=0x50e8
else
BCMRADIOID=0x50ee
endif

#WLRCC=1

# router options: high ROM priority
WET_DONGLE=1
DWDS=1
#PSTA=1
PKTQ_LOG=1
TXRX_SUMMARY=1

# router options: medium ROM priority
#WLLED=1
WLNAR=1
WL_AP_TPC=1
WLWNM_AP=1
WLCHANIM=1

# router options: lower ROM priority
WL_STA_MONITOR=1

# router options: lowest ROM priority
IGMP_UCQUERY=0
UCAST_UPNP=0
MCAST_REGEN=0
RXCHAIN_PWRSAVE=1
RXCHAIN_PWRSAVE_TRIM_WIFI := 1

PSPRETEND=1
SCB_BS_DATA=1
SCB_TELEMETRY=1
SCB_TRAFFIC_MONITOR=1

#MU MIMO feature
WL_MU_TX=1
#BCMLTECOEX=1
#D3HOT_SUPPORT=1
WLBSSLOAD=1
WLOSEN=1
WLPROBRESP_MAC_FILTER=1
BCMSPLITRX=1
WL_SPLIT_ASSOC=1
#ACKSUPR_MAC_FILTER=1
WLAUTHRESP_MAC_FILTER=1
WL_MODESW=1
WL_OBSS_DYNBW=1
WL_PROT_OBSS=1
# Traffic Allocation Framework (TAF) - dongle configs don't inherit from wl_default
WLTAF=0
WLTAB=0
# For MLO builds, enable WLTAF_DELEGATE if and only if WLTAB is enabled
ifeq ($(WLMLO),1)
ifeq ($(WLTAB),1)
WLTAF_DELEGATE=1
endif
endif
#BCMQT=1

HNDBME=1
WLSMC=1
WLWARENG=1
WLPHYDSP=1
ifneq ($(CONFIG_BCM_CEVENT),)
BCM_CEVENT = $(if $(findstring y,$(CONFIG_BCM_CEVENT)),1,0)
endif
TRAFFIC_THRESH=1
WL_SCAN_DFS_HOME=1
WLSCB_HISTO=1
WLOLPC=1
DFS_TEST_MODE=1
BGDFS_2G=1
WLATM_PERC=1
WL_CHANSPEC_TXPWR_MAX=1

WBPAPD=1

TXSHAPER=1
# Tx Status Transferred using M2M DMA
STS_XFER_TXS=1
# PhyRx Status is transferred as a standalone packet
STS_XFER_PHYRXS_PKT=1
# Trigger Rx Processing on PhyRx Status Interrupt
STS_XFER_PHYRXS_RECV_PROC=1
# Tx/PhyRx Status transfer using HW mailbox pager
STS_XFER_HWMBX=1

#SPP AMSDU Feature
SPP_AMSDU=1

#BA256 feature
#WL_BA256=1

# Event Log Framework with statistics features
BCM_EVENT_LOG=1
WL_ECOUNTERS=1
BCM_PHY_PERI_LOG=1

WLDEAUTH_INTRANSIT_FILTER=1
WLPROBRESP_INTRANSIT_FILTER=1

# Enabling qosmgmt feature
WL_QOSMGMT=1
BCM_QOSMGMT_REL=2
BCM_QOSMGMT_R3=1
BCM_QOSMGMT_R4=1
WL11U=1

WL_SMAC=1

RFEM=1
MDPD=1

BCM_HMO_MACDBG=1
BCM_HMO_SCMEAS=1

WL_RATESEL_SHLADDER=1

# Enable txfdiq cal
TXFDIQ=1

# uCode build variables.
UC_REVIDS := 141
UC_TYPES := main mu btcx_mu btcx_eci wfa
UC_DO_D11CONFS := 1

# WDS flowring expansion
WDS_FREXP=1
USR_BCN_PROBRESP=1

#BCMWD=1
# FIS DUMP Feature
# It is supported since 6726B0.
BCM_FIS_DUMP=1

# TAB status transferred using M2M DMA
STS_XFER_MACINFOSTS=1
#Dynamic BW per PPDU
WL_DBW=1

# Ratemem offload
BCM_HMO_RATEMM=135168  #528*256 bytes

WL_SCF=1
# Host offload for ulmu statistics
BCM_HMO_ULMU_STATS=1

# ===== 802.11bi Enhanced Privacy Protection (EPP) =====
WL_EPP=1

# ===== IEEE8021X-over-Auth-frame =====
WL_IEEE8021X_AUTH=1

FAKECHAN=1
POWER_LIMITS_PRECALC=1

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 et
