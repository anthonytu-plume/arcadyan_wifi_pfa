EXE	:= qoectl
EXEALT	:= qoe
Q	:= $(if $(filter 1 y,$(V)),,@)

install: conditional_build

CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

ARCH			:= $(PROFILE_ARCH)
EXE_INSTALL_DIR		:= $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS	:= -I$(CURR_DIR)/include \
			   -I$(BCM_FSBUILD_DIR)/public/include \
			   -I$(BCM_FSBUILD_DIR)/private/include \
			   -I$(BCM_FSBUILD_DIR)/kernel/$(USER_ARCH)/include \
			   -I$(BUILD_DIR)/kernel/bcmkernel/include \
			   -I$(BUILD_DIR)/userspace/public/include \
			   -I$(BUILD_DIR)/userspace/public/include/$(OALDIR) \
			   -I$(BUILD_DIR)/userspace/private/include \
			   -I$(BUILD_DIR)/userspace/private/include/$(OALDIR) \
			   -I$(INC_BRCMDRIVER_PRIV_PATH)/$(BRCM_BOARD) \
			   -I$(INC_BRCMDRIVER_PUB_PATH)/$(BRCM_BOARD)
ALLOWED_LIB_DIRS	:= /lib:/usr/lib:/lib/private:/lib/public
VPATH			:= $(CURR_DIR)

export ARCH CFLAGS BCM_LD_FLAGS CMS_LIB_PATH EXE_INSTALL_DIR Q VPATH

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR	:= $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)

ifneq ($(strip $(BUILD_QOE)),)
conditional_build:
	$(Q)mkdir -p objs
	$(Q)$(MAKE) -r -C objs -f ../Makefile install

$(EXE_INSTALL_DIR)/$(EXE): conditional_build

$(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXE): $(EXE_INSTALL_DIR)/$(EXE)
	@echo " INSTALL  $@"
	$(Q)[ -d $(@D) ] || mkdir -p $(@D)
	$(Q)install -p -m 755 -t $(@D) $^
	$(Q)(cd $(@D); ln -sf $(EXE) $(EXEALT))

clean_$(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXE):
	$(Q)rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXE)
	$(Q)rm -f $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXEALT)

install: $(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXE)
clean: clean_$(INSTALL_DIR)/bin$(BCM_INSTALL_SUFFIX_DIR)/$(EXE)
else
conditional_build:
	@echo "Skipping $(EXE) (not configured)"
endif

clean:
	$(Q)rm -rf objs

CONSUMER_RELEASE_BINARYONLY_PREPARE: binaryonly_prepare

binaryonly_prepare:
	-$(Q)mkdir -p objs
	-$(Q)$(MAKE) -C objs -f ../Makefile binaryonly_prepare
	$(Q)rm -rf objs
