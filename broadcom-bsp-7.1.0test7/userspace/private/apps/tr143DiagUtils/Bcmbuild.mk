EXE_DOWNLOADDIAG=tr143DownloadDiag
EXE_UPLOADDIAG=tr143UploadDiag
EXE_UDPECHO=tr143EchoCfgServer
EXE_UDPECHOCLIENT=tr143EchoCfgClient
EXE_SERVERSELECTION=tr143ServerSelection
EID_FILE = eid_tr143_diag.txt

all install: conditional_build


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif


ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin
ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BUILD_DIR)/userspace/private/include

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib:/public/lib64:/public/lib32

export ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export EXEALT INSTALL_DIR EXE_INSTALL_DIR


export CMS_COMMON_LIBS CMS_CORE_LIBS BUILD_SPDTEST SSP_TYP_LIBS SSP_TYP_COMPILER_OPTS


# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin


# Do we build tr69 component even if we don't build the Broadcom tr69c app?
# The Device.ManagementServer should always be available in the system.
ifneq ($(strip $(BUILD_BRCM_CMS))$(strip $(BUILD_BRCM_BDK)),)
ifneq ($(strip $(BUILD_TR69_TR143)),)
COND_BUILD_TR143_UTILS := 1
endif
endif

ifneq ($(strip $(COND_BUILD_TR143_UTILS)),)

conditional_build: generic_eid_file_install
	mkdir -p objs
	$(MAKE) -C objs -f ../Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE_DOWNLOADDIAG) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE_UPLOADDIAG) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE_UDPECHO) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE_UDPECHOCLIENT) $(FINAL_EXE_INSTALL_DIR)
	cp -p $(EXE_INSTALL_DIR)/$(EXE_SERVERSELECTION) $(FINAL_EXE_INSTALL_DIR)

else

conditional_build:
	@echo "Skipping $(EXE_DOWNLOADDIAG) $(EXE_UPLOADDIAG) $(EXE_UDPECHO) $(EXE_UDPECHOCLIENT) $(EXE_SERVERSELECTION) (not configured)"

endif


clean: generic_eid_file_clean
	 rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE_DOWNLOADDIAG)
	 rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE_UPLOADDIAG) 
	 rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE_UDPECHO) 
	 rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE_UDPECHOCLIENT)
	 rm -f $(FINAL_EXE_INSTALL_DIR)/$(EXE_SERVERSELECTION)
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
