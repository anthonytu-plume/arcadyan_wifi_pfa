# This makefile serves following purpose:
#
# 1. It generates native version information by querying
#    SCM and writing the interesting data to a header file.
#
# 2. For select components as listed in compvers.sh
#    it generates component version files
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
# $Id: Makefile 878499 2026-09-03 15:47:36Z $
#
#
#

.NOTPARALLEL:  # make "make -jX clean all" more reliable

src_include := $(dir $(lastword $(MAKEFILE_LIST)))
epivers_comp_base := $(abspath $(src_include)../..)/

# Allow for the historical "main" subdir in router checkouts.
epivers_wksp_base := $(abspath $(firstword $(wildcard \
  $(epivers_comp_base)../main/.. $(epivers_comp_base))))

EPIVERS_H := $(or $(filter %epivers.h,$(MAKECMDGOALS)),epivers.h)

.PHONY: all release
all release: epivers compvers

.PHONY: epivers
epivers: $(EPIVERS_H)

# Generate epivers.h for native branch url using make_epivers.py.
# The recipe is made silent with @ because the script handles verbosity.
# make_epivers.py/svnvers.py decide whether to actually rewrite the file
# (REUSE_VERSION=1 only skips the rewrite if the SVN revision is unchanged).
.PHONY: $(EPIVERS_H)
$(EPIVERS_H):
	@$(strip $(epivers_comp_base)components/tools/bin/make_epivers.py \
	  --workspace-base=$(epivers_wksp_base) \
	  --bsp-patch-support \
	  --custom-vers-support \
	  --legacy \
	  $(if $(FORCE),--force) \
	  $(if $(VERBOSE),-V) \
	  $(abspath $@))

# Generate component versions based on component url
.PHONY: compvers
compvers:
	@if [ -s "compvers.sh" ]; then \
		echo "Generating component versions, if any"; \
		bash compvers.sh; \
	else \
		echo "Skipping component version generation"; \
	fi

# Generate epivers.h for native branch version
.PHONY: clean_compvers
clean_compvers:
	@if [ -s "compvers.sh" ]; then \
		echo "bash compvers.sh clean"; \
		bash compvers.sh clean; \
	else \
		echo "Skipping component version clean"; \
	fi

clean: cleanups := $(wildcard $(EPIVERS_H) epicustomvers.h *.prev)
.PHONY: clean
clean:
	$(if $(cleanups),@set -x; rm -f $(cleanups))

.PHONY: clean_all
clean_all: clean clean_compvers

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
