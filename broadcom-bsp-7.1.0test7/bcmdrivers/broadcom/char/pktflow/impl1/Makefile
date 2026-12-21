# File: bcmdrivers/char/fcache/bcm963xx/Makefile
#
# Makefile for the BCM63xx Flow Forwarding Cache module
#
BCMARCH=$(subst ",,$(CONFIG_BCM_CPU_ARCH_NAME))
# " #(matching quote so some editors don't complain)

ccflags-y += ${DSL_XTM_SAR_TX_RX_IUDMA_631XX_DEFINES}

# heatmap: Add bcm_asan hooks for desired files
ifneq ($(strip $(CONFIG_BCM_HEATMAP_BLOG)),)
    CFLAGS_fcachedrv.o  += $(HEATMAP_CFLAGS)
    CFLAGS_fcachehw.o   += $(HEATMAP_CFLAGS)
    CFLAGS_fcache.o     += $(HEATMAP_CFLAGS)
    CFLAGS_pathstats.o  += $(HEATMAP_CFLAGS)
    CFLAGS_flwstats.o   += $(HEATMAP_CFLAGS)
endif # CONFIG_BCM_HEATMAP_BLOG

ifneq ($(strip $(CONFIG_BCM_HEATMAP_FLOW)),)
    CFLAGS_fcache.o     += $(HEATMAP_CFLAGS)
    CFLAGS_pathstats.o  += $(HEATMAP_CFLAGS)
    CFLAGS_fcache_fpe.o += $(HEATMAP_CFLAGS)
endif # CONFIG_BCM_HEATMAP_BLOG

ifneq ($(CONFIG_BCM_WLAN),)
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/$(LN_NAME)/wl/wlcsm_ext/include
ccflags-y += -I$(BRCMDRIVERS_DIR)/broadcom/net/wl/$(LN_NAME)/main/src/wl/wlcsm_ext/include
endif

ifneq ($(CONFIG_BCM_TC),)
ccflags-y += -DFCACHE_TC_INGRESS_CONFIG
endif

pktflow-objs   := fcache.o fcachedrv.o flwstats.o pathstats.o

ifeq  ($(strip $(CONFIG_BCM_FHW)),y)
pktflow-objs   += fcachehw.o
endif

obj-$(CONFIG_BCM_PKTFLOW) += pktflow.o

ccflags-y += -I. -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) $()
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared -I$(INC_BCMLIBS_PATH)

ifneq ($(strip $(CONFIG_BCM_RDPA)),)
ccflags-y += $(INC_RDP_FLAGS)
endif
ccflags-y += -Werror -Wfatal-errors

ifeq  ($(strip $(BRCM_DRIVER_PKTFLOW_DEBUG)),y)
ccflags-y += -DPKTDBG
endif

# -include $(TOPDIR)/Rules.make

clean:
	rm -f core *.o *.a *.s

INSTALL_DONE = $(src)/.done_install
INSTALL_DST_DIR = $(INSTALL_DIR)/bin/
INSTALL_SRC = $(src)/scripts/FcStats.sh

clean-files := $(notdir $(INSTALL_DONE))

$(obj)/pktflow.o: $(INSTALL_DONE)

$(INSTALL_DONE): $(INSTALL_SRC)
	$(Q)install -m 755 $^ $(INSTALL_DST_DIR)
	$(Q)touch $@

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BRCM_CHIP).o_saved
	@echo "Using $<"
	$(Q)cp $< $@


