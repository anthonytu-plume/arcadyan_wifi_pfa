LIB := libtcaml.so

LOCAL_BUILD           := objs-lib
LOCAL_BUILD_SUBDIR    := $(LOCAL_BUILD)/$(ARCH)
LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/lib

export LIB_INSTALL_DIR BUILD_DEC

# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/lib


all install: conditional_build


ifneq ($(strip $(BUILD_TCAMLD)),)
conditional_build:
	mkdir -p $(LOCAL_BUILD_SUBDIR)
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -r -f $(mdir)/Makefile-lib install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	cp -p $(LIB_INSTALL_DIR)/$(LIB) $(FINAL_LIB_INSTALL_DIR)

save_binaries:
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(mdir)/Makefile-lib $@

else
conditional_build:
	@echo "Skipping $(LIB) (not configured)"
endif


clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/$(LIB)
	set -e; if [ -e $(LOCAL_BUILD_SUBDIR) ]; then \
	$(MAKE) -C $(LOCAL_BUILD_SUBDIR) -f $(mdir)/Makefile-lib clean; \
	rm -rf $(LOCAL_BUILD); \
	fi
