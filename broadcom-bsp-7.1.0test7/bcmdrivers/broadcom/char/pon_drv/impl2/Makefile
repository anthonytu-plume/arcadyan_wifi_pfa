#
# Makefile for the BCM Pon Drv module
#

obj-$(CONFIG_BCM_PON_DRV) += bcm_pondrv.o


bcm_pondrv-objs := pon_drv.o
bcm_pondrv-objs += pon_drv_eyescope.o
bcm_pondrv-objs += serdes_debug.o
bcm_pondrv-objs += pon_drv_serdes_util.o
bcm_pondrv-objs += pon_drv_serdes_fixup.o pon_drv_synce.o
ifneq ($(findstring 68880,$(BRCM_FULL_CHIP_NAME)),)
    bcm_pondrv-objs += gen_from_vi/68880/onu_sgb_gbox_rx_fifo_ptr_wr_rd.o
	bcm_pondrv-objs += gen_from_vi/68880/onu_sgb_gbox_tx_fifo_ptr_wr_rd.o
	bcm_pondrv-objs += gen_from_vi/68880/onu_cdr_relock.o
	bcm_pondrv-objs += gen_from_vi/common/pon_drv_hw_acc.o
	ccflags-y += -DFAST_RESYNC_HANDLING -I$(src)/gen_from_vi/common
endif
ifneq ($(findstring 68375,$(BRCM_FULL_CHIP_NAME))$(findstring 68565,$(BRCM_FULL_CHIP_NAME)),)
	bcm_pondrv-objs += gen_from_vi/68565/onu_rx_tx_pol_inv.o
	bcm_pondrv-objs += gen_from_vi/common/pon_drv_hw_acc.o
	ccflags-y += -DFAST_LBEINVERT_HANDLING -I$(src)/gen_from_vi/common
endif
ccflags-y += $(INC_RDP_FLAGS) -Werror -Wfatal-errors -I$(src) -I$(BRCMDRIVERS_DIR)/opensource/phy
ccflags-y += -Wno-error=pointer-to-int-cast -Wno-error=int-to-pointer-cast
ifeq (,$(filter $(BRCM_CHIP),68375 68565 68565B0 68850))
ccflags-y += -DPLL_PPM_ADJ
endif

-include $(TOPDIR)/Rules.make

INSTALL_DONE = $(src)/.done_install
INSTALL_DST_DIR = $(INSTALL_DIR)/bin/
INSTALL_SRC = $(src)/scripts/serdesctrl

clean-files := $(notdir $(INSTALL_DONE))

$(obj)/bcm_pondrv.o: $(INSTALL_DONE)

$(INSTALL_DONE): $(INSTALL_SRC)
	$(Q)install -m 755 $^ $(INSTALL_DST_DIR)
	$(Q)touch $@

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence
%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BCMARCH).o_saved
	@echo "Using $<"
	$(Q)cp $< $@

.PHONY: clean

