EXE	:= qoed
Q	:= $(if $(filter 1 y,$(V)),,@)

install: conditional_build

CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ARCH			:= $(PROFILE_ARCH)
EXE_INSTALL_DIR		:= $(BCM_FSBUILD_DIR)/private/bin
HEADER_INSTALL_DIR	:= $(BCM_FSBUILD_DIR)/private/include
ALLOWED_INCLUDE_PATHS	:= -I$(CURR_DIR)/include \
			   -I$(BCM_FSBUILD_DIR)/private/include \
			   -I$(BCM_FSBUILD_DIR)/public/include \
			   -I$(BCM_FSBUILD_DIR)/public/include/libnl3 \
			   -I$(BCM_FSBUILD_DIR)/kernel/$(USER_ARCH)/include \
			   -I$(BUILD_DIR)/kernel/bcmkernel/include \
			   -I$(BUILD_DIR)/userspace/public/libs/libnl/libnl/include \
			   -I$(BUILD_DIR)/userspace/public/include \
			   -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
			   -I$(BUILD_DIR)/userspace/private/include \
			   -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
			   -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD) \
			   -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD)

WLAN_SRC = $(BUILD_DIR)/bcmdrivers/broadcom/net/wl/impl$(BCM_WLIMPL)
LLAPI_SUPPORT := $(shell grep -s -m1 "wl_ll_iovar_cmd" $(WLAN_SRC)/main/components/router/shared/wlutils.h)
ifneq ($(LLAPI_SUPPORT),)
# Old impls
ALLOWED_INCLUDE_PATHS += -I$(WLAN_SRC)/main/components/router/shared \
			 -I$(WLAN_SRC)/sys/src/include \
			 -I$(WLAN_SRC)/sys/components/wlioctl/include \
			 -I$(WLAN_SRC)/sys/components/proto/include \
			 -I$(WLAN_SRC)/sys/src/shared/bcmwifi/include
# New impls
ALLOWED_INCLUDE_PATHS += -I$(WLAN_SRC)/main/components/router/shared \
			 -I$(WLAN_SRC)/main/src/include \
			 -I$(WLAN_SRC)/main/components/wlioctl/include \
			 -I$(WLAN_SRC)/main/components/proto/include \
			 -I$(WLAN_SRC)/main/src/shared/bcmwifi/include
endif
SSL_SUPPORT := $(strip $(DO_BUILD_OPENSSL))$(strip $(COND_HAVE_OPENSSL))

ALLOWED_LIB_DIRS	:= /lib:/usr/lib:/lib/private:/lib/public
VPATH			:= $(CURR_DIR)

export ARCH CFLAGS BCM_LD_FLAGS CMS_LIB_PATH EXE_INSTALL_DIR \
	HEADER_INSTALL_DIR Q VPATH
export LLAPI_SUPPORT SSL_SUPPORT BUILD_DPI BUILD_TCAMLD BUILD_NETDUMA_CLASSIFY

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR	:= $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

ifneq ($(strip $(BUILD_QOE)),)
conditional_build:
	$(Q)mkdir -p objs
	$(Q)$(MAKE) -r -C objs -f ../Makefile install

$(EXE_INSTALL_DIR)/$(EXE): conditional_build

WEBS := $(shell find web/ -type f)

define add_install
$(1): $(2)
	@echo " INSTALL  $$@"
	$$(Q)[ -d $$(@D) ] || mkdir -p $$(@D)
	$$(Q)install -p $(3) -t $$(@D) $$^

clean_$(1):
	$$(Q)rm -f $(1)

install: $(1)
clean: clean_$(1)
endef
$(eval $(call add_install,$(FINAL_EXE_INSTALL_DIR)/$(EXE),$(EXE_INSTALL_DIR)/$(EXE),-m 755))
$(eval $(call add_install,$(INSTALL_DIR)/etc/init.d/qoed.sh,scripts/qoed.sh,-m 755))
$(foreach src,$(WEBS),\
	$(eval $(call add_install,$(addprefix $(INSTALL_DIR)/webs/qoe/,$(subst web/,,$(src))),$(src))))
$(eval $(call add_install,$(INSTALL_DIR)/etc/qoed/qos_rules.yaml,qos_rules.yaml,-m 644))

$(INSTALL_DIR)/etc/rc3.d/S91qoed: $(INSTALL_DIR)/etc/init.d/qoed.sh
	@echo " LN       $@"
	$(Q)mkdir -p $(@D)
	$(Q)rm -f $@
	$(Q)(cd $(@D); ln -s ../init.d/qoed.sh S91qoed)

install: $(INSTALL_DIR)/etc/rc3.d/S91qoed
else
conditional_build:
	@echo "Skipping $(EXE) (not configured)"
endif

clean:
	$(Q)rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	$(Q)rm -rf objs
	$(Q)rm -f $(INSTALL_DIR)/etc/rc3.d/S91qoed
	$(Q)rm -rf $(INSTALL_DIR)/webs/qoe

CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-$(Q)mkdir -p objs
	-$(Q)$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	$(Q)rm -rf objs
