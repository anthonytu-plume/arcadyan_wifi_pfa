# Generic portion of the Broadcom wl NIC driver makefile.
#
# input: O_TARGET, CONFIG_WL_CONF and wl_suffix
# output: obj-m, obj-y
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

# Example values of Makefile variables used in this Makefile:
# src: ../../bcmdrivers/broadcom/net/wl/bcm963178/main/components/router/hnd_wl/
# SRCBASE_OFFSET:  ../../../../main/src
# ROUTERBASE_OFFSET: ../../router
# WLCONF_O: wlconf.o
# obj ../../bcmdrivers/broadcom/net/wl/bcm963178/main/components/router/hnd_wl/
# TARGET wl

# The CWD is the linux kernel root dir, e.g. kernel/linux-4.19

wl_generic_mkfile_dir := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
ifneq ($(wildcard $(src)/$(SRCBASE_OFFSET)/router/dpsta),)
  DPSTASRC := $(SRCBASE_OFFSET)/router/dpsta
else
  DPSTASRC := $(SRCBASE_OFFSET)/../components/router/dpsta
endif

# Allow repetitive includes of files, as this file is included repeatedly.
# $(call .includef,<file path>[,-])
.includef = $(call .include,$(abspath $1),$2,,1)

use_realpath := $(wildcard /bin/realpath)

# Evaluate relative path matching WL_OBJS path.
# $(call .relp,path,std_dir)
# $1, path which to make relative.
# $2, prefix the path above and the result with standard directories if set.
.relp = $(if $2,$(src)/)$(call .relpath,$(wl_generic_mkfile_dir),$(if \
  $2,$(wl_generic_mkfile_dir)/$(SRCBASE_OFFSET)/)$1,$(use_realpath),-m)

CLM_FILE_SUFFIX := _nic
CLM_FILE_SUFFIX_NIC := _nic

ucode_src := $(call .relp,../components/ucode/dot11_firmware,1)/
uc_build := $(ucode_src)build
UC_RESULT := $(call .relp,../src/wl/sys,1)/
uc_result := $(UC_RESULT)
local_obj := $(call .stdd,$(obj))
wlconf_h := $(if $(WLCONF_H),$(local_obj)$(WLCONF_H))

# With wlc.c present and REUSE_PREBUILT_WL set no wl build, otherwise build.
REBUILD_WL_MODULE := $(and $(wildcard $(WLSRC_BASE)/wl/sys/wlc.c),$(if \
  $(REUSE_PREBUILT_WL),,1))

uc_results_done := $(UC_RESULT)results_done
uc_types := $(UC_RESULT)uc_types

ifneq ($(RELEASE_UCODE),)
  # Do not build wl module, prebuild uCode only.
  REBUILD_WL_MODULE :=
  WLCONF_H :=
  # Prebuild entire uCode.
  UC_REVIDS :=
  UC_TYPES :=
  # Copy uCode version file to results directory thus making it
  # available to the next build stage together with uCode results.
  .PHONY: rel_ucode
  rel_ucode: $(uc_results_done)
	cp -a $(uc_build)/urev.c $(UC_RESULT)
  .PHONY: rel_ucode_clean_obj
  rel_ucode_clean_obj:
  ifneq ($(wildcard $(ucode_src)),)
	$(MAKE) --makefile $(ucode_src)Makefile clean
	rm -f $(uc_results_done) $(uc_types)
  endif
  .PHONY: rel_ucode_clean
  rel_ucode_clean:
	$(if $(wildcard $(ucode_src)),rm -rf $(ucode_src))
endif

$(if $(REBUILD_WL_MODULE),$(info --- Rebuild WL module ---))

# If source directory (src/wl/sys) exists and REUSE_PREBUILT_WL is unset,
# build inside $(SRCBASE_OFFSET)/wl/sys, otherwise use pre-builts.
ifneq ($(REBUILD_WL_MODULE),)
  # Get the source files and flags from the specified config file.
  $(call .assert,CONFIG_WL_CONF,CONFIG_WL_CONF undefined; \
    var_vlist($(VLIST)) var_config_wl_use(CONFIG_WL_USE=$(CONFIG_WL_USE)))

  WLCONFFILE := $(CONFIG_WL_CONF)
  WLCFGDIR := $(WLSRC_BASE)/wl/config

  # Include router config to source MFP, HSPOT & WNM settings.
  $(call .includef,$(ROUTER_BASE)/.config)

  KBUILD_CFLAGS += -I$(ROUTER_BASE)/bcmdrv/include
  KBUILD_CFLAGS += -DBCMDRIVER -Dlinux
  KBUILD_CFLAGS += -DBCA_HNDROUTER
  KBUILD_CFLAGS += -DBCM_ROUTER
  ifeq ($(CMWIFI),)
    KBUILD_CFLAGS += -Wno-error=date-time
  else ifneq ($(CMWIFI_RDKB),)
    # RDK toolchain supports date-time, OpenBFC stbgcc-4.8-1.5 does not.
    KBUILD_CFLAGS += -Wno-error=date-time
  endif

  ifneq ($(CMWIFI),)
    # BCMINTERNAL and BCMDBG are getting enabled by default.
    # Disabling here till actual fix is found.
    NO_BCMINTERNAL := 1
    NO_BCMDBG := 1
  endif

  ifneq ($(and $(strip $(CONFIG_BCM_WKB)),$(strip $(CONFIG_BCM_PKTFWD))),)
    WLWKB := 1
  endif

  ifeq ($(CONFIG_BCM_WL_NPO),y)
    WLNPO := 1
  endif

  ifeq ($(CONFIG_BCM_WL_FWSPC),y)
    WL_FWSPC := 1
  endif

  # Define OS flag to pick up wl osl file from wl.mk.
  WLLX := 1
  ifdef CONFIG_DPSTA
    DPSTA := 1
  endif
  ifdef CONFIG_CR4_OFFLOAD
    WLOFFLD := 1
  endif
  $(call .includef,$(WLCFGDIR)/$(WLCONFFILE))

# Rest OK
#ifdef BCMOTP
  # Define the BCMOTP_SHARED_SYMBOLS_USE flag to NOT pick up the bcmotp.c.
  # file from wl.mk for adding BCMNVRAMR and BCMNVRAMW to the compile flag.
  ifeq ($(BCMOTP),1)
    BCMOTP_SHARED_SYMBOLS_USE := 1
  endif
#endif

  ifeq ($(WLAUTOD11SHM),1)
    # Include makefile to build d11 shm files.
    D11SHM_SRCBASE := $(src)/$(SRCBASE_OFFSET)
    # Match the optimized relative path in WL_OBJS for d11shm.c file.
    D11SHM_TEMPDIR := $(call .relp,../src/wl,1)
    ccflags-y += -I$(D11SHM_TEMPDIR)
    IFLAGS += -I$(D11SHM_TEMPDIR)
    D11SHM_IFLAGS := $(IFLAGS)
    ifneq ($(CMWIFI),)
      D11SHM_IFLAGS += -I$(src)
    endif
    D11SHM_CFLAGS := $(DFLAGS) $(IFLAGS) $(WFLAGS)
    D11SHM_CFGFILE := $(D11SHM_SRCBASE)/wl/sys/wlc_cfg.h
    D11SHMCDIR := src/wl
    $(call .includef,$(D11SHM_SRCBASE)/makefiles/d11shm.mk)
    D11SHM_TARGET := $(D11SHM_HEADER)
    D11SHM_CFLAGS += $(CMWIFI_RDK_CFLAGS)
  endif

  ifeq ($(WLAUTOD11REGS),1)
    # Include makefile to build d11 REGS files.
    AUTOREGS_SRCBASE := $(src)/$(SRCBASE_OFFSET)
    # Match the optimized relative path in WL_OBJS for autoreg*.c files.
    AUTOREGS_TEMPDIR := $(call .relp,../src/wl,1)
    ccflags-y += -I$(AUTOREGS_TEMPDIR)
    IFLAGS += -I$(AUTOREGS_TEMPDIR)
    AUTOREGS_IFLAGS := $(IFLAGS)
    ifneq ($(CMWIFI),)
      AUTOREGS_IFLAGS += -I$(src)
    endif
    AUTOREGS_CFLAGS := $(DFLAGS) $(IFLAGS) $(WFLAGS)
    D11REGS_CFGFILE := $(AUTOREGS_SRCBASE)/wl/sys/wlc_cfg.h
    AUTOREGSCDIR := src/wl
    $(call .includef,$(AUTOREGS_SRCBASE)/makefiles/autoregs.mk)
    AUTOREGS_TARGET := $(AUTOREGS_TEMPDIR)/d11regsoffs.h
    AUTOREGS_CFLAGS += $(CMWIFI_RDK_CFLAGS)
  endif

  ifeq ($(strip $(WLNPO)), 1)
    ccflags-y += -DBCM_WL_NPO -DBCM_NPO_RADIO_CAP
    WLFILES_SRC += ../../shared/impl1/wl_npo_ipc.c
  endif

  # Clear UC_RESULT so that UCODE_RAM_DIR in wl.mk evaluates to the
  # default value src/wl/sys expected by NIC build, then restore it.
  UC_RESULT :=
  $(call .includef,$(WLCFGDIR)/wl.mk)
  UC_RESULT := $(uc_result)

  WLAN_ComponentsInUse := accel avs awd bcmwifi bcmcrypto ppr olpc \
    keymgmt iocv dump hal phy msch chctx math
  # Old name of phy, preserve for compatibility.
  WLAN_ComponentsInUse += phymods
  ifeq ($(WLCLMAPI),1)
    WLAN_ComponentsInUse += clm clm-api
  endif
  ifeq ($(WL_MBO),1)
    ifeq ($(MBO_AP),1)
      WLAN_ComponentsInUse += encode gas mbo_oce
    endif
  endif
  ifeq ($(WL_OCE),1)
    ifeq ($(OCE_AP),1)
      WLAN_ComponentsInUse += mbo_oce
    endif
  endif

  ifneq ($(CONFIG_AIRIQ),)
    WLAN_ComponentsInUse += airiq airiq_drv
  endif

  ifeq ($(FTM),1)
    WLAN_ComponentsInUse += ftm
    WLAN_ComponentsInUse += pasn
  endif

  ifeq ($(WL_ANTGAIN6G),1)
    WLAN_ComponentsInUse += platcfg_sdk
  endif

  # For trunk driver, we need the accel component. This will be a
  # no-op while compiling drivers from other older branches.
  # WLAN_ComponentsInUse += accel

  # NOTE: .includef here causes compile error (typedefs.h not found).
  include $(abspath \
    $(src)/$(SRCBASE_OFFSET)/makefiles/WLAN_Common.mk)

  ccflags-y += $(WLAN_ComponentIncPath)
  ccflags-y += $(WLAN_StdIncPathA)

  ifeq ($(WLFILES_SRC),)
    $(error Error: WLFILES_SRC is undefined in $(WLCFGDIR)/$(WLCONFFILE))
  endif

  ifeq ($(WLCLMAPI),1)
    ifeq ($(WLCLMLOAD),1)
      CLM_TYPE := min
    else
      CLM_TYPE := router
    endif
    # wlc_clm_data_nic.o, wlc_clm_data_nic.c paths must match the path in
    # WL_OBJS so optimizing the path for clm.
    # If the /bin/realpath utility is available, use it for simplicity.
    # If not, fall back to internal custom makefile code.
    optimized_clm_path := $(call .relp,../components/clm-api/src,1)
    $(call \
      WLAN_GenClmCompilerRule,$(optimized_clm_path),$(src)/$(SRCBASE_OFFSET))
  endif  # WLCLMAPI

  # Need -I. to pick up wlconf.h in build directory.

  ccflags-y += -DWL_ALL_PASSIVE

  ifeq ($(CONFIG_CACHE_L310),y)
    ccflags-y += -DWL_PL310_WAR
  endif

  ccflags-y += -DDMA $(WLFLAGS)
  ifeq ($(CMWIFI),)
    ccflags-y += -Werror
  else
    ccflags-y += -Wno-error
  endif

  ccflags-y += \
    -I$(src) \
    -I$(src)/.. \
    -I$(WLSRC_BASE)/wl/linux \
    -I$(WLSRC_BASE)/wl/sys \
    -I$(WLSRC_BASE)/wl/dot1as/include \
    -I$(WLSRC_BASE)/wl/dot1as/src \
    -I$(WLSRC_BASE)/wl/proxd/include

  ccflags-y += \
    -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
    -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
    -I$(INC_BRCMSHARED_PUB_PATH)/$(BRCM_BOARD)

  ifneq ($(strip $(BUILD_HND_NIC)),)
    # BCA_HNDNIC to be used to differentiate between FD and NIC
    # mode operation on BCA_HNDROUTER platforms.
    ccflags-y += -DBCA_HNDNIC
  endif
  ifneq ($(strip $(BUILD_OPENWRT_NATIVE)),)
    ifneq ($(BUILD_BCMSMESH_OPENWRT),y)
      # For native OpenWrt we need stricter cfg80211 API compliance.
      ccflags-y += -DWL_CFG80211_STRICT
    endif
  else ifeq ($(BUILD_PRPL_FEEDS),y)
    ifneq ($(BUILD_SMARTMESH_FOR_PRPL),y)
      ccflags-y += -DWL_CFG80211_STRICT -DPRPL_FEEDS
    endif
  else ifeq ($(RDKB_ONE_WIFI),y)
    ccflags-y += -DWL_CFG80211_STRICT
  endif  # BUILD_OPENWRT_NATIVE

  ifeq ($(RDKB_ONE_WIFI),y)
    ccflags-y += -DRDKB_ONE_WIFI
  endif

  ifneq ($(CONFIG_CC_OPTIMIZE_FOR_SIZE),y)
    ccflags-y += -finline-limit=2048
  endif

  # Include path for dpsta.h.
  ccflags-y += -I$(src)/$(DPSTASRC)

  # Build the phy source files iff -DPHY_HAL is present.
  # Handle phy location in either src (legacy) or components (modern).
  ifneq ($(findstring PHY_HAL,$(WLFLAGS)),)
    PHYLOC := $(firstword $(wildcard \
      $(src)/$(SRCBASE_OFFSET)/../components/phy/old \
      $(src)/$(SRCBASE_OFFSET)/wl/phy))
    ccflags-y += -I$(PHYLOC)
  else
    WLFILES_SRC := $(filter-out src/wl/phy/%,$(WLFILES_SRC))
    WLFILES_SRC := $(filter-out components/phy/%,$(WLFILES_SRC))
  endif  # PHY_HAL

#ifdef WLTEST
  ifeq ($(WLTEST),1)
    ccflags-y += -DBCMDBG_PHYDUMP
  endif
#endif

  # Allow C99/C11 extensions such as variable declaration in for loop.
  ccflags-y += -std=gnu99
  # Relax the warning to allow the mixed mode declaration and code.
  ccflags-y += -Wno-declaration-after-statement

  # wl shared directory.
  ifeq ($(strip $(USE_WLAN_SHARED)), 1)
    ifneq ($(and $(strip $(CONFIG_BLOG)),$(strip $(CONFIG_BCM_WIFI_FORWARDING_DRV))),)
      WLWFD := 1
    endif
    ifneq ($(strip $(CONFIG_BCM_HND_EAP)),)
      WLEAPBLD := 1
    endif
    ifneq ($(and $(strip $(CONFIG_BLOG)),$(or $(strip $(CONFIG_BCM_ARCHER_WLAN)),$(strip $(CONFIG_BCM_CROSSBOW_WLAN)))),)
      # Archer WLAN (implements WiFi Forwarding Driver).
      WLWFD := 1
      ccflags-y += -DBCM_AWL
      WLFILES_SRC += ../../shared/impl1/wl_awl.c
    endif

    ifeq ($(BCM_WIFI_MAC_TLM), 1)
      WLFILES_SRC += ./src/shared/bcm_wl_export.c
    endif

    # Settings that apply only to WFD.
    ifeq ($(strip $(WLWFD)), 1)
      ccflags-y += -DBCM_WFD
      ifneq ($(strip $(CONFIG_BCM_CROSSBOW)),)
        ccflags-y += -DBCM_WLHDR
      endif

      WLFILES_SRC += ../../shared/impl1/wl_wfd.c
    endif  # WLWFD

    # TODO: Settings that apply to WFD or EAP. These should be independent of
    # WFD or EAP, but one build currently build, enable and run
    # PKTFWD while not really using it. No way to detect that in a
    # Makefile. Fix later when that one build enables WFD.
    ifneq ($(filter 1,$(WLWFD) $(WLEAPBLD)),)
      ifneq ($(strip $(CONFIG_BCM_PKTFWD)),)
        ccflags-y += -DBCM_PKTFWD
        ifneq ($(BUILD_HND_EAP_AP1),y)
          ccflags-y += -DWL_PKTQUEUE_RXCHAIN
        endif
        ccflags-y += -DWL_PKTFWD_INTRABSS

        # Enable credit based Host Flow Control.
        ifneq ($(strip $(CONFIG_BCM_PKTFWD_FLCTL)),)
          ccflags-y += -DBCM_PKTFWD_FLCTL
        endif

        WLFILES_SRC += ../../shared/impl1/wl_pktfwd.c
      endif  # CONFIG_BCM_PKTFWD

      ifneq ($(strip $(CONFIG_BCM_EAPFWD)),)
        ccflags-y += -DBCM_EAPFWD
      endif
      ccflags-y += -I$(abspath $(WLSRC_BASE)/../../../shared/impl1)

      # PKT Chaining is NOT supported with WKB.
      ifeq ($(strip $(WLWKB)),)
        ifneq ($(BUILD_HND_EAP_AP1),y)
          ccflags-y += -DPKTC -DPKTC_TBL
        endif
      endif # WLWKB

    endif  # WLWFD|WLEAPBLD
    WLFILES_SRC += ../../shared/impl1/wl_thread.c

    ifneq ($(strip $(CONFIG_BLOG)),)
      ccflags-y += -DBCM_BLOG
      WLFILES_SRC += ../../shared/impl1/wl_blog.c
    endif

    ifneq ($(strip $(CONFIG_BCM_BPM_BULK_FREE)),)
      ccflags-y += -DBPM_BULK_FREE
    endif
  endif # USE_WLAN_SHARED

  # Enable to use PCIe MSI interrupts if enabled by BSP.
  ifeq ($(CONFIG_PCI_MSI),y)
    ccflags-y += -DBCM_WLAN_PCIE_MSI
  endif

  ifneq ($(strip $(CONFIG_BCM_WLAN_64BITPHYSADDR)),)
    ccflags-y += -DBCMDMA64OSL
  endif

  ifneq ($(strip $(CONFIG_BCM_KF_NBUFF)),)
    ccflags-y += -DBCM_NBUFF -DBCM_NBUFF_PKT
    ccflags-y += $(INC_RDP_FLAGS)

    ifeq ($(strip $(WLWKB)), 1)
      ccflags-y += -DBCM_WKB
      ccflags-y += -DBCM_NBUFF_IS_WKB
      ccflags-y += -DBCM_WLHDR
    endif
  endif # CONFIG_BCM_KF_NBUFF

  # Packet chaining 16-bit chain index support.
  ifneq ($(strip $(CONFIG_BCM_WLAN_16BIT_STATION_CHAIN_IDX_SUPPORT)),)
    ccflags-y += -DCONFIG_BCM_WLAN_16BIT_STATION_CHAIN_IDX_SUPPORT
  endif

  ifneq ($(strip $(BCA_CPEROUTER)),)
    # Speed service.
    # Always compile in due to binary compatibility issue.
    WLFILES_SRC += ../../shared/impl1/wl_spdsvc.c

    ifneq ($(strip $(CONFIG_BCM_WLAN_NIC_RX_RNR_ACCEL)),)
      ccflags-y += -DMC_RX_LOOPBACK_ENABLED
    endif
  endif

  # NOTE: Bulk DMA not supported by CM, no member named dma_index
  # in struct sk_buff.
  ifeq ($(CMWIFI),)
    ccflags-y += -DBULK_PKTLIST
  endif

  # Broadcom serial LED Controller, used when WLLED is defined.
  ifneq ($(strip $(CONFIG_BCM_WLCLED)),)
    ccflags-y += -DWLLED_CLED
  endif

  ifeq ($(BAS_WLHAL),y)
    $(call .includef, \
      $(WLSRC_BASE)/../components/bas_hal/wlhal/src/bas_wlhal_wl_router.mk)
  endif

  ifneq ($(BCM_HEATMAP),)
    # These flags apply only to wl.ko when we build with BCM_HEATMAP.
    ccflags-y += -fsanitize=address
    ccflags-y += -Wframe-larger-than=8192
    ccflags-y += -Wno-builtin-declaration-mismatch
    ccflags-y += --param asan-instrumentation-with-call-threshold=0
    ccflags-y += --param asan-stack=0
    ccflags-y += --param asan-instrument-allocas=0
    ccflags-y += --param asan-globals=0
  endif

  # Save the $(ccflags-y) into a file and use gcc's @file option to
  # include them for C compilation to avoid "execvp Argument too long".
  wlflags := \
    $(sort $(filter -D%,$(ccflags-y))) \
    $(filter-out @% -D% -I%,$(ccflags-y)) \
    $(filter @%,$(ccflags-y)) \
    $(addprefix -I,$(abspath $(patsubst -I%,%,$(filter -I%,$(ccflags-y)))))
  $(info ### ccflags-y is $(sort $(filter-out -I%,$(wlflags))))

  ifneq ($(filter-out 3.%,$(MAKE_VERSION)),)
    $(file > $(local_obj)wlflags)
    $(foreach wlflag,$(wlflags),$(file >> $(local_obj)wlflags,$(wlflag)))
  else
    $(shell echo $(wlflags) > $(local_obj)/wlflags)
  endif

  # Help the "cmd-check" macro of the kernel to detect command line changes
  # by changing the command line when the contents of wlflags file has
  # changed. Do this by hashing wlflags and creating a dummy definition
  # with the hash.
  ccflags-y := @$(local_obj)wlflags -D__WLFLAGS_SHA1_$(firstword \
    $(shell sha1sum $(local_obj)/wlflags))

  # The paths in WLFILES_SRC need a bit of adjustment.
  # WLFILES_SRC1 ->
  #   ../components/avs/src/avs.c ../../../shared/impl1/wl_spdsvc.c
  WLFILES_SRC1 := $(addprefix ../,$(filter-out src/%,$(WLFILES_SRC)))

  # WLFILES_SRC2 ->
  #   shared/bcm_app_utils.c
  #   wl/sys/wldev_common.c wl/keymgmt/src/km_hw_dump.c
  WLFILES_SRC2 := $(patsubst src/%,%,$(filter src/%,$(WLFILES_SRC)))

  # WL_OBJS_T ->
  # $(wl_generic_mkfile_dir)../../../../main/src/shared/bcm_app_utils.o \
  # $(wl_generic_mkfile_dir)../../../../main/src/wl/sys/wldev_common.o \
  # $(wl_generic_mkfile_dir)../../../../main/src/../components/avs/src/avs.o \
  # $(wl_generic_mkfile_dir)../../../../main/src/../../../shared/impl1/wl_spdsvc.o \
  # $(wl_generic_mkfile_dir)../../../../main/src/../components/phy/cmn/radar/phy_radar_utils.o
  WL_OBJS_T := $(patsubst %.c,%.o,$(addprefix \
    $(wl_generic_mkfile_dir)$(SRCBASE_OFFSET)/,$(WLFILES_SRC1) \
    $(WLFILES_SRC2)))

  # WL_OBJS ->  ../../avs/src/avs.o ../../phy/cmn/radar/phy_radar_utils.o \
  # ../../../../../shared/impl1/wl_spdsvc.o ../../../src/shared/bcm_app_utils.o \
  # ../../../src/wl/keymgmt/src/km_hw_dump.o ../../../src/wl/sys/wldev_common.o
  # If /bin/realpath utility available, use it for simplicity,
  # otherwise fall back to internal custom makefile code.
  WL_OBJS := $(sort $(call .relp,$(WL_OBJS_T)))

  # wl-objs is for linking to wl.o.
  $(TARGET)-objs := $(WLCONF_O) $(WL_OBJS)
  obj-$(CONFIG_BCM_WLAN) := $(TARGET).o

else  # SRCBASE/wl/sys doesn't exist

  # Assume prebuilt object module(s) in src/wl/linux directory.
  ifneq ($(wl_suffix),)
    prebuilt := wl_$(wl_suffix).o
  else
    prebuilt := wl.o
  endif
  $(TARGET)-objs := $(SRCBASE_OFFSET)/wl/linux/prebuilt/$(prebuilt)
  obj-$(CONFIG_BCM_WLAN) := $(TARGET).o

endif  # REBUILD_WL_MODULE

# WL_CONF_H: wlconf.h

UPDATESH := $(WLCFGDIR)/diffupdate.sh

ifneq ($(filter y,$(CONFIG_BCM96765)),)
  WLTUNEFILE := wltunable_lx_6765.h
  wlconfig_lx := wlconfig_lx_6765.mk
else ifneq ($(filter y,$(CONFIG_BCM96766)),)
  WLTUNEFILE := wltunable_lx_6766.h
  wlconfig_lx := wlconfig_lx_6766.mk
else ifneq ($(filter y,$(CONFIG_BCM96764)),)
  WLTUNEFILE := wltunable_lx_6764.h
  wlconfig_lx := wlconfig_lx_6764.mk
else ifneq ($(filter y,$(CONFIG_BCM96776)),)
  WLTUNEFILE := wltunable_lx_6776.h
  wlconfig_lx := wlconfig_lx_6776.mk
else ifneq ($(filter y,$(CONFIG_BCM96775)),)
  WLTUNEFILE := wltunable_lx_6775.h
  wlconfig_lx := wlconfig_lx_6775.mk
else
  WLTUNEFILE := wltunable_lx_router.h
  wlconfig_lx := wlconfig_lx_router.mk
endif

ifneq ($(REBUILD_WL_MODULE),)
  $(info wlconfig_lx=$(wlconfig_lx))
  include $(abspath $(WLCFGDIR)/$(wlconfig_lx))
endif

ifeq ($(wildcard $(ucode_src)),)
  UC_PREBUILT := 1
else
  uc_result_files := $(addprefix $(UC_RESULT),$(call .shell-e,$(MAKE) \
    -C $(ucode_src) -s uc_types2results | awk '!/:/ {print $$2}'))
  $(foreach uc_result_file,$(uc_result_files),$(eval \
    $(uc_result_file:%.c=%.o): $(uc_result_file)))
  $(uc_result_files): $(uc_results_done)
endif

# Convert WLFILE_SRC file list to choice of file base names for shell
# case ... esac command.
# When only NoMatch is in the choice, compile all uCode types.
wlfiles_src_choice := $(subst $(space),|,$(strip \
  NoMatch $(filter d11%.c,$(notdir $(WLFILES_SRC)))))

# Evaluate uCode types corresponding to required uCode result files.
# - obtain <uCode type> to <uCode result file> map with uCode makefile.
# - in loop
#   - read map line containing uCode type, uCode result type pair.
#   - assign uCode type to $1, uCode result file to $2.
#   - construct shell expression to match uCode files with those
#     listed in $(WLFILES_SRC) and print corresponding uCode type:
#       case $2 in <wlfile_src file basename>|...) echo $1;; esac
# - save selected uCode types to file.
$(uc_types):
	set -o pipefail; $(MAKE) -C $(ucode_src) -s uc_types2results | \
	  grep -Ev '^all|:' | while read line; do set -- $$line; case $$2 in \
	    $(wlfiles_src_choice)) echo $$1;; esac; done >$@
UC_MAX_JOBS := $(or $(BRCM_MAX_JOBS),$(JOBS),20)

# uCode object list.
uc_objs :=

# $(call .uc_add_dep,uc_dep)
# 1. Add object name in the dependency file to the object list. The object
#    is the first line/word of the dependency file without the trailing ':'.
# 2. Include the dependency file so the make sees the object's dependencies.
define .uc_add_dep
$(eval \
  uc_obj := $$(patsubst %:,%,$$(firstword $$(file < $1)))
  uc_objs += $$(uc_obj)
  $$(call .includef,$1)
)
endef

# Recursive wildcard. From
# https://stackoverflow.com/questions/2483182/recursive-wildcards-in-gnu-make
# $(call .rwildcard,dr ...,pattern)
# TODO: move to utils.mk
.rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call .rwildcard,$d,$2) \
  $(filter $(subst *,%,$2),$d))

# Find all NIC uCode object dependency defining files (with suffix .d).
# Skip if uCode is prebuilt.
uc_deps := $(if $(UC_PREBUILT),,$(call .rwildcard,$(uc_build),*.d))

# Evaluate uCode object names, accumulate dependencies.
$(foreach uc_dep,$(uc_deps),$(call .uc_add_dep,$(uc_dep)))
# This rule acts on objects to be rebuilt based on their dependencies.
# Remove obsolete object, uCode ready file, d11shm config file forcing
# object recompile/relink and NIC rebuild.
$(uc_objs):
	rm -f $@ $(uc_results_done) $(wlconf_h)

# TODO: Remove UC_EMPTY_ARRAYS once empty arrays are not needed in wl.ko.
# Read uCode types from file created above.
# LOGNAME is set in CMWIFI builds.
$(uc_results_done): $(uc_types) $(uc_objs)
	+@$(strip set -x; env --ignore-environment $(MAKE) \
	  --makefile $(ucode_src)Makefile --jobs $(UC_MAX_JOBS) \
	  UC_REVIDS='$(UC_REVIDS)' UC_TYPES='$(strip $(file < $<))' \
	  UC_BUILD=$(uc_build) UC_RESULT=$(UC_RESULT) UC_EMPTY_ARRAYS=1 \
	  LOGNAME=$$LOGNAME PATH=$$PATH $(if $(MOCK_HOME),HOME=$(MOCK_HOME)))
	[[ -f $@ ]]

$(obj)/$(WLCONF_O): $(wlconf_h) $(D11SHM_TARGET) $(AUTOREGS_TARGET) FORCE

ifneq ($(D11SHM_TARGET),)
  $(D11SHM_TARGET): $(wlconf_h)
endif

ifneq ($(AUTOREGS_TARGET),)
  $(AUTOREGS_TARGET): $(wlconf_h)
endif

$(addprefix $(obj)/,$(WL_OBJS)): $(wlconf_h) $(D11SHM_TARGET) $(AUTOREGS_TARGET)

ifneq ($(WL_PHYLIB),)
  PHYLIB_OBJS := $(addprefix ../../../,$(sort $(patsubst %.c,%.o,$(PHY_SRC))))
  $(addprefix $(obj)/,$(PHYLIB_OBJS)): $(wlconf_h) \
    $(D11SHM_TARGET) $(AUTOREGS_TARGET)
  lib-y += $(PHYLIB_OBJS)
  $(TARGET)-objs += lib.a
endif

$(WLCONF_H): $(wlconf_h)
	cp -a $< $@

$(wlconf_h): $(WLCFGDIR)/$(WLTUNEFILE) $(if \
  $(UC_PREBUILT),,$(uc_results_done)) FORCE
	[[ ! -f $@ ]] || chmod +w $@
	@echo Check and update config file.
	@echo VLIST = $(VLIST)
	@echo CONFIG_WL_CONF = $(CONFIG_WL_CONF)
	@echo WLTUNEFILE = $(WLTUNEFILE)
	cp $< wltemp
	$(UPDATESH) wltemp $@

FORCE:

# Prefix with $(SRCBASE_OFFSET) to prevent a prefix being added automatically.
clean-files += \
  $(addprefix $(SRCBASE_OFFSET), \
    /wl/d11regs* \
    /wl/d11shm* \
    /wl/autoregs* \
    /wl/sys/uc_types \
    /wl/sys/results_done)
clean-files += \
  $(patsubst $(src)/%,%,$(uc_build)) \
  $(patsubst $(src)/%,%,$(uc_result_files)) \
  $(WLCONF_O) \
  $(WLCONF_H) \
  $(wlconf_h)
ifeq ($(UC_PREBUILT),)
  clean-files += \
    $(addprefix $(SRCBASE_OFFSET), \
      /wl/sys/d11ucode_*.c \
      /wl/sys/d11ucode_shmdefs_*.h \
      /wl/sys/d11lmac_code.c)
endif

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
