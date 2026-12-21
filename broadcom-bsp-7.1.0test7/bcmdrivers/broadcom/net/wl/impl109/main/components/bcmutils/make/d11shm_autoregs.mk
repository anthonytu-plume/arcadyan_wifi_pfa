# Include file to generate d11 shm and/or core regs files.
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

########################################################################
# The "d11_*" namespace is for variables which might need to be set by
# the including makefile whereas a leading underscore (_d11_*) means
# internal to this makefile (never set by caller). Recognized input
# variables from including makefile:
#   - d11_base:    top of the checkout tree
#   - d11_cflags:  optional flags to C compiler
#   - d11_dflags:  optional -D flags to C compiler
#   - d11_iflags:  optional -I flags to C compiler
#   - d11_obj:     directory where generated files land (default=.)
#   - d11_prqs:    optional set of prerequisites
#   - d11_ooprqs:  optional set of order-only prerequisites
########################################################################

# Remember the location of this makefile.
_d11_mk_dir := $(dir $(lastword $(MAKEFILE_LIST)))

# Pick up some basic definitions.
include $(abspath $(_d11_mk_dir)utils.mk)

d11_named_init ?= 1

_d11_base := $(call .stdd,$(d11_base))
_d11_shmdir := $(_d11_base)components/shared/d11shm/
_wl_sysdir := $(_d11_base)src/wl/sys/

# Core revids without the minor number suffix.
_all_revids := $(sort $(foreach _revid,$(UC_REVIDS),$(firstword \
      $(subst .,$(space),$(_revid)))))

# Generate uCode SHM files d11shm[_sc].*

_d11_shmdefs_dir := $(or $(UCODE),$(UC_RESULT))/

# Set variables per uCode type.
_d11_ucode_types := ucode_std ucode_aux $(if $(filter scan,$(UC_TYPES)),ucode_scan)

_d11_ut := ucode_std
$(_d11_ut)_d11shm_h := d11shm.h
$(_d11_ut)_header := d11ucode_shmdefs_std.h

_d11_ut := ucode_aux
$(_d11_ut)_d11shm_h := d11shm_aux.h
$(_d11_ut)_header := d11ucode_shmdefs_aux.h

_d11_ut := ucode_scan
$(_d11_ut)_d11shm_h := d11shm_sc.h
$(_d11_ut)_header := d11ucode_shmdefs_scan.h

# Set target-specific variables, used by each target:
#   _d11_shmdefs_header - full name of input file d11ucode_shmdefs_*.h file.
#   _d11_ucode_type - type of generated uCode initializer.
# Set .c: .h dependency.
# Accumulate d11shm targets.
# $(call .set_d11shms,d11_ucode_type)
define .set_d11shms
$(eval \
  d11shm := $(d11_obj)$($1_d11shm_h)
  $$(d11shm): _d11_shmdefs_header := $(_d11_shmdefs_dir)$($1_header)
  $$(d11shm): _d11_ucode_type := $1
  $$(d11shm): $(_d11_shmdefs_dir)$($1_header)
  $$(d11shm:.h=.c): $$(d11shm)
  d11shm_targets := $$(strip $$(d11shm_targets) $$(d11shm))
)
endef

$(foreach _ut,$(_d11_ucode_types),$(call .set_d11shms,$(_ut)))

# d11shm_structs_decl.h is required for all d11shm targets. The first
# target is made to generate d11shm_structs_decl.h with a
# _d11_generate_structs_decl target-specific variable. The remaining
# targets depend on d11shm_structs_decl.h.
d11shm_target1 := $(firstword $(d11shm_targets))
d11shm_targets_rest := $(wordlist 2,$(words $(d11shm_targets)),$(d11shm_targets))
d11shm_decl := $(d11_obj)d11shm_structs_decl.h
$(d11shm_target1): _d11_generate_structs_decl := 1
$(d11shm_decl): $(d11shm_target1)
$(d11shm_targets_rest): $(d11shm_decl)

# Prefix to many files below.
pf = $(basename $@)
# In the following rule $@ is $(d11_obj)d11shm*.h , $(pf) is
# $(d11_obj)d11shm* , $(notdir $(pf)) is d11shm* .
$(call .vbt,$(d11shm_targets),4)
$(d11shm_targets): $(addprefix $(_d11_shmdir), d11shm_c.pl \
                    d11shm.pl d11shm_func.pl) \
                    $(_wl_sysdir)d11shm.tpl \
                    $(d11_prqs) | $(d11_ooprqs)
	$(call .vb,0,Generate $@ for revid(s) $(_all_revids) in $(CURDIR))
	$(call .vbb,Generating d11shm.tpl -> $(pf).c & $@) \
	$(strip $(RM) $(wildcard $(addprefix $(pf),.c .h \
          _main_functions.c _func_decl.h _defaults.h _shmdefs_t.h \
          _structs_inits.c _main_structs.c _declarations.h _partial.c \
          _func_*.c $(if $(_d11_generate_structs_decl),$(d11shm_decl)))))
	$(strip for d11rev in $(_all_revids); do \
	  $(_d11_shmdir)d11shm.pl \
	    --ucode_type=$(_d11_ucode_type) \
	    --d11rev=$$d11rev \
	    --named_init=$(d11_named_init) \
	    --stem=$(notdir $(pf)) \
	    --i_d11shm_template=$(_wl_sysdir)d11shm.tpl \
	    --o_d11shm_defaults=$(pf)_defaults.h \
	    $(if $(_d11_generate_structs_decl), \
              --o_d11shm_structs_decl=$(d11shm_decl)) \
	    --o_d11shm_shmdefs_t=$(pf)_shmdefs_t.h \
	    --o_d11shm_declarations=$(pf)_declarations.h \
	    --o_d11shm_structs_inits=$(pf)_structs_inits.c \
	    --o_d11shm_main_structs=$(pf)_main_structs.c \
	    --o_d11shm_func_partial=$(pf)_func_$(_d11_ucode_type)_partial.c \
	    --o_d11shm_hdr=$@ && \
	    $(CC) -E -P -include $(_d11_shmdefs_header) \
	      $(d11_iflags) $(d11_cflags) $(d11_dflags) \
	      -DD11_REV=$$d11rev $(pf)_structs_inits.c >$(pf)_partial.c && \
	  $(_d11_shmdir)d11shm_c.pl \
	    --ucode_type=$(_d11_ucode_type) \
	    --stem=$(notdir $(pf)) \
	    --d11rev=$$d11rev \
	    --i_d11shm_partial=$(pf)_partial.c \
	    --o_d11shm_c=$(pf).c; \
	done)
	$(strip $(_d11_shmdir)d11shm_func.pl \
	  --ucode_type=$(_d11_ucode_type) \
	  --i_d11shm_func_partial=$(pf)_func_$(_d11_ucode_type)_partial.c \
	  --o_d11shm_func_decl=$(pf)_func_decl.h \
	  --o_d11shm_main_functions=$(pf)_main_functions.c)
	cat $(pf)_main_structs.c $(pf)_main_functions.c >>$(pf).c

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
