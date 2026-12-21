#
# System Services Makefile - Unified configuration for hnd.ko and wl.ko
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
# <<Broadcom-WL-IPTag/Open:>>
#
# This makefile provides unified configuration for system services modules
# that must maintain ABI compatibility between hnd.ko and wl.ko.
#
# Both hnd.ko and wl.ko MUST use identical feature configurations
# (BCM_BTRACE, BCM_INTSTATS, etc.) to ensure consistent globals_t layout.
#
# $Id$

# Build type detection
#
# Input variables:
#   ROUTER_BASE  - Router build path, set by hnd_wl/Makefile (P4)
#   BCMHNDLIB=1  - Router hnd.ko build, set by components/hnd/Makefile (P4)
#   FULLDNGLBLD=1- FD firmware build, set by src/dongle/make/Makeconf
#
# BUILD_TYPE values:
#   ROUTER_HND - Router hnd.ko, infrastructure modules compiled here
#   ROUTER_WL  - Router wl.ko, driver-specific modules compiled here
#   FD         - FD firmware (rtecdc.bin), all modules compiled here
#   NIC        - NIC wl.ko, all modules compiled here
#   DHD_HND    - Veloce/FD host hnd.ko (src/dhd/hnd), same infrastructure as ROUTER_HND

# Veloce/FD host hnd.ko build (src/dhd/hnd/Makefile) sets this before including this file
ifeq ($(DHD_HND_BUILD),1)
	BUILD_TYPE := DHD_HND
else
	# Router vs non-router
	ifneq ($(ROUTER_BASE)$(BCMHNDLIB),)
		# Router platform (ROUTER_BASE set by P4, or BCMHNDLIB for hnd.ko)
		ifeq ($(BCMHNDLIB),1)
			BUILD_TYPE := ROUTER_HND
		else
			BUILD_TYPE := ROUTER_WL
		endif
	else
		# Non-router platform (NIC or FD)
		ifeq ($(FULLDNGLBLD),1)
			BUILD_TYPE := FD
		else
			BUILD_TYPE := NIC
		endif
	endif
endif

# Debug build detection: use same make variables as wl.mk (DEBUG, WLDEBUG, BCMDBG).
# DEBUG implies internal build; no debug flags = release.
SYSTEM_SERVICES_DEBUG := 0
ifneq ($(filter 1,$(DEBUG) $(WLDEBUG) $(BCMDBG)),)
	SYSTEM_SERVICES_DEBUG := 1
endif
# When NO_BCMINTERNAL is not set, treat as internal except for NIC release.
# NIC release = BUILD_TYPE NIC with no debug flags (handled above). FD/router set
# NO_BCMINTERNAL=1 in their config for release.
ifneq ($(NO_BCMINTERNAL),1)
	ifneq ($(BUILD_TYPE),NIC)
		SYSTEM_SERVICES_DEBUG := 1
	endif
endif

# Enable debugging features such as DMI, statistics and tracing in internal builds
ifeq ($(SYSTEM_SERVICES_DEBUG),1)
	BCM_BTRACE          ?= 1
	BCM_INTSTATS        ?= 1
	BCM_INTR_STATS      ?= 1
	BCM_TIMERS_STATS    ?= 1
	BCM_SCHEDULER_STATS ?= 1
endif

# Binary event tracing support
BCM_BTRACE ?= 0
ifeq ($(BCM_BTRACE),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_BTRACE
	BCM_OBJECT_ID := 1

	# Also enable interrupt command support to enable 'cmd intr tracedata' command
	BCM_INTR_CMDS := 1

	# Enable tracing at driver load
	# Trace mode and trace categories can be configured in bcm_btrace.c:btrace_init()
	#
	# Note: if FD load failures are seen after enabling, reduce the trace buffer
	#       size for FD, see BTRACE_BUFSIZE_BYTES
	ifeq ($(BCM_BTRACE_ENABLE),1)
		SYSTEM_SERVICES_WLFLAGS += -DBCM_BTRACE_ENABLE
	endif

	# Enable automatic function tracing
	# Specify the files for which to enable function tracing in shared/bcm_btrace_config.txt
	ifeq ($(BCM_BTRACE_FUNC),1)
		SYSTEM_SERVICES_WLFLAGS += -DBCM_BTRACE_FUNC
	endif
endif

# Integrated statistics support
BCM_INTSTATS ?= 0
ifeq ($(BCM_INTSTATS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_INTSTATS
	BCM_OBJECT_ID := 1

	# Enable statistics gathering at driver load
	SYSTEM_SERVICES_WLFLAGS += -DBCM_INTSTATS_ENABLE

	# Enable additional statistics
	SYSTEM_SERVICES_WLFLAGS += -DBCM_INTSTATS_TIMESTAMPS
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_INTSTATS_PAGEFAULTS
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_INTSTATS_RAC	# May need increased stack due to RAC API
endif

# Scheduler statistics support
BCM_SCHEDULER_STATS ?= 0
ifeq ($(BCM_SCHEDULER_STATS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_SCHEDULER_STATS
	BCM_SCHEDULER_CMDS := 1

	# Set default threshold for worklet busy warnings, set to 0 to disable.
	BCM_SCHEDULER_BUSY_WARN_THRESHOLD_US ?= 0
	SYSTEM_SERVICES_WLFLAGS += -DBCM_SCHEDULER_BUSY_WARN_THRESHOLD_US=$(BCM_SCHEDULER_BUSY_WARN_THRESHOLD_US)
endif

# Interrupt management module statistics support
BCM_INTR_STATS ?= 0
ifeq ($(BCM_INTR_STATS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_INTR_STATS
	BCM_INTR_CMDS := 1
endif

# Timer statistics support
BCM_TIMERS_STATS ?= 0
ifeq ($(BCM_TIMERS_STATS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_TIMERS_STATS
	BCM_TIMERS_CMDS := 1
endif

# Scheduler command handlers (e.g. 'wl cmd scheduler set')
BCM_SCHEDULER_CMDS ?= 0
ifeq ($(BCM_SCHEDULER_CMDS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_SCHEDULER_CMDS
	BCM_OBJECT_ID := 1
endif

# Timer command handlers (e.g. 'wl cmd timers')
BCM_TIMERS_CMDS ?= 0
ifeq ($(BCM_TIMERS_CMDS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_TIMERS_CMDS
	BCM_OBJECT_ID := 1
endif

# Interrupt command handlers (e.g. 'wl cmd intr')
BCM_INTR_CMDS ?= 0
ifeq ($(BCM_INTR_CMDS),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_INTR_CMDS
	BCM_OBJECT_ID := 1
endif

# Unified Memory Access (UMA) configuration for debug builds
ifeq ($(SYSTEM_SERVICES_DEBUG),1)
	# Enable UMA register access checking by default in internal builds, and
	# ASSERT on access failures
	SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_ACCESS_CHECK
	SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_CONFIG_ACCESS_CHECK_ASSERT

	# Enable UMA statistics support in internal builds
	SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_STATS

	# Enable UMA tracing support by default in internal builds
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_TRACING_DEBUG
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_TRACING_RW

	# Enable UMA read/write intercept function support in internal builds
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_INTERCEPT

	# Enable PCIe BAR tracing support by default in internal builds
	#SYSTEM_SERVICES_WLFLAGS += -DBCM_PCIE_BAR_FEATURE_TRACING
endif

# Direct Memory Interface (DMI) for AI-driven introspection
BCM_DMI ?= 0
ifeq ($(BCM_DMI),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_DMI

	# DMI requires memory-backed UMA windows for memory introspection
	SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_MEMORY_BACKED

	# DMI requires UMA access validation for external input safety
	SYSTEM_SERVICES_WLFLAGS += -DBCM_UMA_FEATURE_ACCESS_CHECK
endif

# ThreadX context switch notifications (FD only, ignored on NIC)
SYSTEM_SERVICES_WLFLAGS += -DBCM_ENABLE_THREAD_CHANGE_NOTIFY

# Build manifest: variable and define only (source file list is below)
BCM_BUILD_MANIFEST ?= 1
ifeq ($(BUILD_TYPE),DHD_HND)
	BCM_BUILD_MANIFEST := 0
endif
ifeq ($(BCM_BUILD_MANIFEST),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_BUILD_MANIFEST=1
endif

# Object ID support (function and symbol names for worklets, timers, interrupts, tracing)
# Automatically enabled when command handlers, statistics, or tracing are active.
BCM_OBJECT_ID ?= 0
ifeq ($(BCM_OBJECT_ID),1)
	SYSTEM_SERVICES_WLFLAGS += -DBCM_OBJECT_ID
endif

WLFLAGS += $(SYSTEM_SERVICES_WLFLAGS)

# Source files

# Infrastructure modules: FD, NIC, ROUTER_HND, DHD_HND (Veloce hnd.ko)
# For ROUTER_HND: files listed here are compiled into hnd.ko. If dhd.ko also
# needs them, dhd_router.mk must use *_dhd.c wrappers to avoid parallel build
# races on shared output .o files.
ifneq ($(filter $(BUILD_TYPE),FD NIC ROUTER_HND DHD_HND),)
	WLFILES_SRC += src/shared/bcm_globals.c
	WLFILES_SRC += src/shared/bcm_context.c
	WLFILES_SRC += src/shared/bcm_cmd.c
	WLFILES_SRC += src/shared/bcm_uma.c
	WLFILES_SRC += src/shared/bcm_uma_internal.c
	ifeq ($(BCM_BTRACE),1)
		WLFILES_SRC += src/shared/bcm_btrace.c
	endif
	ifeq ($(BCM_DMI),1)
		WLFILES_SRC += src/shared/bcm_dmi.c
	endif

	# PCIe BAR module: NIC, ROUTER_HND, DHD_HND (FD uses AXI bus, not PCIe)
	ifneq ($(filter $(BUILD_TYPE),NIC ROUTER_HND DHD_HND),)
		WLFILES_SRC += src/shared/bcm_pcie_bar.c
	endif
endif

# Build manifest source files (only when BCM_BUILD_MANIFEST=1)
# embed.c: every BM-enabled build (FD, NIC, ROUTER_HND, ROUTER_WL) for tool extraction
# bcm_build_manifest.c: full implementation only where it runs (FD, NIC, ROUTER_HND);
#   ROUTER_WL does not get it because hnd.ko has the full impl; wl.ko only needs embed bytes
ifeq ($(BCM_BUILD_MANIFEST),1)
	ifeq ($(BUILD_TYPE),ROUTER_HND)
		WLFILES_SRC += src/shared/bcm_build_manifest_embed_hnd.c
	else
		WLFILES_SRC += src/shared/bcm_build_manifest_embed.c
	endif
	ifneq ($(filter $(BUILD_TYPE),FD NIC ROUTER_HND),)
		WLFILES_SRC += src/shared/bcm_build_manifest.c
	endif
endif

# Driver-specific modules: FD, NIC, ROUTER_WL
ifneq ($(filter $(BUILD_TYPE),FD NIC ROUTER_WL),)
	WLFILES_SRC += src/shared/bcm_periodic.c
	WLFILES_SRC += src/shared/bcm_intr_mgmt.c
	WLFILES_SRC += src/shared/bcm_intr_common.c
	WLFILES_SRC += src/shared/bcm_intstats.c
	WLFILES_SRC += src/shared/bcm_scheduler_s3.c
	ifeq ($(BUILD_TYPE),FD)
		WLFILES_SRC += src/rte/src/bcm_timers_threadx.c
	else
		WLFILES_SRC += src/shared/bcm_timers_linux.c
	endif
endif

# This comment block must stay at the bottom of the file.
# No reason for tabs in this file since no recipes.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# indent-tabs-mode: nil
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
