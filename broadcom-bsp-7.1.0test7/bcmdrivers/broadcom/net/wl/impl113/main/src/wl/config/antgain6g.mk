#
# Helper makefile for building antgain 6g feature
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
# $Id$

.SECONDEXPANSION:

# FD build and NIC build use different base path.
# FD : $(SRCBASE), NIC : $(abspath $(src)/$(SRCBASE_OFFSET))
ANTG_BASE := $(or $(SRCBASE),(abspath $(src)/$(SRCBASE_OFFSET)))/

ANTG_SRC_DIR := components/platcfg_sdk/src/
ANTG_COMP_DIR := $(ANTG_BASE)../components/platcfg_bin/
ANTG_DATA_DIR := $(ANTG_BASE)../components/platcfg_data/antgain6g/

ifeq ($(ANTG_BLOB_INSTALL_DIR),)
  ifneq ($(INSTALL_DIR),)
    ANTG_BLOB_INSTALL_DIR := $(INSTALL_DIR)/etc/wlan/antgdata/
  endif
endif

# Flags
ANTG_FLAGS := -DWL_PLATCFG
ANTG_FLAGS += -DWL_PLATCFG_4X4
ANTG_FLAGS += -DWL_PLATCFG_ROUTER
ANTG_FLAGS += -DWL_ANTGAIN6G
ANTG_FLAGS += -DWL_ANTGAIN6G_4X4
ANTG_FLAGS += -DWL_ANTGAIN6G_ROUTER
# To support only UNII5/6/7 bands
ANTG_FLAGS += -DWL_ANTGAIN6G_SUBBANDS_3

# Files
ANTG_SRC := $(ANTG_SRC_DIR)wlc_platcfg.c
ANTG_SRC += $(ANTG_SRC_DIR)wlc_antgain6g.c

# Variables for yaml files
# Common yaml file for band definitions
ifneq ($(findstring WL_ANTGAIN6G_SUBBANDS_3,$(ANTG_FLAGS)),)
  ANTG_BAND_YAML := $(ANTG_DATA_DIR)6g_subbands_rev3.yaml
else
  ANTG_BAND_YAML := $(ANTG_DATA_DIR)6g_subbands.yaml
endif

# Default yaml
ANTG_DFLT_GAIN_YAML := $(ANTG_DATA_DIR)antgain.yaml
ANTG_DFLT_BLOB := $(addprefix $(ANTG_DATA_DIR),$(notdir \
  $(ANTG_DFLT_GAIN_YAML:%.yaml=%.pcf_blob)))

# For 6GH + 6GL cases
ANTG_LOW_GAIN_YAML := $(wildcard \
  $(ANTG_DATA_DIR)antgain_low.yaml)
ANTG_LOW_BLOB := $(addprefix $(ANTG_DATA_DIR),$(notdir \
  $(ANTG_LOW_GAIN_YAML:%.yaml=%.pcf_blob)))
ANTG_HIGH_GAIN_YAML := $(wildcard \
  $(ANTG_DATA_DIR)antgain_high.yaml)
ANTG_HIGH_BLOB := $(addprefix $(ANTG_DATA_DIR),$(notdir \
  $(ANTG_HIGH_GAIN_YAML:%.yaml=%.pcf_blob)))

.PHONY: pcf_all

pcf_all: $(ANTG_DFLT_BLOB) $(ANTG_LOW_BLOB) $(ANTG_HIGH_BLOB)
$(ANTG_DATA_DIR)%.pcf_blob: $(ANTG_DATA_DIR)%.yaml \
  $(ANTG_BAND_YAML) \
  $(ANTG_COMP_DIR)AntGainCompiler.py \
  $(SRCBASE)/tools/build/msf.py \
  | $$(@D)
	$(info Making $@)
	$(ANTG_COMP_DIR)AntGainCompiler.py \
	  --outputfile=$@.antg_bin $< $(ANTG_BAND_YAML)
	$(ANTG_BASE)/tools/build/msf.py \
	  --output=$@ --file $@.antg_bin 2
antgdata-install: pcf_all

$(ANTG_BLOB_INSTALL_DIR):
	mkdir -p $@

# To be called from Makefile in components/router
.PHONY: antgdata-install
antgdata-install: |$(ANTG_BLOB_INSTALL_DIR)
	 -cp -a $(ANTG_DATA_DIR)*.pcf_blob $(ANTG_BLOB_INSTALL_DIR)

.PHONY: install
install: antgdata-install

# To be called from Makefile in components/router
.PHONY: antgdata-clean
antgdata-clean:
	rm -f $(ANTG_DATA_DIR)*.antg_bin
	rm -f $(ANTG_DATA_DIR)*.pcf_blob

.PHONY: clean
clean: antgdata-clean

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
