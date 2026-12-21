#
# Makefile for the Broadcom auxcore driver auxsta.ko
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
# $Id$
#

#
# Bridges the router build (obj-$(BUILD_BCM_WLAUXSTA) += wlauxsta in
# ../Makefile, enabled via the WLAUXSTA.arch profile extension) into
# aux_sta's own standalone dongle-firmware make system. Invoked through
# the generic %/%-clean/%-install rules at the bottom of ../Makefile,
# same mechanism used for the "wlaux" (accesshw aux core) subdir.
#

# ../Makefile doesn't include make.common, so pull it in ourselves to get
# $(KCROSS_COMPILE) (AArch64 kernel/module toolchain, used below for the DHD
# module build) -- same as bootloaders/armtf/Makefile and secureos/optee/Makefile.
include $(BUILD_DIR)/make.common

# aux_sta targets the WLAN chip's bare-metal Cortex-M core, not ../Makefile's
# inherited Linux userspace ARM toolchain. CC/AS/LD/etc arrive here as
# command-line overrides (via hndrouter's "CC=${CC}"), which beat aux_sta's
# own plain "CC := $(CROSS_COMPILE)-gcc" -- so override them back with fresh
# command-line assignments for arm-none-eabi, which take precedence in turn.
UNEXPORT_TOOLCHAIN_VARS := env -u AR -u AS -u LD -u NM -u RANLIB -u STRIP \
  -u SIZE -u CFLAGS
AUX_STA_TOOLCHAIN_VARS := CROSS_COMPILE=arm-none-eabi \
  CC=arm-none-eabi-gcc AS=arm-none-eabi-gcc LD=arm-none-eabi-ld \
  AR=arm-none-eabi-ar NM=arm-none-eabi-nm RANLIB=arm-none-eabi-ranlib \
  STRIP=arm-none-eabi-strip SIZE=arm-none-eabi-size

# aux_sta's Makerules only uses $MAKEVER for its "make --version" banner, not
# to pick the make binary. build_linux.sh defaults it to the legacy 3.81,
# which would misreport now that this runs under 4.4.1+; pass the right value
# just for this invocation so it doesn't leak to sibling targets.
ORIG_MAKEVER  := $(MAKEVER)
AUX_STA_MAKEVER := MAKEVER=4.4.1

# aux_sta lives as a sibling of "main" ($(ALLSRCBASE)/aux_sta); the dongle
# firmware checkout is one level deeper, under its "eap-firmware" subdir.
AUX_STA_TOP       := $(ALLSRCBASE)/aux_sta
AUX_STA_FW        := $(AUX_STA_TOP)/eap-firmware
AUX_STA_MAKE_FW   := $(AUX_STA_FW)/src/dongle/make/wl

# "eap-apps" holds the host-side (Linux userspace) companion tools -- wl.exe
# and dhd.exe -- each with their own ordinary Makefile and self-derived
# WL_TOP, so (unlike eap-firmware below) they need no WL_TOP override here.
AUX_STA_APPS       := $(AUX_STA_TOP)/eap-apps
AUX_STA_WLEXE_DIR  := $(AUX_STA_APPS)/components/wlexe
AUX_STA_DHDEXE_DIR := $(AUX_STA_APPS)/components/dhdexe

# wlexe/dhdexe land under $(ALLSRCBASE)/build/apps/<name>/eap/linuxarm_access/
# arm_le, not under eap-apps/ itself. wlexe's own linux-wlexe.mk renames its
# TARGETENV=linuxarm_access executable "aux" (avoids colliding with the main
# radio's own wl.exe); dhdexe has no equivalent rename.
#
# dhdexe's Makefile only builds dhd_daemon when $(TARGET) (not $(TARGETENV))
# contains "-linux-" -- otherwise only plain "dhd" is built, and the install
# recipe below fails copying a dhd_daemon that was never produced. TARGET=
# eap-linux satisfies that check.
AUX_STA_WLEXE_BLDDIR  := $(ALLSRCBASE)/build/apps/wlexe/eap/linuxarm_access/arm_le
AUX_STA_DHDEXE_BLDDIR := $(ALLSRCBASE)/build/apps/dhdexe/eap/linuxarm_access/arm_le

# "dongle-host-driver-source" holds the DHD (Dongle Host Driver) Linux kernel
# module source, built against this profile's own arm64 kernel -- unlike
# eap-firmware's bare-metal dongle firmware or eap-apps' userspace tools.
#
# LINUXDIR is set to $(KERNEL_DIR) from make.common for this profile's kernel.
#
# CROSS_COMPILE must be pinned explicitly, though: ../Makefile's own exported
# CROSS_COMPILE/CC target the router's 32-bit ARM userspace toolchain, not
# the 64-bit AArch64 one this kernel module needs. Passing CROSS_COMPILE
# alone isn't enough either -- CC arrives here as an inherited command-line
# override (see UNEXPORT_TOOLCHAIN_VARS above), which a plain
# "CC := $(CROSS_COMPILE)gcc" can't clear -- so CC/AS/LD/etc are all set
# fresh here too, which does take precedence.
#
# CFLAGS needs unexporting (not just overriding) for a different reason: this
# driver's own Makefile only ever appends to CFLAGS ("CFLAGS += ..."), and a
# command-line-origin CFLAGS= would silently make GNU make drop every later
# "+=" instead of appending -- discarding this module's own defines/-I paths.
# Unexporting instead leaves CFLAGS merely unset, so "+=" builds it up fresh.
AUX_STA_DHD_SRC    := $(AUX_STA_TOP)/dongle-host-driver-source
AUX_STA_DHD_DIR    := $(AUX_STA_DHD_SRC)/source/components/dhd/src/dhd/linux
# Same AArch64 toolchain ../Makefile's own kernel-module build uses, resolved
# via the build system's own $(KCROSS_COMPILE) instead of a hardcoded path.
AUX_STA_DHD_CROSS  := $(KCROSS_COMPILE)
AUX_STA_DHD_TOOLCHAIN_VARS := CROSS_COMPILE=$(AUX_STA_DHD_CROSS) \
  CC=$(AUX_STA_DHD_CROSS)gcc AS=$(AUX_STA_DHD_CROSS)as LD=$(AUX_STA_DHD_CROSS)ld \
  AR=$(AUX_STA_DHD_CROSS)ar NM=$(AUX_STA_DHD_CROSS)nm \
  RANLIB=$(AUX_STA_DHD_CROSS)ranlib STRIP=$(AUX_STA_DHD_CROSS)strip \
  SIZE=$(AUX_STA_DHD_CROSS)size OBJCOPY=$(AUX_STA_DHD_CROSS)objcopy \
  OBJDUMP=$(AUX_STA_DHD_CROSS)objdump
AUX_STA_DHD_TARGET := dhd-cfg80211-debug-dscp_policy-eap-idsup-msgbuf-pciedw-pciefd-qosmap

# The dhd Makefile picks DHD_MODULE_NAME ("dhd" vs "aux_dhd") based on a
# LINUXVER heuristic only known at build time. Force it explicitly instead,
# since this module always needs to land as aux_dhd.ko (see install below).
AUX_STA_DHD_MODULE_NAME := aux_dhd

# The dhd Makefile's objdir name embeds LINUXVER, only known at build time;
# locate it via wildcard rather than hardcoding a kernel version.
#
# Deliberately "=" (recursive), not ":=": the objdir/.ko don't exist until
# the wlauxsta recipe above has actually built the module. A ":=" would
# expand $(wildcard ...) once at Makefile *parse* time -- before that recipe
# runs -- and freeze empty for the rest of the run. "=" instead re-expands
# the wildcard each time these are referenced, i.e. when the install recipe
# below expands them, by which point the build has completed.
AUX_STA_DHD_OBJDIR = $(firstword $(wildcard $(AUX_STA_DHD_DIR)/$(AUX_STA_DHD_TARGET)-*))
AUX_STA_DHD_KO     = $(firstword $(wildcard $(AUX_STA_DHD_OBJDIR)/$(AUX_STA_DHD_MODULE_NAME)*_stripped.ko))

# aux_sta/eap-firmware's own WL_TOP auto-detection walks upward looking for a
# ".wlbase" file or "main/" subdir; since neither aux_sta/ nor
# aux_sta/eap-firmware/ has one, it overshoots onto impl55/ (which has both)
# and computes a bogus WL_TOP. Pass WL_TOP explicitly to avoid that.
AUX_STA_WL_TOP := WL_TOP=$(AUX_STA_FW)/

# Firmware image to build: <chip>-<mem>/<cfg>@<customer>. PROJECT is "rtecdc"
# for this build, so images land as rtecdc.bin/rtecdc.map/logstrs.bin below.
AUX_STA_TARGET := 43802a0-roml/config-2_pcie_perf@eap
AUX_STA_BLDDIR_FW := $(AUX_STA_FW)/build/dongle/$(AUX_STA_TARGET)
AUX_STA_FW_INSTALL_DIR := $(INSTALL_DIR)/etc/wlan/auxsta

# aux_sta/eap-firmware's dongle make system requires GNU make 4.4.1+
# (grouped-target rules); the build system's own $(MAKE) is 4.4.1+.

# $(AUX_STA_TOP) isn't checked into the depot -- it ships as a single
# customer-package tarball (packages/eap/43802e.tgz) wrapping three
# separately-compressed subtrees (eap-apps/, eap-firmware/,
# dongle-host-driver-source/) inside a "nw_rel_1/" wrapper dir.
AUX_STA_PKG     := $(BUILD_DIR)/packages/eap/43802e.tgz

# packages/eap/ also carries loose (non-tarballed) files alongside the
# archive -- board config/nvram (*.txt), init/load scripts (*.sh), and the
# CLM blob -- that ship straight through to the install tree.
AUX_STA_PKG_DIR    := $(dir $(AUX_STA_PKG))
AUX_STA_PKG_EXTRAS := $(wildcard $(AUX_STA_PKG_DIR)*.txt) \
  $(wildcard $(AUX_STA_PKG_DIR)*.sh) $(AUX_STA_PKG_DIR)43802.clm_blob

# Extracted through a scratch staging dir (torn down after), guarded by
# $(AUX_STA_STAMP) so this ~150MB tarball only re-extracts after a fresh
# checkout or a "clean".
AUX_STA_STAGE := $(AUX_STA_TOP)/.pkg_stage
AUX_STA_STAMP := $(AUX_STA_TOP)/.extracted

# ../Makefile invokes this Makefile with no explicit goal, relying on GNU
# make's implicit default (first target in the file) -- which would
# otherwise silently become $(AUX_STA_STAMP) instead of "wlauxsta". Pin it
# explicitly so that stays correct regardless of ordering above.
.DEFAULT_GOAL := wlauxsta

$(AUX_STA_STAMP): $(AUX_STA_PKG)
	rm -rf $(AUX_STA_STAGE)
	mkdir -p $(AUX_STA_STAGE) $(AUX_STA_APPS) $(AUX_STA_FW) $(AUX_STA_DHD_SRC)
	tar -xf $(AUX_STA_PKG) -C $(AUX_STA_STAGE)
	tar -xzf $(AUX_STA_STAGE)/nw_rel_1/eap-src.tar.gz -C $(AUX_STA_APPS)
	tar -xzf $(AUX_STA_STAGE)/nw_rel_1/eap-firmware.tar.gz -C $(AUX_STA_FW)
	tar -xjf $(AUX_STA_STAGE)/nw_rel_1/dongle-host-driver-source.tar.bz2 \
	  -C $(AUX_STA_DHD_SRC)
	rm -rf $(AUX_STA_STAGE)
	chmod -R 777 $(AUX_STA_TOP)
	touch $@

.PHONY: wlauxsta
wlauxsta: $(AUX_STA_STAMP)
	+$(UNEXPORT_TOOLCHAIN_VARS) $(MAKE) -C $(AUX_STA_MAKE_FW) \
	  $(AUX_STA_TOOLCHAIN_VARS) $(AUX_STA_MAKEVER) $(AUX_STA_WL_TOP) \
	  SIGNSERVER=NotAvailable $(AUX_STA_TARGET)
	+$(MAKE) -C $(AUX_STA_WLEXE_DIR) CUSTOMER=eap -j16 TARGETENV=linuxarm_access
	+$(MAKE) -C $(AUX_STA_DHDEXE_DIR) CUSTOMER=eap -j16 TARGETENV=linuxarm_access \
	  TARGET=eap-linux
	+$(UNEXPORT_TOOLCHAIN_VARS) $(MAKE) -C $(AUX_STA_DHD_DIR) -j16 ARCH=arm64 \
	  $(AUX_STA_DHD_TOOLCHAIN_VARS) DHD_MODULE_NAME=$(AUX_STA_DHD_MODULE_NAME) \
	  LINUXDIR=$(KERNEL_DIR) \
	  TARGETS="$(AUX_STA_DHD_TARGET)" $(AUX_STA_DHD_TARGET)

.PHONY: clean
clean:
	+$(UNEXPORT_TOOLCHAIN_VARS) $(MAKE) -C $(AUX_STA_MAKE_FW) \
	  $(AUX_STA_TOOLCHAIN_VARS) $(AUX_STA_MAKEVER) $(AUX_STA_WL_TOP) \
	  $(AUX_STA_TARGET)/clean
	+$(MAKE) -C $(AUX_STA_WLEXE_DIR) CUSTOMER=eap TARGETENV=linuxarm_access clean
	+$(MAKE) -C $(AUX_STA_DHDEXE_DIR) CUSTOMER=eap TARGETENV=linuxarm_access clean
	# TARGETS must be overridden here too: the dhd Makefile's default TARGETS
	# is a self-referential recursive variable that errors at parse time
	# unless overridden first.
	+$(MAKE) -C $(AUX_STA_DHD_DIR) TARGETS="$(AUX_STA_DHD_TARGET)" LINUXDIR=$(KERNEL_DIR) clean
	# $(AUX_STA_TOP) came entirely from the packages/ tarball, not the depot,
	# so clean removes it outright rather than leaving partial state.
	rm -rf $(AUX_STA_TOP)

$(AUX_STA_FW_INSTALL_DIR):
	mkdir -p $@

.PHONY: install
install: | $(AUX_STA_FW_INSTALL_DIR)
	cp -f $(AUX_STA_BLDDIR_FW)/rtecdc.bin $(AUX_STA_FW_INSTALL_DIR)/
	cp -f $(AUX_STA_BLDDIR_FW)/logstrs.bin $(AUX_STA_FW_INSTALL_DIR)/
	cp -f $(AUX_STA_BLDDIR_FW)/rtecdc.map $(AUX_STA_FW_INSTALL_DIR)/
	cp -f $(AUX_STA_WLEXE_BLDDIR)/aux $(AUX_STA_FW_INSTALL_DIR)/aux_wl
	cp -f $(AUX_STA_DHDEXE_BLDDIR)/dhd $(AUX_STA_FW_INSTALL_DIR)/aux_dhd
	cp -f $(AUX_STA_DHDEXE_BLDDIR)/dhd_daemon $(AUX_STA_FW_INSTALL_DIR)/
	cp -f $(AUX_STA_DHD_KO) $(AUX_STA_FW_INSTALL_DIR)/$(AUX_STA_DHD_MODULE_NAME).ko
	cp -f $(AUX_STA_PKG_EXTRAS) $(AUX_STA_FW_INSTALL_DIR)/

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
