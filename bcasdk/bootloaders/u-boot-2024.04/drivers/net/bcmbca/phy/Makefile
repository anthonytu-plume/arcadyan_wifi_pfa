BRCM_CHIP = $(patsubst "bcm%",%,$(CONFIG_SYS_SOC))
BCMBCA_PATH = $(srctree)/drivers/net/bcmbca

DRV_OBJS :=

ccflags-y += -I$(BCMBCA_PATH)/phy
ccflags-y += -I$(BCMBCA_PATH)/lport
ccflags-y += -I$(BCMBCA_PATH)/lport/ag
ccflags-y += -I$(BCMBCA_PATH)/xrdp
ccflags-y += -I$(srctree)/include/dt-bindings/leds

ifdef CONFIG_BCMBCA_PMC
ccflags-y += -I$(srctree)/arch/$(ARCH)/mach-bcmbca/pmc
endif

ccflags-y += -DCONFIG_BCM9$(BRCM_CHIP) -D_BYTE_ORDER_LITTLE_ENDIAN_

# XPORT
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6813_4918_6776_6775_68880_6837_68375_68565_68565B0_),)
ifeq ($(strip $(BRCM_CHIP)),6813)
    XPORT_CHIP=6813A0
endif
ifeq ($(strip $(BRCM_CHIP)),4918)
    XPORT_CHIP=4918A0
endif
ifeq ($(strip $(BRCM_CHIP)),6776)
    XPORT_CHIP=6776A0
endif
ifeq ($(strip $(BRCM_CHIP)),6775)
    XPORT_CHIP=6776A0
endif
ifeq ($(strip $(BRCM_CHIP)),6888)
    XPORT_CHIP=6888A0
endif
ifeq ($(strip $(BRCM_CHIP)),68880)
    XPORT_CHIP=6888A0
endif
ifeq ($(strip $(BRCM_CHIP)),6837)
    XPORT_CHIP=6837A0
endif
ifeq ($(strip $(BRCM_CHIP)),68375)
    XPORT_CHIP=68375A0
endif
ifeq ($(strip $(BRCM_CHIP)),68565B0)
    XPORT_CHIP=68375A0
endif
ifeq ($(strip $(BRCM_CHIP)),68565)
    XPORT_CHIP=68375A0
endif
ifeq ($(strip $(BRCM_CHIP)),4918)
    XPORT_CHIP=4918A0
endif
    DRV_OBJS += ../xport/xport_drv.o
    DRV_OBJS += ../xport/xport_stats.o
    DRV_OBJS += $(patsubst %.c, ../%.o, $(shell cd $(BCMBCA_PATH) && find xport/ag/$(XPORT_CHIP) -type f -name '*.c'))
    ccflags-y += -I$(BCMBCA_PATH)/xport -I$(BCMBCA_PATH)/xport/ag/$(XPORT_CHIP)
endif

# Merlin28 mptwo
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_),)
    ccflags-y += -DEXCLUDE_STD_HEADERS -DUINT16_MAX=0xFFFF
    ccflags-y += -include linux/kernel.h -include linux/types.h -include linux/string.h
    ccflags-y += -I$(BCMBCA_PATH)/phy/merlin_mptwo/include
    ccflags-y += -I$(BCMBCA_PATH)/phy/merlin_mptwo/src
    DRV_OBJS += merlin_mptwo/serdes_wrapper.o
endif

# Merlin16 shortfin
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68880_6837_63146_6813_6765_6766_6764_4918_6775_6776_),)
    ccflags-y += -DEXCLUDE_STD_HEADERS -DUINT16_MAX=0xFFFF
    ccflags-y += -include linux/kernel.h -include linux/types.h -include linux/string.h -include vsprintf.h
    ccflags-y += -I$(BCMBCA_PATH)/phy/merlin_shortfin/include
    DRV_OBJS += $(patsubst %.c, %.o, $(shell cd $(BCMBCA_PATH)/phy && find merlin_shortfin -type f -name '*.c'))
endif

# Merlin16 shasta
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68880_6837_),)
    ccflags-y += -DEXCLUDE_STD_HEADERS -DUINT16_MAX=0xFFFF
    ccflags-y += -include linux/kernel.h -include linux/types.h -include linux/string.h -include vsprintf.h
    ccflags-y += -I$(BCMBCA_PATH)/phy/merlin_shasta/include
    DRV_OBJS += $(patsubst %.c, %.o, $(shell cd $(BCMBCA_PATH)/phy && find merlin_shasta -type f -name '*.c'))
endif

# Merlin8 phy1
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68375_68565__68565B0_4918_6775_6776_),)
    ccflags-y += -DEXCLUDE_STD_HEADERS -DUINT16_MAX=0xFFFF
    ccflags-y += -include linux/kernel.h -include linux/types.h -include linux/string.h -include vsprintf.h -include stdlib.h
    ccflags-y += -I$(BCMBCA_PATH)/phy/merlin8_phy1/include
    DRV_OBJS += $(patsubst %.c, %.o, $(shell cd $(BCMBCA_PATH)/phy && find merlin8_phy1 -type f -name '*.c'))
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_6858_6846_6856_68880_6837_68375_68565_68565B0_63146_6813_4918_6765_6766_6764_6776_6775_),)
    DRV_OBJS += mac_drv.o
    DRV_OBJS += bus_drv.o
    DRV_OBJS += phy_drv.o
    DRV_OBJS += phy_drv_mii.o
    DRV_OBJS += phy_drv_brcm.o
    DRV_OBJS += dt_access.o
    DRV_OBJS += dt_parsing.o
ifeq ($(strip ${BRCM_CHIP}),6858)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_lport.o
    DRV_OBJS += phy_drv_egphy.o
    DRV_OBJS += phy_drv_ext1.o
    DRV_OBJS += phy_drv_ext2.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += phy_drv_mptwo.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DMAC_LPORT
    ccflags-y += -DPHY_EGPHY -DPHY_EXT1 -DPHY_EXT2 -DPHY_EXT3 -DPHY_MPTWO
    ccflags-y += -DSERDES_MODULE_DETECT
endif
ifeq ($(strip ${BRCM_CHIP}),6846)
    DRV_OBJS += unimac_drv_impl1.o
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_unimac.o
    DRV_OBJS += phy_drv_egphy.o
    DRV_OBJS += phy_drv_ext1.o
    DRV_OBJS += brcm_rgmii.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DBRCM_RGMII
    ccflags-y += -DMAC_UNIMAC
    ccflags-y += -DPHY_EGPHY -DPHY_EXT1
endif
ifeq ($(strip ${BRCM_CHIP}),6856)
    DRV_OBJS += unimac_drv_impl1.o
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_unimac.o
    DRV_OBJS += phy_drv_egphy.o
    DRV_OBJS += phy_drv_sgmii_plus2.o
    DRV_OBJS += phy_drv_ext1.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += brcm_rgmii.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DBRCM_RGMII
    ccflags-y += -DMAC_UNIMAC
    ccflags-y += -DPHY_EGPHY -DPHY_SGMII -DPHY_EXT1 -DPHY_EXT3
endif
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68880_6837_),)
    DRV_OBJS += unimac_drv_impl2.o
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_unimac.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += phy_drv_egphy.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += phy_drv_shortfin.o
    DRV_OBJS += phy_drv_shasta.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DMAC_UNIMAC -DBRCM_64B_UMAC_MIB -DMAC_XPORT
    ccflags-y += -DPHY_EGPHY -DPHY_SHORTFIN -DPHY_SHASTA -DPHY_EXT3
    ccflags-y += -DSERDES_MODULE_DETECT
    ccflags-y += -DEPHY_LED
endif
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68375_68565_68565B0_),)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += phy_drv_merlin8_phy1.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += phy_drv_sfp.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DMAC_XPORT
    ccflags-y += -DPHY_EXT3 -DPHY_MERLIN8_PHY1 -DPHY_SFP
    ccflags-y += -DSERDES_LINK_POWER_DOWN
    ccflags-y += -DEPHY_LED
endif
ifeq ($(strip ${BRCM_CHIP}),4908)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_sf2.o
    DRV_OBJS += bus_drv_sf2.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += brcm_rgmii.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_138class_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DBRCM_RGMII -DPHY_EXT3 -DPHY_138CLASS_SERDES -DDSL_DEVICES
    ccflags-y += -DMAC_SF2
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DEPHY_LED
endif
ifeq ($(strip ${BRCM_CHIP}),63146)
    DRV_OBJS += unimac_drv_impl2.o
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += mac_drv_unimac.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += brcm_rgmii.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DBRCM_RGMII -DDSL_DEVICES
    ccflags-y += -DMAC_UNIMAC -DBRCM_64B_UMAC_MIB
    ccflags-y += -DPHY_DSL_GPHY -DEPHY_LED
ifdef CONFIG_BCMBCA_SERDES
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DPHY_EXT3
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
endif
endif
ifeq ($(strip ${BRCM_CHIP}),6813)
    DRV_OBJS += unimac_drv_impl2.o
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += mac_drv_unimac.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DDSL_DEVICES
    ccflags-y += -DMAC_UNIMAC -DBRCM_64B_UMAC_MIB -DMAC_XPORT
    ccflags-y += -DPHY_DSL_GPHY -DEPHY_LED -DXPHY_LED_FIXUP
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
ifdef CONFIG_BCMBCA_SERDES
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DPHY_EXT3
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
endif
endif
ifeq ($(strip ${BRCM_CHIP}),4918)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DDSL_DEVICES
    ccflags-y += -DMAC_XPORT
    ccflags-y += -DPHY_M2M -DEPHY_LED
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
ifdef CONFIG_BCMBCA_SERDES
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DPHY_EXT3 -DPHY_SHARED_REF_CLK
    ccflags-y := -I$(BCMBCA_PATH)/phy/merlin8_phy1/include $(ccflags-y) # Set merlin8 include on the top over merlin16 shared for PCS
endif
endif
ifeq ($(strip ${BRCM_CHIP}),6765)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_sf2.o
    DRV_OBJS += bus_drv_sf2.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_dsl_phy.o
    ccflags-y += -DDSL_DEVICES
    ccflags-y += -DMAC_SF2_DUAL -DRESCAL_BY_XPHY -DPHY_SHARED_REF_CLK
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DPHY_EXT3 -DEPHY_LED -DXPHY_LED_FIXUP
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
endif
ifeq ($(strip ${BRCM_CHIP}),6766)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_sf2.o
    DRV_OBJS += bus_drv_sf2.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_dsl_phy.o
    ccflags-y += -DDSL_DEVICES
    ccflags-y += -DMAC_SF2_DUAL -DPHY_SHARED_REF_CLK
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DPHY_EXT3 -DEPHY_LED
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
endif
ifeq ($(strip ${BRCM_CHIP}),6764)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_sf2.o
    DRV_OBJS += bus_drv_sf2.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_dsl_phy.o
    ccflags-y += -DDSL_DEVICES
    ccflags-y += -DMAC_SF2_DUAL -DPHY_SHARED_REF_CLK
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DPHY_EXT3 -DEPHY_LED
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
endif
ifeq ($(strip ${BRCM_CHIP}),6776)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DDSL_DEVICES -DCROSSBOW2_DEVICE
    ccflags-y += -DMAC_XPORT -DMAC_SF2_EXTERNAL
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DEPHY_LED
    ccflags-y += -DXPORT_WRAP32
ifdef CONFIG_BCMBCA_SERDES
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += aeabi_uldivmod.o
    ccflags-y += -DPHY_EXT3 -DPHY_SHARED_REF_CLK
    ccflags-y := -I$(BCMBCA_PATH)/phy/merlin8_phy1/include $(ccflags-y) # Set merlin8 include on the top over merlin16 shared for PCS
endif
endif
ifeq ($(strip ${BRCM_CHIP}),6775)
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += eth_phy_top.o
    DRV_OBJS += mac_drv_xport.o
    DRV_OBJS += mac_drv_sf2.o
    DRV_OBJS += phy_drv_dsl_phy.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DDSL_DEVICES -DCROSSBOW2_DEVICE
    ccflags-y += -DMAC_XPORT -DMAC_SF2_EXTERNAL
    ccflags-y += -DPHY_DSL_GPHY -DPHY_M2M -DEPHY_LED
ifdef CONFIG_BCMBCA_SERDES
    ccflags-y += -DPHY_146CLASS_SERDES -I$(BCMBCA_PATH)/phy/Serdes146Class -DEXCLUDE_STD_HEADERS
    DRV_OBJS += serdes_access.o
    DRV_OBJS += Serdes146Class/merlin16_shortfin_config.o
    DRV_OBJS += phy_drv_146class_serdes.o
    DRV_OBJS += phy_drv_dsl_serdes.o
    DRV_OBJS += phy_drv_dsl_848xx.o
    DRV_OBJS += phy_drv_ext3.o
    ccflags-y += -DPHY_EXT3 -DPHY_SHARED_REF_CLK
    ccflags-y := -I$(BCMBCA_PATH)/phy/merlin8_phy1/include $(ccflags-y) # Set merlin8 include on the top over merlin16 shared for PCS
endif
endif
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_63158_4908_),)
    DRV_OBJS += ephy_led_init.o
    DRV_OBJS += dt_access.o
endif
ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_63138_63148_),)
    DRV_OBJS += ephy_led_init_impl2.o
    DRV_OBJS += dt_access.o
endif

ifneq ($(findstring _$(strip $(BRCM_CHIP))_,_68850_),)
    DRV_OBJS += port_macro/
    DRV_OBJS += mdio_drv_common.o
    DRV_OBJS += mdio_drv_v1.o
    DRV_OBJS += bus_drv_mdio_v1.o
    DRV_OBJS += bus_drv.o
    DRV_OBJS += mac_drv.o
    DRV_OBJS += phy_drv.o
    DRV_OBJS += dt_access.o
    DRV_OBJS += dt_parsing.o
    DRV_OBJS += mac_drv_pm10.o
    DRV_OBJS += mac_drv_pm50.o
    DRV_OBJS += phy_drv_pm10.o
    DRV_OBJS += phy_drv_pm50.o
    DRV_OBJS += phy_drv_ext3.o
    DRV_OBJS += phy_drv_sfp.o
    DRV_OBJS += ephy_led_init.o
    ccflags-y += -DBUS_MDIO_V1
    ccflags-y += -DMAC_PM10 -DMAC_PM50
    ccflags-y += -DPHY_PM10 -DPHY_PM50
    ccflags-y += -DPHY_EXT3
    ccflags-y += -DPHY_SFP
    ccflags-y += -DEPHY_LED
endif

ifneq ("$(CONFIG_BCM_SELECTIVE_PHYS)", "y")
    ccflags-y += -DCONFIG_BCM_PHY_MAKO_A0
    ccflags-y += -DCONFIG_BCM_PHY_ORCA_A0
    ccflags-y += -DCONFIG_BCM_PHY_ORCA_B0
    ccflags-y += -DCONFIG_BCM_PHY_BLACKFIN_A0
    ccflags-y += -DCONFIG_BCM_PHY_BLACKFIN_B0
    ccflags-y += -DCONFIG_BCM_PHY_SHORTFIN_B0
    ccflags-y += -DCONFIG_BCM_PHY_LONGFIN_A0
    ccflags-y += -DCONFIG_BCM_PHY_LONGFIN_B0
    ccflags-y += -DCONFIG_BCM_PHY_KAUAI_A0
    ccflags-y += -DCONFIG_BCM_PHY_LANAI_A0
    ccflags-y += -DCONFIG_BCM_PHY_NIIHAU_A0
    ccflags-y += -DCONFIG_BCM_PHY_XPHY_16
    ccflags-y += -DCONFIG_BCM_PHY_XPHY_8
endif



obj-y += $(DRV_OBJS)

