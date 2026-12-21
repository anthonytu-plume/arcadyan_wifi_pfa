ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

else

all: install

SAVED_IDS_TGZ := ids_$(USER_ARCH).shipped.tgz

SAVED_FILES := libbml-base.so libflowpace_agent.so libflowpace.so
ifneq ($(strip $(BUILD_BML_WIFI_SENSING)),)
SAVED_FILES += wifi_sensing_v1.tflite wifi_sensing wifi_sensing.config
endif

%: %_$(USER_ARCH).shipped
	cat $< > $@

# These install steps are copied from inside the rbb_bml directory.  Any changes
# in there must be updated here as well.
# currently wifi_sensing is disabled
install: $(SAVED_FILES)
	install -p -m 755 libbml-base.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -p -m 755 libflowpace_agent.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -p -m 755 libflowpace.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
ifneq ($(strip $(BUILD_BML_IDS)),)
	(cp $(SAVED_IDS_TGZ) $(FINAL_EXE_INSTALL_DIR); cd $(FINAL_EXE_INSTALL_DIR); tar zxvf $(SAVED_IDS_TGZ); rm $(SAVED_IDS_TGZ))
endif
ifneq ($(strip $(BUILD_BML_WIFI_SENSING)),)
	mkdir -p $(FINAL_EXE_INSTALL_DIR)/models
	install -p -m 755 wifi_sensing_v1.tflite $(FINAL_EXE_INSTALL_DIR)/models
	install -p -m 755 wifisensing $(FINAL_EXE_INSTALL_DIR)
	install -p -m 755 wifisensing_cm.config $(FINAL_EXE_INSTALL_DIR)
endif

save_binaries:

delete_source:

endif

clean:
	rm -rf $(FINAL_EXE_INSTALL_DIR)/models
	rm -f $(FINAL_EXE_INSTALL_DIR)/wifi_sensing
	rm -f $(FINAL_EXE_INSTALL_DIR)/wifi_sensing.config
	rm -rf $(FINAL_EXE_INSTALL_DIR)/ids
	rm -f $(BCM_FSINSTALL_DIR)/etc/rc3.d/S89bml
	rm -f $(BCM_FSINSTALL_DIR)/etc/init.d/bml.sh
	rm -f $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/libbml-base.so
	rm -f $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/libflowpace_agent.so
	rm -f $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)/libflowpace.so
	rm -f $(SAVED_FILES)
ifneq ($(wildcard $(BUILD_BML_DIR)/bml.mk),)
	-$(MAKE) -C $(BUILD_BML_DIR) -f bml.mk clean
endif


