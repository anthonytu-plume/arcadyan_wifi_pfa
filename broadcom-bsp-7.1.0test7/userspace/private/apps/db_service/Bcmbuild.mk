EXE    := db_service hcicmd

all install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ARCH                  := $(PROFILE_ARCH)
EXE_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/private/bin

# Final location of EXE for system image.  Only the BRCM build system needs to
# know about this.
FINAL_EXE_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/bin

ALLOWED_INCLUDE_PATHS := -I$(BUILD_DIR)/userspace/private/include

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

APP_SRC_DIR           := DualBlueHostSW
DB_VERSION            := _v48-AP
APP_OUTPUT_DIR        := $(APP_SRC_DIR)/release/$(PROFILE_ARCH)/bin

DUALBLUE_RELEASE      := dualblue-Release-v1.6-Internal
DUALBLUE_DIR          := dualblue
DUALBLUE_LIB          := libdblueapi.so
DUALBLUE_OUT_DIR      := build/api

CHIPLOAD_DIR          := ChipLoad_AP
CHIPLOAD_OUT_DIR      := $(CHIPLOAD_DIR)/apps/pi/exe/ChipLoad/build/
BTSOCKSERVER_DIR      := btsockserver_AP
BLE_ASSETS_DIR        := ble_assets
BLE_SCRIPTS_DIR       := scripts

# BLE is supported on the following hardware targets
SUPPORTED_TARGETS     := 949428EAP \
                         947722EAP \
                         947722LEAP \
                         949438EAP

HW_TARGET = $(word 1,$(subst _, ,$(PROFILE)))

ifneq ($(strip $(BUILD_DUALBLUE)),)

conditional_build: db_service db_service_install

else

conditional_build:
	@echo "skipping Dual-Blue (not configured)"

endif

$(DUALBLUE_DIR)/.untar:
	@echo "Unzipping $(DUALBLUE_RELEASE).zip"
	unzip -o $(DUALBLUE_RELEASE).zip
	touch $@

ifneq ($(wildcard $(DUALBLUE_RELEASE).zip),)
$(DUALBLUE_OUT_DIR)/$(DUALBLUE_LIB): $(DUALBLUE_DIR)/.untar
	mkdir -p $(DUALBLUE_DIR)/build
	cd $(DUALBLUE_DIR)/build && cmake -DDUALBLUE_DEV_BUILD=OFF -DCMAKE_BUILD_TYPE=Release .. && $(MAKE) all
	mkdir -p $(INSTALL_DIR)/usr/lib
	install -m 755 $(DUALBLUE_DIR)/$(DUALBLUE_OUT_DIR)/$(DUALBLUE_LIB) $(INSTALL_DIR)/usr/lib
	$(STRIP) $(INSTALL_DIR)/usr/lib/$(DUALBLUE_LIB)
else
$(DUALBLUE_OUT_DIR)/$(DUALBLUE_LIB):
	@echo "Skipping dualblue MDA library build"
endif

$(APP_SRC_DIR)/.untar: $(APP_SRC_DIR)$(DB_VERSION).zip $(DUALBLUE_OUT_DIR)/$(DUALBLUE_LIB)
	@echo "Unzipping $(APP_SRC_DIR)$(DB_VERSION).zip"
	unzip -o $(APP_SRC_DIR)$(DB_VERSION).zip
	touch $@

db_service: $(APP_SRC_DIR)/.untar
	@echo "building db_service"
	$(MAKE) -C $(APP_SRC_DIR) -f Makefile PLATFORM=AP

ifneq ($(wildcard $(CHIPLOAD_DIR)/),)
ChipLoad:
	@echo "building ChipLoad"
	$(MAKE) -C $(CHIPLOAD_DIR) -f Makefile ChipLoad
	cp $(CHIPLOAD_OUT_DIR)/ChipLoad $(BLE_ASSETS_DIR)

ChipLoad_clean:
	$(MAKE) -C $(CHIPLOAD_DIR) -f Makefile clean
	rm -f $(BLE_ASSETS_DIR)/ChipLoad
else
ChipLoad:
	@echo "Skipping ChipLoad build. Make sure ChipLoad binary is installed under $(INSTALL_DIR)/etc/ble/"

ChipLoad_clean:

endif

ifneq ($(wildcard $(BTSOCKSERVER_DIR)/),)
btsockserver:
	@echo "building btsockserver"
	$(MAKE) -C $(BTSOCKSERVER_DIR) -f Makefile PLATFORM=AP
	cp $(BTSOCKSERVER_DIR)/btsockserver $(BLE_ASSETS_DIR)

btsockserver_clean:
	$(MAKE) -C $(BTSOCKSERVER_DIR) -f Makefile PLATFORM=AP clean
	rm -f $(BLE_ASSETS_DIR)/btsockserver
else
btsockserver:
	@echo "Skipping btsockserver build."

btsockserver_clean:

endif

db_service_install: db_service ChipLoad btsockserver
	@echo "installing db_service"
	mkdir -p $(EXE_INSTALL_DIR)
	(cd $(APP_OUTPUT_DIR); install -p -m 755 -t $(EXE_INSTALL_DIR) $(EXE))
	mkdir -p $(FINAL_EXE_INSTALL_DIR)
	(cd $(EXE_INSTALL_DIR); cp -p $(EXE) $(FINAL_EXE_INSTALL_DIR))
	mkdir -p $(BCM_FSINSTALL_DIR)/etc/ble
	(cd $(BLE_ASSETS_DIR); install * $(INSTALL_DIR)/etc/ble)
	mkdir -p ${INSTALL_DIR}/etc/init.d/
	mkdir -p ${INSTALL_DIR}/etc/rc3.d/
	install -m 755 ${BLE_SCRIPTS_DIR}/ble-service.sh $(INSTALL_DIR)/etc/init.d
	ln -fs ../init.d/ble-service.sh ${INSTALL_DIR}/etc/rc3.d/S85ble-service.sh

clean: ChipLoad_clean btsockserver_clean
	rm -rf $(APP_SRC_DIR)
	rm -rf $(DUALBLUE_DIR)

