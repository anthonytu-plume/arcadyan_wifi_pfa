EXE    := voice_sqm


all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif

ifneq ($(strip $(BRCM_VOICE_SUPPORT)),)
  include $(BUILD_DIR)/make.voice
  CFLAGS += $(VOICE_CFLAGS)
endif

ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/private/include/voice \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib
LIB_RPATH = $(BCM_FSBUILD_DIR)$(subst :,:$(BCM_FSBUILD_DIR),$(ALLOWED_LIB_DIRS))
BCM_LD_FLAGS += -L$(BCM_FSBUILD_DIR)/private/lib \
                -L$(BCM_FSINSTALL_DIR)/lib
# OpenWRT/prplOS puts their libraries in $(BCM_FSBUILD_DIR)/public/lib
BCM_LD_FLAGS += -L$(BCM_FSBUILD_DIR)/public/lib

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/bin

# Remove all mdm_cbk_* and bcm_*_hal libs from CMS_CORE_LIBS.  The local
# Makefile will specify which mdm_cbk and hal libs it needs.
MDM_CORE_LIBS := $(patsubst -lmdm_cbk_%,,$(CMS_CORE_LIBS))
MDM_CORE_LIBS := $(patsubst -lbcm_%_hal,,$(MDM_CORE_LIBS))

MODEL_EXT=tflite
MODEL_BASE=$(basename $(notdir $(wildcard *.$(MODEL_EXT))))
MODEL_BSTM=$(MODEL_BASE).$(MODEL_EXT).bstm

export CMS_COMMON_LIBS MDM_CORE_LIBS
export ARCH CFLAGS BCM_LD_FLAGS CMS_LIB_PATH CMS_OPTION_RPATH CMS_LIB_RPATH LIB_RPATH
export INSTALL_DIR BCM_FSINSTALL_DIR EXE_INSTALL_DIR

ifneq ($(strip $(BRCM_VOICE_SQM)),)
  # Generate bstm model for the chip
  $(MODEL_BSTM):
	$(BCM_FSBUILD_DIR)/ai_host_tools/bstorm_tflite_compiler $(MODEL_BASE).$(MODEL_EXT)

  conditional_build: $(MODEL_BSTM)
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE) $(FINAL_EXE_INSTALL_DIR)
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/voice
	cp -fp $(MODEL_BSTM) $(BCM_FSINSTALL_DIR)/etc/voice/
else

  conditional_build:
	@echo "Skipping $(EXE) (not configured)"

endif


clean:
	rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE)
	rm -rf $(BCM_FSINSTALL_DIR)/etc/voice/$(MODEL_BSTM)
	-mkdir -p objs
	-$(MAKE) -C objs -f ../Makefile clean
	rm -rf objs


CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source


# apps do not need to support multi-arch
save_binaries:
ifneq ($(wildcard objs),)
	-$(MAKE) -C objs -f ../Makefile save_binaries
endif


delete_source: save_binaries
	-$(MAKE) -f Makefile delete_source
	rm -rf objs


shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
