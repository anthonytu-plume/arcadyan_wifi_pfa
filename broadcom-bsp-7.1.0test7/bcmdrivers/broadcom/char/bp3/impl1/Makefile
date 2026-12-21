# File: bcmdrivers/broadcom/char/bp3/impl1/Makefile
#
# Makefile for the BP3 Driver
#

obj-$(CONFIG_BCM_LICENSE) += bcm_bp3drv.o

bcm_bp3drv-objs += bp3drv.o \
	fsaux.o \
	chipid.o \
	utils.o \
	dbg.o

ifeq ("$(CONFIG_BRCM_QEMU)" ,"y")
bcm_bp3drv-objs += bp3qemu.o \
	enfqemu.o
else ifeq ("$(CONFIG_BRCM_SMC_BASED)" ,"y")
bcm_bp3drv-objs += bp3smc.o \
	enfsmc.o
else
ccflags-y += -DBP3DRV_LEGACY_MODE
bcm_bp3drv-objs += bp3.o \
	enf.o \
	crypto.o \
	keys.o
ifneq (,$(filter $(strip $(BRCM_CHIP)),4918 6775 6776))
bcm_bp3drv-objs += enfpmc.o
endif

MBEDTLS_OBJS = asn1parse.o base64.o bignum.o constant_time.o error.o md.o oid.o pem.o pk.o \
    pkparse.o pk_wrap.o platform_util.o rsa.o rsa_alt_helpers.o sha256.o

bcm_bp3drv-objs += $(addprefix mbedtls/library/, $(MBEDTLS_OBJS))
endif

ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
		-I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
		-I$(src)/mbedtls/include

ccflags-y += -Werror -Wfatal-errors

BRCM_RELEASETAG ?= "unknown"
ccflags-y += -DBRCM_RELEASETAG=\"$(BRCM_RELEASETAG)\" \
		-DBRCM_MAINTAINENCETAG=0x$(BRCM_MAINTAINENCETAG)

-include $(TOPDIR)/Rules.make

INSTALL_DONE = $(src)/.done_install

clean-files := $(notdir $(INSTALL_DONE))

$(obj)/bp3drv.o: $(INSTALL_DONE)

BP3_VARIANT_CHIPS-4918 := 4918 49438
BP3_VARIANT_CHIPS-6775 := 6775 47822 47822E
BP3_VARIANT_CHIPS-6776 := 6776 6774 6772 47822L 47822LP 47824
BP3_VARIANT_CHIPS := $(if $(BP3_VARIANT_CHIPS-$(strip $(BRCM_CHIP))),$(BP3_VARIANT_CHIPS-$(strip $(BRCM_CHIP))),$(strip $(BRCM_CHIP)))

# Turn a space-separated chip list (e.g. "6776 6774 6772 47822") into a
# comma-separated, quoted C initializer list (e.g. "6776","6774","6772","47822")
# so bp3.c's variant-family arrays are driven straight from the lists above
# instead of duplicating the chip names in C.
bp3_comma := ,
bp3_empty :=
bp3_space := $(bp3_empty) $(bp3_empty)
bp3_c_quote_list = $(subst $(bp3_space),$(bp3_comma),$(foreach w,$(1),\"$(w)\"))

ccflags-y += -DBP3_VARIANT_LIST=$(call bp3_c_quote_list,$(BP3_VARIANT_CHIPS))

$(INSTALL_DONE):
	mkdir -p $(INSTALL_DIR)/etc/licenses
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
ifneq (,$(filter $(strip $(BRCM_CHIP)),4918 6775 6776))
	# To prevent loading the Chip*Default PAK License, comment out the following line or remove the file
	@echo "Installing PAK License(s) for $(BP3_VARIANT_CHIPS) if availble..."
	$(foreach chip,$(BP3_VARIANT_CHIPS),install $(src)/$(chip)-Broadcom-PAK-License-Default.bin $(INSTALL_DIR)/etc/licenses || true;)
endif
	install $(src)/license_init.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S45bcm-c-license; ln -s ../init.d/license_init.sh S45bcm-c-license)
	@touch $@

clean:
	rm -f core *.ko *.o *.a *.s
#ifeq ($(strip $(CONFIG_BCM96888)),)
	rm -f $(MBEDTLS_OBJS)
#endif

# Makefile trick: breaking the following into two rules allows
# the "%.o : %.c" rule (defined earlier by kbuild), to take precidence

%.o : %.o_tmp
	$(Q)touch $(@D)/.$(@F).cmd
	$(Q)mv $< $@

%.o_tmp : %.$(BRCM_CHIP).o_saved
	@echo "Using $<"
	$(Q)cp $< $@
