#
# File: bcmdrivers/char/slicslac/impl1/silabs/Makefile
#
# Makefile for the PROSlic driver - this file gets included by the top level
# module Makefile.
#
# Note that all paths in here are relative to the module's top level.
#

# Includes
ccflags-y +=                                    \
   -I$(src)/silabs/                             \
   -I$(src)/silabs/devices                      \
   -I$(src)/silabs/driver                       \
   -I$(src)/silabs/driver/slic_drivers/si3217x  \
   -I$(src)/silabs/driver/slic_drivers/si3226x  \
   -I$(src)/silabs/driver/slic_drivers/si3218x  \
   -I$(src)/silabs/driver/slic_drivers/si3228x  \
   -I$(src)/silabs/driver/slic_drivers/si3219x  \
   -I$(src)/silabs/driver/slic_drivers/si3229x
   
  
ccflags-$(BRCM_VRG_SLACVENDOR_CFG_SILABS) += -DSLACVENDOR_CFG_SILABS=1

# Devices and common
slicslac-objs-$(BRCM_VRG_SLACVENDOR_CFG_SILABS) += \
   silabs/country_profiles.o         \
   silabs/slicslac_silabs.o          \
   silabs/slicslac_common_proslic.o  \
   silabs/devices/si3050.o           \
   silabs/devices/si32176.o          \
   silabs/devices/si32178.o          \
   silabs/devices/si32261.o          \
   silabs/devices/si32267.o          \
   silabs/devices/si32182.o          \
   silabs/devices/si32184.o          \
   silabs/devices/si32280.o          \
   silabs/devices/si32281.o          \
   silabs/devices/si32282.o          \
   silabs/devices/si32284.o          \
   silabs/devices/si32286.o          \
   silabs/devices/si32172.o          \
   silabs/devices/si32173.o          \
   silabs/devices/si32192.o          \
   silabs/devices/si32291.o          \
   silabs/devices/si32293.o          \
   silabs/devices/si32295.o          \
   silabs/devices/si32297.o

# API
slicslac-objs-$(BRCM_VRG_SLACVENDOR_CFG_SILABS) += \
   silabs/driver/interface_drivers/interface_driver.o                      \
   silabs/driver/proslic.o                                                 \
   silabs/driver/proslic_rtp.o                                                 \
   silabs/driver/proslic_tstin.o                                           \
   silabs/driver/proslic_tstin_limits.o                                    \
   silabs/driver/si_voice.o                                                \
   silabs/driver/si_voice_version.o                                        \
   silabs/driver/slic_drivers/si3217x/si3217x_constants.o                  \
   silabs/driver/slic_drivers/si3217x/si3217x_intf.o                       \
   silabs/driver/slic_drivers/si3217x/si3217x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3217x/si3217x_patch_B_BB_2012DEC10.o       \
   silabs/driver/slic_drivers/si3217x/si3217x_patch_B_FB_2017MAY25.o       \
   silabs/driver/slic_drivers/si3217x/si3217x_patch_C_FB_2017MAY25.o       \
   silabs/driver/slic_drivers/si3217x/si3217x_revb_intf.o                  \
   silabs/driver/slic_drivers/si3217x/si3217x_revc_intf.o                  \
   silabs/driver/slic_drivers/si3217x/vdaa.o                               \
   silabs/driver/slic_drivers/si3217x/vdaa_constants.o                     \
   silabs/driver/slic_drivers/si3226x/si3226x_constants.o                  \
   silabs/driver/slic_drivers/si3226x/si3226x_intf.o                       \
   silabs/driver/slic_drivers/si3226x/si3226x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3226x/si3226x_patch_B_FB_2010SEP22.o       \
   silabs/driver/slic_drivers/si3226x/si3226x_patch_C_FB_2017MAY26.o       \
   silabs/driver/slic_drivers/si3226x/si3226x_patch_C_TSS_2014JUN18.o      \
   silabs/driver/slic_drivers/si3226x/si3226x_patch_C_TSS_ISO_2014JUN18.o  \
   silabs/driver/slic_drivers/si3218x/si3218x_constants.o                  \
   silabs/driver/slic_drivers/si3218x/si3218x_intf.o                       \
   silabs/driver/slic_drivers/si3218x/si3218x_patch_A_2017MAY25.o          \
   silabs/driver/slic_drivers/si3218x/si3218x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3219x/si3219x_MULTI_BOM_constants.o        \
   silabs/driver/slic_drivers/si3219x/si3219x_intf.o                       \
   silabs/driver/slic_drivers/si3219x/si3219x_patch_A_2017MAY25.o          \
   silabs/driver/slic_drivers/si3219x/si3219x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3228x/si3228x_BRCM_LCCB_SR_MB_constants.o  \
   silabs/driver/slic_drivers/si3228x/si3228x_intf.o                       \
   silabs/driver/slic_drivers/si3228x/si3228x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3228x/si3228x_patch_A_2017MAY26.o          \
   silabs/driver/slic_drivers/si3229x/si3229x_BRCM_LCUB_MB_constants.o     \
   silabs/driver/slic_drivers/si3229x/si3229x_intf.o                       \
   silabs/driver/slic_drivers/si3229x/si3229x_intf_rtp.o                   \
   silabs/driver/slic_drivers/si3229x/si3229x_patch_A_2019MAR19.o

# Try including the MLT API
-include $(src)/mlt/silabs/proslic_mlt_api/Makefile

slicslac-objs += $(slicslac-objs-y)

