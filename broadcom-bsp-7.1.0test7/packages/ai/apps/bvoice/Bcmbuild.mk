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

ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin

ALLOWED_INCLUDE_PATHS := -I. \
                         -I$(BCM_FSBUILD_DIR)/public/include \
                         -I$(BCM_FSBUILD_DIR)/private/include \
                         -I$(BCM_FSBUILD_DIR)/bcmdrivers/include

ifneq ($(strip $(BUILD_BVOICE_SERVER)),)
ALLOWED_INCLUDE_PATHS += -I$(BCM_FSBUILD_DIR)/public/include/cjson
endif

ALLOWED_LIB_DIRS := /lib:/private/lib:/public/lib:
LIB_RPATH = $(BCM_FSINSTALL_DIR)$(subst :,:$(BCM_FSINSTALL_DIR),$(ALLOWED_LIB_DIRS))
BCM_LD_FLAGS     += -L$(BCM_FSBUILD_DIR)/public/lib/tensorflow \
                    -L$(BCM_FSBUILD_DIR)/private/lib \
                    -L$(INSTALL_DIR)/lib

FINAL_EXE_INSTALL_DIR := $(INSTALL_DIR)/bin
BUILD_BVOICE_DIR      := bvoice
RELEASE_FILE          ?= $(wildcard bvoice_pon*.tgz)

export ARCH CFLAGS BCM_LD_FLAGS LIB_RPATH
export INSTALL_DIR EXE_INSTALL_DIR
export BUILD_BVOICE_SERVER BUILD_BVOICE_DIR RELEASE_FILE

ifneq ($(strip $(BUILD_BVOICE_SUPPORT)),)
ifneq ($(strip $(USER_ARCH)),aarch64)
$(error BVoice is only supported on aarch64 user-space!)
endif
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
ifneq ($(strip $(BUILD_BVOICE_SERVER)),)
	cp -p $(EXE_INSTALL_DIR)/bvoice_server $(FINAL_EXE_INSTALL_DIR)
	mkdir -p $(INSTALL_DIR)/etc/init.d
	mkdir -p $(INSTALL_DIR)/etc/rc3.d
	install -m 755 bvoice_server.sh $(INSTALL_DIR)/etc/init.d
	(cd $(INSTALL_DIR)/etc/rc3.d; rm -f S98bvoice; ln -s ../init.d/bvoice_server.sh S98bvoice)
else
	cp -p $(EXE_INSTALL_DIR)/bvoice $(FINAL_EXE_INSTALL_DIR)
endif
	cp -f $(BUILD_BVOICE_DIR)/aarch64/lib/libbvoice_assistant.so $(INSTALL_DIR)/lib/
	cp -df $(BUILD_BVOICE_DIR)/aarch64/lib/libflite.so* $(INSTALL_DIR)/lib/
	cp -df $(BUILD_BVOICE_DIR)/aarch64/lib/libonnxruntime.so* $(INSTALL_DIR)/lib/
else
conditional_build:
	@echo "skipping BVoice (not configured)"
endif

clean:
	-$(MAKE) -f Makefile $@
ifneq ($(strip $(BUILD_BVOICE_SERVER)),)
	rm -f $(FINAL_EXE_INSTALL_DIR)/bvoice_server
	rm -f $(INSTALL_DIR)/etc/init.d/bvoice_server.sh
	rm -f $(INSTALL_DIR)/etc/rc3.d/S98bvoice
else
	rm -f $(FINAL_EXE_INSTALL_DIR)/bvoice
endif
	rm -f $(INSTALL_DIR)/lib/libbvoice_assistant.so
	rm -f $(INSTALL_DIR)/lib/libflite.so*
	rm -f $(INSTALL_DIR)/lib/libonnxruntime.so*
	rm -rf $(BUILD_BVOICE_DIR) aarch64 docs sample

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean
	rm -rf $(BUILD_BVOICE_DIR)

CONSUMER_RELEASE_BINARYONLY_PREPARE: delete_source

save_binaries:
	$(MAKE) -f Makefile $@

delete_source: save_binaries
	-$(MAKE) -f Makefile clean
	-$(MAKE) -f Makefile $@

shell:
	@echo "Entering makefile debug shell (type exit to exit) >>>"
	@bash -i
	@echo "exiting debug shell."
