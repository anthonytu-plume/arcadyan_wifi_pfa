# Toploevel makefile to build HND router applications
#
#
#
#

default : all

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
ifneq ($(strip $(BUILD_BRCM_CPEROUTER)),)
include $(BUILD_DIR)/make.wlan
endif

export BUILD_DIR
export ALLSRCBASE= $(WIRELESS_IMPL_PATH)
export HNDAPPS_DIR = $(ALLSRCBASE)/$(HNDAPPS_BASE)
export WLCFGDIR = $(WIRELESS_DRIVER_PATH)/wl/config
export WLMAIN = main/src
export BUILD_MCAST_PROXY
export BUILD_WLAN_TESTBED_AP
export BUILD_AFC
export BUILD_BCM_BSTORM BUILD_BCM_BSTORM_LITERT

# Clean up BCM_EXTFDIMAGE_PATH to stop extfdimg-install. This avoids the dependency on hnd_dongle
unexport BCM_EXTFDIMAGE_PATH :=

# Needed by main/components/router/Makefile.fw
ifneq ($(strip $(BUILD_HND_EAP)),)
export BCA_HND_EAP=y
endif

DONE_BUILD_ALL := $(CURR_DIR)/.done_build_all

PHASE2_SEPARATE_RC=$(shell if [[ $(BCM_WLIMPL) -ne 69 &&  $(BCM_WLIMPL) -ne 83 ]]; then echo "Y"; fi ;)

ifneq ($(strip $(BCA_CPEROUTER)),)
-include $(HNDAPPS_DIR)/.config
-include $(HNDAPPS_DIR)/.config.plt
ifeq ($(CONFIG_GLIBC),y)
PLATFORM_INSTALL := $(HNDAPPS_DIR)/$(PLT)-glibc/install
else
PLATFORM_INSTALL := $(HNDAPPS_DIR)/$(PLT)/install
endif
endif
export LINUXDIR = $(KERNEL_DIR)
SUBMAKE_SETTINGS = SRCBASE=$(SRCBASE) BASEDIR=$(BASEDIR)

USR_CFLAGS += $(RDKB_CFLAGS)
USR_LDFLAGS += -L$(INSTALL_DIR)/lib -lnvram -lbcm_flashutil -lbcm_boardctl -lbcm_util -lsys_util -lgen_util -L$(TOOLCHAIN)/../lib

# DSLCPE
ifneq ($(strip $(BUILD_BRCM_UNFWLCFG)),)
ALLOWED_LIB_DIRS := /lib:/public/lib:/private/lib
LIB_RPATH = $(INSTALL_DIR)$(subst :,:$(INSTALL_DIR),$(ALLOWED_LIB_DIRS))
USR_LDFLAGS += $(BCM_RPATH_LINK_OPTION) -Wl,-rpath-link=$(LIB_RPATH)
export BUILD_BRCM_UNFWLCFG
endif
# end DSLCPE


ifneq ($(strip $(BUILD_MCAST_PROXY)),)
ifneq ($(strip $(BUILD_IPV6)),)
USR_CFLAGS += -DBCM_NBUFF_WLMCAST_IPV6
endif
endif

USR_CFLAGS += -DCHIP_$(BRCM_CHIP)
USR_CFLAGS += -DWL_DEFAULT_NUM_SSID=$(BRCM_DEFAULT_NUM_MBSS)

ifneq ($(strip $(BUILD_RDKWIFI)),)
USR_CFLAGS += -I$(BUILD_DIR)/userspace/private/libs/wlcsm/wifi_all/cmwifi/libs/wlcsm/include
USR_CFLAGS += -DWL_MAX_NUM_SSID=$(BRCM_DEFAULT_NUM_MBSS)
ifneq ($(strip $(PHASE2_SEPARATE_RC)),)
USR_CFLAGS += -DPHASE2_SEPARATE_RC
endif
RDK_GENERIC_INSTALL=$(shell grep "^.*wifi_generic_install.*:" ${WIRELESS_IMPL_PATH}/cmwifi/cmwifi.mk)
RDK_GENERIC_APPS=$(shell grep "^.*wifi_generic_apps.*:" ${WIRELESS_IMPL_PATH}/cmwifi/cmwifi.mk)
USR_CFLAGS += -DBUILD_RDKWIFI
endif

ifeq ($(strip $(BRCM_USER_SSP)),y)
USR_CFLAGS  += $(SSP_MIN_COMPILER_OPTS)
USR_LDFLAGS += $(SSP_LIBS)
endif
ifneq ($(strip $(BCA_CPEROUTER)),)
export USE_EXTERNAL_HTTPD=y
USR_CFLAGS += -DBCA_CPEROUTER  -DNO_NVRAM_GUI -DUSE_EXTERNAL_HTTPD -I$(BUILD_DIR)/userspace/private/libs/wlcsm/include
ifneq ($(strip $(BUILD_BRCM_UNFWLCFG)),)
USR_CFLAGS += -DBCA_SUPPORT_UNFWLCFG
endif
ifeq ($(strip $(BRCM_IKOS)),y)
# for IKOS APP, only need to have wl and/or dhd command,enable dhd if needed.
IKOS_WLAPPS := wlexe
#IKOS_WLAPPS += dhd
IKOS_WLAPPS_INSTALL:= $(foreach app, $(IKOS_WLAPPS),$(app)-install)
IKOS_WLAPPS_CLEAN:= $(foreach app, $(IKOS_WLAPPS),$(app)-clean)
endif

ifneq ($(strip $(BUILD_WLDATAELD)),)
ifeq ($(findstring _$(strip $(BCM_WLIMPL))_,_81_87_),)
USR_CFLAGS += -I$(BUILD_DIR)/userspace/private/apps/wlan/wbd_dataelms
USR_CFLAGS += -DWBD_DATAELMS
export BCA_CPEROUTER_WLDATAELD_LDFLAGS = -lwbddataelms
endif
endif

endif

ifeq ($(strip $(BCA_CPEROUTER_LIBNL)),y)
USR_CFLAGS += -I$(BCM_FSBUILD_DIR)/public/include/libnl3
export PKG_CONFIG_PATH := $(BCM_FSBUILD_DIR)/public/lib/pkgconfig:$(PKG_CONFIG_PATH)
endif
BSP_LIBS = wldpdlib wbd_dataelms

USR_LDFLAGS += $(BCM_LD_FLAGS)

ifneq ($(strip $(BUILD_LIBLZO)),)
HAVE_LZO := 1
endif

# Make sure we don't pass CFLAGS to submake of hndrouter
unexport CFLAGS :=
export USR_CFLAGS
export USR_LDFLAGS
export HAVE_LZO

.PHONY: all oldconfig clean

build: $(BSP_LIBS)
ifneq ($(strip $(BRCM_IKOS)),y)
	$(MAKE) -C $(HNDAPPS_DIR) all CC="$(CC)"
else
	$(MAKE) -C $(HNDAPPS_DIR) $(IKOS_WLAPPS) $(IKOS_WLAPPS_INSTALL)
endif

all: $(BSP_LIBS)
ifneq ($(strip $(BRCM_IKOS)),y)
	$(MAKE) -C $(HNDAPPS_DIR) all CC="${CC}"
	$(MAKE) -C $(HNDAPPS_DIR) install CC="${CC}"
ifneq ($(strip $(BUILD_BRCM_OPENWRT)),)
	rm -rf $(INSTALL_DIR)/webs/wlrouter
endif
else
	$(MAKE) -C $(HNDAPPS_DIR) $(IKOS_WLAPPS) $(IKOS_WLAPPS_INSTALL)
	for dir in $(wildcard $(patsubst %,$(PLATFORM_INSTALL)/%,$(IKOS_WLAPPS))) ; do \
		    (cd $${dir} && tar cpf - .) | (cd $(INSTALL_DIR) && tar xpf -) \
	done
endif
ifneq ($(strip $(RDK_GENERIC_APPS)),)
	$(MAKE) -C $(ALLSRCBASE)/cmwifi -f cmwifi.mk wifi_generic_apps BCA_CPEROUTER_RDKWIFI=1 BUILD_DIR=$(BUILD_DIR) INSTALL_DIR=$(INSTALL_DIR)  ALLSRCBASE=${ALLSRCBASE}
endif
ifneq ($(strip $(RDK_GENERIC_INSTALL)),)
	$(MAKE) -C $(ALLSRCBASE)/cmwifi -f cmwifi.mk wifi_generic_install BCA_CPEROUTER_RDKWIFI=1 BUILD_DIR=$(BUILD_DIR) INSTALL_DIR=$(INSTALL_DIR)  ALLSRCBASE=${ALLSRCBASE}
endif
	touch $(DONE_BUILD_ALL)

$(BSP_LIBS): version
	$(MAKE) -C ../wlan $@

version: oldconfig
	$(MAKE) -C $(HNDAPPS_DIR) version CC="${CC}"

oldconfig:
	$(MAKE) -C $(HNDAPPS_DIR) oldconfig CC="${CC}"

clean:
ifneq ($(strip $(BRCM_IKOS)),y)
	[ -f $(DONE_BUILD_ALL) ] && $(MAKE) -C $(HNDAPPS_DIR) clean CC="${CC}" || true
else
	[ -f $(DONE_BUILD_ALL) ] && $(MAKE) -C $(HNDAPPS_DIR) $(IKOS_WLAPPS_CLEAN) CC="${CC}" || true
endif
	rm -f $(DONE_BUILD_ALL)

ifneq ($(strip $(BUILD_RDKWIFI)),)
RDK_CFLAGS :=-DWL_MAX_NUM_SSID=$(BRCM_DEFAULT_NUM_MBSS)
export BCA_CPEROUTER_EDPD_LDFLAGS += -lwldpd $(USR_LDFLAGS) -L$(INSTALL_DIR)/usr/lib -lwlsysutil
export CMWIFI_RC_LDFLAGS += $(BCA_CPEROUTER_EDPD_LDFLAGS)
export ECBD_CFLAGS :=-DBUILD_NO_CMS -DCMWIFI -DBUILD_RDKWIFI $(WLDPD_CFLAGS)
export ECBD_LDFLAGS += $(BCA_CPEROUTER_EDPD_LDFLAGS)
endif
