# Adjust uCode make variables/targets for inclusion into FW build.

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

_ucode_mk_dir := $(dir $(lastword $(MAKEFILE_LIST)))
_ucode_rel := components/ucode/dot11_firmware
_ucode_path := $(abspath $(_ucode_mk_dir)../../../$(_ucode_rel))

include $(abspath $(_ucode_mk_dir)utils.mk)

ALL_D11CONFS := D11CONF D11CONF2 D11CONF3 D11CONF4 D11CONF5
# TODO Review minor revid bitmask when re-implementing NIC builds.
ALL_D11MCONFS := D11CONF_MINOR

# $(call .setD11CONFmasks,uc_revids)
# Set all D11CONF bitmasks for given list of uCode revids.
# 1) Accumulate major and minor bitmasks of arbitrary size,
#    D11ConfFull and D11ConfMFull.
# 2) Divide the bitmasks into 32-bit vars from ALL_D11CONFS and
#    ALL_D11MCONFS.
define .setD11CONFmasks
$(eval \
  D11ConfFull := 0
  D11ConfMFull := 0
  $(foreach _d11rev,$1,
    D11ConfFull := $$(call \
      .revid2mask,$$(D11ConfFull),$(_d11rev)))
  $(foreach _d11_m_rev,$1,
    D11ConfMFull := $$(call \
      .revid_minor2mask,$$(D11ConfMFull),$(_d11_m_rev)))
  $(foreach _d11conf,$(ALL_D11CONFS),
    _word_mask := $$(call .mask2word,$$(D11ConfFull))
    $(_d11conf) := $$(firstword $$(_word_mask))
    D11ConfFull := $$(lastword $$(_word_mask)))
  $(foreach _d11_m_conf,$(ALL_D11MCONFS),
    _word_m_mask := $$(call .mask2word,$$(D11ConfMFull))
    $(_d11_m_conf) := $$(firstword $$(_word_m_mask))
    D11ConfMFull := $$(lastword $$(_word_m_mask)))
)
endef

# Add uCode result files to various file lists.
# $(call .add_ucode_results)
define .add_ucode_results
$(eval \
  UC_OBJECTS := $(UcCompiledResults:.c=.o)
  # TODO: remove these and use UC_OBJECTS directly in the parent make file
  WLFILES_SRC := $(sort $(foreach _wlfile,$(WLFILES_SRC),$(if \
    $(filter d11_%.c,$(notdir $(_wlfile))),,$(_wlfile))))
  WLFILES_SRC += $(UcCompiledResults)
)
endef

# Default top level uCode directory in original checkout.
UC_WORKSPACE := $(or $(UC_WORKSPACE),$(wildcard \
  $(WL_TOP)$(_ucode_rel)),$(_ucode_path))

UC_MAKEFILE := $(or $(UC_MAKEFILE),$(wildcard $(_ucode_path)/Makefile))
UcodeMakefile := $(UC_MAKEFILE)

UC_BUILD_BASE := $(or $(UC_BUILD_BASE),ucode_build)

# Default shared build and result directories.
ifneq ($(UC_BUILD_SHARED),)
  UC_BUILD := $(abspath $(or $(UC_BUILD), \
              $(TOPBLDDIR),$(CURDIR)/..)/$(UC_BUILD_BASE)$(CHIP))
  UC_RESULT := $(or $(UC_RESULT),$(UCODE),$(UC_BUILD))
endif

# uCode types, such as main, p2p, ulp, etc.
# May be defined in chip confgs and also depend on target options.
UC_TYPES := $(UC_TYPES)
# Pass FW features to uCode.
# Newer chips will supply a space-separated
# TARGET_FEATURES_config_[bus-type]_xxx list, older chips use
# a hyphen-separated TARGET_OPTIONS_config_[bus-type]_xxx list.
  UC_FEATURES := $(or $(TARGET_FEATURES), \
        $(subst -,$(space),$(TARGET_OPTIONS)))

# Do build if required.
# UC_SKIP_BUILD prevents uCode build to be attempted presumably because
# it is present already.  This saves time of evaluating build dependencies.
# The preceding part of this makefile setting variables is still run
# which is different from non-empty UC_PREBUILT or UCODE when no vars are set.
# d11ucode_p2p.c is always built since it holds uCode identification
# used by FW/NIC drivers.
ifeq ($(UC_SKIP_BUILD),)
  $(if $(filter mfgtest,$(_target_options)),$(eval UC_TYPES += main))
  UC_TYPES := $(sort $(UC_TYPES))
  ifeq ($(MAKE_RESTARTS),)
    $(if $(UC_PREBUILT),$(eval UcodeMakefile :=),$(warning \
      UC_REVIDS=$(UC_REVIDS) UC_TYPES=$(UC_TYPES)))
  endif

  # Include uCode makefile only to evaluate result file names.
  define .ucode_res_only
  $(eval \
    UC_INCLUDED := norun
    $$(call .include,$$(UcodeMakefile))
    $$(call .add_ucode_results)
    UcodeMakefile :=
  )
  endef

  # If UCODE is set, uCode is assumed to be prebuilt and
  # results located in $(UCODE) directory.
  ifneq ($(UCODE),)
    UC_RESULT := $(UCODE)
    $(call .ucode_res_only)
  endif

  make_good := $(filter-out 3.% 4.0% 4.1%,$(MAKE_VERSION))
  $(if $(make_good),,$(warning \
    Warning: Obsolete make version $(MAKE_VERSION), skip uCode build.))
  ifneq ($(and $(UcodeMakefile),$(UC_TYPES),$(make_good)),)
    UC_VERBOSE := $(VERBOSE)
    UC_INCLUDED := run
    UC_BUILD := $(or $(UC_BUILD),$(UC_BUILD_BASE))
    UC_GOAL := $(UC_BUILD)/uc_all
    UC_RESULTS_DONE := $(UC_BUILD)/results_done
    UC_RESULT := $(or $(UC_RESULT),$(UC_BUILD))
    # Ensure that uCode top directory is flushed in wlan-lsmake,
    # suppress extra colons.
    LSMAKE_FLAGS := $(subst -N,-N:$(abspath $(UC_BUILD)):,$(LSMAKE_FLAGS))
    LSMAKE_FLAGS := $(patsubst -N%:,-N%,$(subst ::,:,$(LSMAKE_FLAGS)))
    # Save variables common to uCode and FW builds.
    SAVE_CC := $(CC)
    _flag_prefs := C I D EXTRA_C
    $(foreach _pref,$(_flag_prefs),$(eval \
      SAVE_$(_pref)FLAGS := $($(_pref)FLAGS)))
    ifneq ($(filter clean help,$(MAKECMDGOALS)),)
      UC_TYPES :=
      UC_REVIDS :=
      MakeCmdGoals := $(MAKECMDGOALS)
    endif

    $(call .include,$(UcodeMakefile))

    $(call .add_ucode_results)

    # Evaluate uCode .c and .h result file names from uCode top makefile
    # variables for use in FW build if needed.
    #
    # The .c results are evaluated in the makefile for each uCode type ut
    # in a $(ut)_res "attribute", eg. for ut=mu
    # mu_res=$(UC_RESULT)/d11ucode_mu.c .
    #
    # An exception is a dummy type, such as main_dummy, which is there
    # to represent a group of "needed" types, eg. main_15, main_24, etc.
    # The types are listed in a $(ut)_need_utypes attribute and the
    # respective .c files are listed in their _res attrubutes, eg.
    # main_15_res=.../d11ucode_gt15.c, main_24_res=.../d11ucode_ge24.c,
    # etc.
    #
    # All uCode types are listed in a UC_TYPES variable.
    uc_c_results := $(foreach \
      ut,$(UC_TYPES),$(addprefix $(UC_RESULT)/,$(if \
        $(findstring dummy,$($(ut)_res)),$(foreach \
          utn,$($(ut)_need_utypes),$(notdir $($(utn)_res))), \
	$(notdir $($(ut)_res)))))
    # The .h results are evaluated in the makefile for each definition
    # type dt in a $(dt)_res variable, eg. for dt=std
    # std_res=$(UC_RESULT)/d11ucode_shmdefs_$1.h
    #
    # All definition types are listed in a DoDtypes variable. Assign that
    # to an all caps variable that by convention can be overridden.
    UC_DTYPES := $(DoDtypes)
    uc_h_results := $(foreach \
      dt,$(UC_DTYPES),$(addprefix $(UC_RESULT)/,$(notdir $($(dt)_res))))

    .PRECIOUS: $(uc_c_results) $(uc_h_results)
    $(uc_c_results): $(if $(UC_COPY_DIR),uc_copy)
    $(uc_h_results): $(uc_c_results)

    # Compensate for timestamp accuracy loss by cp -p, see make manual.
    .LOW_RESOLUTION_TIME: uc_copy

    .PHONY: uc_copy
    uc_copy: uc_all
	cp -pf $(UC_BUILD)/d11*.[ch] $(UC_COPY_DIR)

    # Restore variables common to uCode and FW builds.
    $(foreach _pref,$(_flag_prefs),$(eval \
      $(_pref)FLAGS := $(SAVE_$(_pref)FLAGS)))
    CC := $(SAVE_CC)

  endif
endif

# Evaluate chip uCode revids and their bitmasks.
# Set D11CONF* bitmasks and pass as defs to compiler.
#
# This is enabled, among other things, by UC_DO_D11CONFS flag configured
# into chip specific makefiles. In some cases passing the defs is not
# desirable because the flags are set in the *.h include files already.
#
# UC_FLAGS is used to pass the flags to recursive makes in FW/NIC builds
# instead of exporting them.
UC_DFLAGS := $(if $(UCODE),-DUCODE_EXTERNAL_PATH=$(UCODE))
UC_FLAGS := $(UC_DFLAGS)
# Pick up d11*.c files from $(UC_RESULT) rather than from src/wl/sys.
vpath d11%.c $(UC_RESULT)
D11SHMDEFS := $(or $(UC_COPY_DIR),$(UC_RESULT))
D11SHMDEFS_WOWL := $(D11SHMDEFS)

ifneq ($(and $(UC_REVIDS),$(UC_RESULT),$(UC_DO_D11CONFS)),)
  $(call .setD11CONFmasks,$(UC_REVIDS))
  _d11_masks := $(foreach _d11conf, \
    $(ALL_D11CONFS) $(ALL_D11MCONFS),-D$(_d11conf)=$($(_d11conf)))
  UC_DFLAGS += $(_d11_masks)
  UC_FLAGS += $(call .varlist2mkvars,$(ALL_D11CONFS) $(ALL_D11MCONFS) \
    UC_RESULT UC_REVIDS UC_TYPES D11SHMDEFS D11SHMDEFS_WOWL UC_VPATH VPATH)
else ifneq ($(UCODE),)
  UC_FLAGS += $(call .varlist2mkvars,UC_VPATH VPATH)
endif # UC_REVIDS,UC_RESULT,UC_DO_D11CONFS

# TODO: remove these and use UC_DFLAGS directly in the parent make file
WLFLAGS += $(UC_DFLAGS)

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
