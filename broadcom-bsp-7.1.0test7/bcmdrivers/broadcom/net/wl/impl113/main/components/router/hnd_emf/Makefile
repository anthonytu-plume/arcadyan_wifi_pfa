#
# Makefile for the Broadcom EMF Layer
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
# Choose BASE_DIR based on where router resides - src or components
ifeq ($(strip $(USE_WLAN_SHARED)), 1)
ifneq ($(strip $(WLAN_SHARED_DIR)),)
-include $(WLAN_SHARED_DIR)/wifi_cfg_common.mk
endif
endif

EMF_BASE_DIR := $(firstword $(wildcard \
  ../../../../components/router/emf	\
  ../../../../src/router/emf))
EMFDIR     := ../emf
EMFSRCDIR  := $(EMFDIR)/emf
EMFCSRCDIR := ../../../../main/components/emf/emf

SRCBASE_OFFSET := ../../../../main/src
EMFFILES_SRC   := $(SRCBASE_OFFSET)/shared
SRCBASE        := $(src)/$(SRCBASE_OFFSET)
COMPONENTSBASE_OFFSET := ../../../components
COMPONENTSBASE := $(src)/$(COMPONENTSBASE_OFFSET)
SRCBASE_ROUTER := $(COMPONENTSBASE)/router

REBUILD_EMF_MODULE=$(shell if [ -d "$(src)/$(EMFSRCDIR)" -a "$(REUSE_PREBUILT_EMF)" != "1" ]; then echo 1; else echo 0; fi)

ifeq ($(REBUILD_EMF_MODULE),1)

EMF_OBJS := $(EMFCSRCDIR)/emfc.o        $(EMFSRCDIR)/emf_linux.o

ifeq ($(BUILD_NBUFF_WLMCAST_IPV6),y)
EMF_OBJS += $(EMFCSRCDIR)/emfc_ipv6.o
endif

ifneq ($(CMWIFI_WMF_IPV6),)
ccflags-y += -DCMWIFI_WMF_IPV6
EMF_OBJS += $(EMFCSRCDIR)/emfc_ipv6.o
endif

# Search for sources under src/router/emf/emf
ifneq ($(wildcard $(src)/$(EMFSRCDIR)),)
    ccflags-y += -I$(SRCBASE_ROUTER)/emf/emf  -I$(SRCBASE_ROUTER)/emf/igs
    ccflags-y += -I$(SRCBASE_ROUTER)/bcmdrv/include -I$(SRCBASE_ROUTER)/bcmdrv/include/emf/igs
    ccflags-y += -I$(SRCBASE_ROUTER)/bcmdrv/include/emf/emf
    ccflags-y += -I$(SRCBASE)/include         -I$(COMPONENTSBASE)/proto/include
    # BCA build identifier
    ccflags-y += -DBCMDRIVER -DBCA_HNDROUTER
    emf-objs := $(EMF_OBJS)
endif

-include $(SRCBASE_ROUTER)/hnd/Makefile.shared

obj-$(CONFIG_BCM_WLAN) := emf.o

else # EMFSRCDIR doesn't exist
    # Otherwise, assume prebuilt object module(s) in src/emf/linux directory
    prebuilt := emf.o
    emf-objs := $(SRCBASE_OFFSET)/emf/linux/prebuilt/$(prebuilt)
    obj-$(CONFIG_BCM_WLAN) := emf.o
endif

clean-files += $(EMFCSRCDIR)/*.o $(EMFSRCDIR)/*.o $(EMFCSRCDIR)/.*.o.cmd $(EMFSRCDIR)/.*.o.cmd

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
