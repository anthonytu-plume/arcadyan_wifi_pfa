#this is included from  ccps_common.inc
#the RPi layer does not need it, because it includes ccsp_common_rpi.inc

# common flag for ccsp
CCSP_SOC_CFLAGS += "-D_XB7_PRODUCT_REQ_"

#in future we may need this for ccsp recipes of the meta-rdk-broadcom-bca-soc layer
#for now, this is all commented out from here on

# Common CFLAGS for Broadcom RDKB platforms
#needed so ccsp-gwprovapp-ethwan wont look for symbols
#startWebUIProcess,GWP_GetEthWanInterfaceName,getWanMacAddress,
# platform_hal_GetBaseMacAddress, GWP_RegisterEthWan_Callback, SME_CreateEventHandler
CFLAGS:append = " -D_PLATFORM_BCM_BROADBAND_ "
CFLAGS:append = " ${CCSP_SOC_CFLAGS} "

CFLAGS:append:aarch64 = " -D_64BIT_ARCH_SUPPORT_ "

#if this is not set, service_multinet_main.c will be compiled in and missing symbols
#setMulticastMac addIpcVlan addRadiusVlan 
CFLAGS:append = " -D_COSA_BCM_ARM_ "

#this needs to be exported into environment so gwprovapp Makefile.in
#will not link with gwprovappabs
export PLATFORM_RASPBERRYPI_ENABLED="yes"

#this was needed for breakpad to build, idkw
#included from here
# meta-rdk-broadband/recipes-ccsp/ccsp/ccsp_common.inc
#notice the comment above on ccsp_common_rpi.inc
# meta-cmf-raspberrypi/recipes-ccsp/ccsp/ccsp_common_rpi.inc
DEPENDS += "breakpad-wrapper openssl safec"
LDFLAGS:append = " -lbreakpadwrapper"
