#
# File: bcmdrivers/char/slicslac/impl1/zarlink/Makefile
#
# Makefile for the Zarlink driver - this file gets included by the top level
# module Makefile.
#
# Note that all paths in here are relative to the module's top level.
#

# Includes
ccflags-y +=                            \
   -I$(src)/zarlink/                    \
   -I$(src)/zarlink/driver/includes     \
   -I$(src)/zarlink/driver/arch/bcm63xx \
   -I$(src)/zarlink/driver/vp880_api    \
   -I$(src)/zarlink/driver/vp886_api    \
   -I$(src)/zarlink/driver/vp890_api    \
   -I$(src)/zarlink/driver/vp_kernel    \
   -I$(src)/zarlink/driver/profiles

ccflags-$(BRCM_VRG_SLACVENDOR_CFG_ZARLINK) +=  -DSLACVENDOR_CFG_ZARLINK=1

# Devices and common code
slicslac-objs-$(BRCM_VRG_SLACVENDOR_CFG_ZARLINK) += \
   zarlink/country_profiles.o \
   zarlink/slicslac_zarlink.o \
   zarlink/devices/le88004.o  \
   zarlink/devices/le88264.o  \
   zarlink/devices/le88266.o  \
   zarlink/devices/le88276.o  \
   zarlink/devices/le88506.o  \
   zarlink/devices/le88536.o  \
   zarlink/devices/le88601.o  \
   zarlink/devices/le88701.o  \
   zarlink/devices/le88702.o  \
   zarlink/devices/le88801.o  \
   zarlink/devices/le89010.o  \
   zarlink/devices/le89116.o  \
   zarlink/devices/le89136.o  \
   zarlink/devices/le89316.o  \
   zarlink/devices/le89336.o  \
   zarlink/devices/le9641.o   \
   zarlink/devices/le9642.o   \
   zarlink/devices/le9652.o   \
   zarlink/devices/le9643.o   \
   zarlink/devices/le9653.o   \
   zarlink/devices/le9661.o   \
   zarlink/devices/le9662.o   \
   zarlink/devices/le9672.o   \
   zarlink/devices/le9622.o   \
   zarlink/devices/le9632.o

# API
slicslac-objs-$(BRCM_VRG_SLACVENDOR_CFG_ZARLINK) +=     \
   zarlink/driver/arch/bcm63xx/sys_service.o            \
   zarlink/driver/arch/bcm63xx/vp_hal.o                 \
   zarlink/driver/common/vp_api_common.o                \
   zarlink/driver/common/vp_api_config.o                \
   zarlink/driver/common/vp_api_control.o               \
   zarlink/driver/common/vp_api_init.o                  \
   zarlink/driver/common/vp_api_query.o                 \
   zarlink/driver/common/vp_api_test.o                  \
   zarlink/driver/common/vp_debug.o                     \
   zarlink/driver/common/vp_dtmf_detect.o               \
   zarlink/driver/common/vp_pulse_decode.o              \
   zarlink/driver/common/vp_timer_queue.o               \
   zarlink/driver/profiles/vp_profile.o                 \
   zarlink/driver/vp880_api/vp880_abs_calibration.o     \
   zarlink/driver/vp880_api/vp880_calibration_common.o  \
   zarlink/driver/vp880_api/vp880_control_common.o      \
   zarlink/driver/vp880_api/vp880_fxo_control.o         \
   zarlink/driver/vp880_api/vp880_fxs_control.o         \
   zarlink/driver/vp880_api/vp880_init.o                \
   zarlink/driver/vp880_api/vp880_linestate_control.o   \
   zarlink/driver/vp880_api/vp880_lp_control.o          \
   zarlink/driver/vp880_api/vp880_query.o               \
   zarlink/driver/vp880_api/vp880_tracker_calibration.o \
   zarlink/driver/vp886_api/vp886_adaptive_ringing.o    \
   zarlink/driver/vp886_api/vp886_calibration_common.o  \
   zarlink/driver/vp886_api/vp886_common.o              \
   zarlink/driver/vp886_api/vp886_control.o             \
   zarlink/driver/vp886_api/vp886_events.o              \
   zarlink/driver/vp886_api/vp886_init.o                \
   zarlink/driver/vp886_api/vp886_query.o               \
   zarlink/driver/vp886_api/vp886_slac.o                \
   zarlink/driver/vp886_api/vp886_timers.o              \
   zarlink/driver/vp890_api/vp890_apiCal.o              \
   zarlink/driver/vp890_api/vp890_common.o              \
   zarlink/driver/vp890_api/vp890_config.o              \
   zarlink/driver/vp890_api/vp890_control.o             \
   zarlink/driver/vp890_api/vp890_fxo_control.o         \
   zarlink/driver/vp890_api/vp890_fxs_control.o         \
   zarlink/driver/vp890_api/vp890_init.o                \
   zarlink/driver/vp890_api/vp890_lp_control.o          \
   zarlink/driver/vp890_api/vp890_query.o

# Try including VeriVoice
-include $(src)/mlt/zarlink/verivoice/Makefile

slicslac-objs += $(slicslac-objs-y)
