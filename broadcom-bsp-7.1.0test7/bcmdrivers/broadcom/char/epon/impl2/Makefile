#
# Makefile for the Epon Stack driver.
#
-include $(src)/../make.epon

obj-$(CONFIG_BCM_EPON_STACK) += bcmepon.o

ifneq (,$(findstring 6858B,$(BRCM_FULL_CHIP_NAME)))
CHIP_NAME:=BCM6858B0
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"6846")
CHIP_NAME:=BCM6846A0
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"6856A0")
CHIP_NAME:=BCM6856A0
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"63158B0")
CHIP_NAME:=BCM63158
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"6813A0")
CHIP_NAME:=BCM6813A0
# 68880B0 and 6837 and 68375A0 has a bit difference of Active Queue Mananagement with 68375B0. Otheres are the same.
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"68880B0")
CHIP_NAME:=BCM68880B0
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"6837A0") 
CHIP_NAME:=BCM68880B0
else ifneq (,$(findstring 68375,$(BRCM_FULL_CHIP_NAME)))
CHIP_NAME:=BCM68880B0
else ifneq (,$(findstring 68565,$(BRCM_FULL_CHIP_NAME)))
CHIP_NAME:=BCM68880B0
else ifeq ("$(BRCM_FULL_CHIP_NAME)" ,"68850A0")
CHIP_NAME:=BCM68880B0
CHIP_NAME_XXV:=BCM68850A0
endif

ifneq ($(CHIP_NAME_XXV),)
DRIVER_FILES:=$(shell cd $(src) && find driver/$(CHIP_NAME) driver/$(CHIP_NAME_XXV) -type f -name '*.c')
else
# Define files to exclude
DRIVER_FILES_EXCLUDE := %PFBWAN10_CFG_AG.c %PFBWAN10_DBG_AG.c %PFBWAN10_IF_RX_CONFIG_AG.c %PFBWAN10_IF_RX_DEBUG_AG.c %PFBWAN10_IF_TX_CONFIG_AG.c %PFBWAN10_IF_TX_DEBUG_AG.c \
                    %PFBWAN10_IF_TX_MAC_CONFIG_AG.c %PFBWAN10_IF_TX_MAC_DEBUG_AG.c \
                    %drv_wan10_pfb_if_rx_wan10_if_rx_config_ag.c %drv_wan10_pfb_if_rx_wan10_if_rx_debug_ag.c %drv_wan10_pfb_if_tx_wan10_if_tx_config_ag.c \
                    %drv_wan10_pfb_if_tx_wan10_if_tx_debug_ag.c %drv_wan10_pfb_wan10_cfg_ag.c %drv_wan10_pfb_wan10_dbg_ag.c %drv_wan10_pfb_wan10_if_tx_mac_config_ag.c \
                    %drv_wan10_pfb_wan10_if_tx_mac_debug_ag.c
                    
DRIVER_FILES_ALL:=$(shell cd $(src) && find driver/$(CHIP_NAME) -type f -name '*.c')
DRIVER_FILES:=$(filter-out $(DRIVER_FILES_EXCLUDE), $(DRIVER_FILES_ALL))
endif

bcmepon-objs += $(patsubst %.c, %.o, $(DRIVER_FILES))

bcmepon-objs += AeDriver.o
bcmepon-objs += mac_drv_ae.o
bcmepon-objs += phy_drv_int_ae.o
bcmepon-objs += epon_ae_sfp.o
bcmepon-objs += Lif.o
bcmepon-objs += EponMac.o
ifeq ("$(CONFIG_BCM96858)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM96856)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM963158)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM96813)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM968880)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM96837)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM968375)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM968565)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM968565B0)" ,"y")
bcmepon-objs += Xif.o
endif
ifeq ("$(CONFIG_BCM968850)" ,"y")
bcmepon-objs += Xif.o
bcmepon-objs += XxvIf.o
bcmepon-objs += XxvEponMac.o
bcmepon-objs += XxvLdpc.o
endif
bcmepon-objs += ../shared/EponTypes.o
bcmepon-objs += ../shared/EponDriver.o

ifeq ("$(EPON_NORMAL_MODE)" ,"y")
    bcmepon-objs += PonManager.o
    bcmepon-objs += EponCmds.o
    bcmepon-objs += Nco.o
    # Files shared with other EPON platform
    bcmepon-objs += ../shared/OntDirector.o
    bcmepon-objs += ../shared/EponUser.o
    bcmepon-objs += ../shared/EponTimer.o
    bcmepon-objs += ../shared/PonConfigDb.o
    bcmepon-objs += ../shared/PonMgrFec.o
    bcmepon-objs += ../shared/rdpa_epon.o
    bcmepon-objs += ../shared/Stream.o
    bcmepon-objs += ../shared/Mpcp.o
    bcmepon-objs += ../shared/OntmMpcp.o
    ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68850_),)
    bcmepon-objs += ../shared/OntmN25Mpcp.o
    endif
    bcmepon-objs += ../shared/CtcStats.o
    bcmepon-objs += ../shared/CtcAlarms.o
    bcmepon-objs += ../shared/PonMgrEncrypt.o
    bcmepon-objs += ../shared/EponCtrl.o
    bcmepon-objs += ../shared/EponFrame.o
    bcmepon-objs += ../shared/Holdover.o
    bcmepon-objs += ../shared/EponStats.o
    bcmepon-objs += ../shared/OptCtrl.o
    bcmepon-objs += ../shared/OpticCmds.o
    bcmepon-objs += ../shared/OsAstMsgQ.o
    bcmepon-objs += ../shared/ProtSwitch.o
    bcmepon-objs += ../shared/EponRogueDrv.o
    bcmepon-objs += ../shared/PowerSaving.o
    bcmepon-objs += ../shared/mac_drv_epon.o
    ifeq ("$(CONFIG_EPON_CLOCK_TRANSPORT)" ,"y")
    bcmepon-objs += ../shared/ClockTransport.o
    endif
    ifneq ($(strip $(CONFIG_COMPAT)),)
    bcmepon-objs += ../shared/EponCtrlCompat.o
    endif
endif

ccflags-y += $(EXTRA_CFLAGS_BDMF)
ccflags-y += -DUSE_BDMF_SHELL
ccflags-y += -DPHYS_ADDR_64BIT

ccflags-y += -I$(src)/../shared/include
ccflags-y += -I$(src)/include
ccflags-y += -I$(src)/include/platform
ccflags-y += -I$(src)/driver/$(CHIP_NAME)/hal
ccflags-y += -I$(src)/driver/$(CHIP_NAME)/ru_gen
ifneq ($(CHIP_NAME_XXV),)
ccflags-y += -I$(src)/driver/$(CHIP_NAME_XXV)/hal
ccflags-y += -I$(src)/driver/$(CHIP_NAME_XXV)/ru_gen
endif
ccflags-y += -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/phy
ccflags-y += -I$(INC_RDPA_MW_PATH)
ccflags-y += $(INC_RDP_FLAGS)
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_gpl_ext/impl1/include/
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/rdpa_gpl/impl1/include/
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/net/enet/shared
ccflags-y += -I$(BRCMDRIVERS_DIR)/opensource/char/synce_holdover/impl1

ccflags-y += -DBDMF_DRIVER_GPL_LAYER

ccflags-y += -Werror -Wall -Wno-array-bounds -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast
ccflags-y += -DLINUX_KERNEL -DINCLUDE_LOGS -DDBA_DEBUG_STATISTICS
ifeq (,$(filter $(BRCM_CHIP),68375 68565 68565B0 68850))
    ccflags-y += -DPLL_PPM_ADJ
endif

ifeq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_6846_),)
ccflags-y += -DIDLE_PACKET_TX_SUPPORT
endif

#only support 1G.
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6846_),)
ccflags-y += -DEPON_1G_ONLY
endif

#support 10G.
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_6856_63158_6813_68880_6837_68375_68565_68850_),)
ccflags-y += -DEPON_10G_COMMON
endif

#support 10G. 32 llids for Bidirectional(0-31)
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_6856_63158_),)
ccflags-y += -DEPON_10G_BIDIRECT
endif

#support 10G. 16 llids for Bidirectional (0-15), 16 llids for Downstream only(16-31)
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6813_68880_6837_68375_68565_68850_),)
ccflags-y += -DEPON_10G_DSONLY
endif

#support 25G/50G (Nx25G-EPON per IEEE 802.3ca)
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68850_),)
ccflags-y += -DEPON_NX25G_SUPPORT
endif

#support AE autoneg ability.
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6856_),)
ccflags-y += -DAE_AN_ABILITY_SUPPORT
endif

#support allow_overlp_b2b setting
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68880_6837_68375_68565_),)
ccflags-y += -DOVERLP_B2B_SUPPORT
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_6856_),)
ccflags-y += -DEPON_10G_AE_SUPPORT
endif

-include $(TOPDIR)/Rules.make

clean:
	rm -rf `find . -name '*.[o,d]'`
	rm -rf `find ../shared/ -name '*.[o,d]'`
	rm -rf `find . -name '*~'`
	rm -rf `find ../shared/ -name '*~'`
	rm -rf `find . -name '*.ko'`
	rm -rf `find ../shared/ -name '*.ko'`
	rm -rf `find . -name '.*.cmd'`
	rm -rf `find ../shared/ -name '.*.cmd'`
	rm -rf $(MODULE_NAME).mod.c modules.order Module.symvers .tmp_versions

bcm_headers_install:
	echo EPON installing header
	$(INSTALL_HEADERS_WITH_CP) ../bcm9${BRCM_CHIP}/include/platform/EponStatId.h $(INC_BCMDRIVER_PATH)/include/

.PHONY: bcm_headers_install

