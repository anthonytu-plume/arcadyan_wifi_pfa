# Makefile for hotspot packet encoder & decoder module.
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
# $Id: Makefile 832637 2023-11-10 01:20:39Z $
#

#####################################################################################
##################### Following items require developer customization. ##############
#####################################################################################

# Src folder path
SRC_PATH = ../../../../../../main/src
# Components folder path
COMPONENTS_PATH = ../../../../../components

WLAN_ComponentsInUse += bcmwifi math
include $(SRC_PATH)/makefiles/WLAN_Common.mk

# Source file path
SOURCE = ../bcm_encode.c ../bcm_decode.c ../bcm_encode_ie.c ../bcm_decode_ie.c \
	 ../bcm_encode_gas.c ../bcm_decode_gas.c ../bcm_encode_hspot_anqp.c \
	 ../bcm_decode_hspot_anqp.c ../bcm_encode_anqp.c ../bcm_decode_anqp.c \
	 ../bcm_encode_qos.c ../bcm_decode_qos.c ../bcm_encode_wnm.c ../bcm_decode_wnm.c \
	 ../bcm_decode_p2p.c $(SRC_PATH)/shared/bcmwifi/src/bcmwifi_channels.c ../../util/trace.c

# Header file path
INCLUDE = $(WLAN_ComponentIncDirsR) $(WLAN_IncDirsR) ../../include .. .

# Unit tests file path
TEST_SRC = main.c test_bcm_enc_dec.c test_bcm_enc_dec_ie.c test_bcm_enc_dec_gas.c \
	   test_bcm_enc_dec_anqp.c test_bcm_enc_dec_hspot_anqp.c test_bcm_enc_dec_qos.c \
	   test_bcm_enc_dec_wnm.c

# Check tool directory path (from the unit test source directory)
CHECK_ROOT_PATH = $(SRC_PATH)/unittest

#####################################################################################
##################### None customized parameter #####################################
#####################################################################################

# Central make file path
include $(CHECK_ROOT_PATH)/unittest.mk
