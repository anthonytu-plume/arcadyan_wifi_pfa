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

BML_BIN_DIR := ./src/bin.out
CMAKE_OPT_BML_SDK := BML_TOOLCHAINS_WITH_PREFIX=$(CROSS_COMPILE)
CMAKE_OPT_BML_SDK += BML_TOOLCHAINS_SYSROOT=$(TOOLCHAIN_SYSROOT)
CMAKE_OPT_BML_SDK += BML_ARCH=$(USER_ARCH)
CMAKE_OPT_BML_SDK += BML_CHIP=$(BRCM_CHIP)

ifneq ($(strip $(BUILD_BCM_BSTORM)),)
CMAKE_OPT_BML_SDK += BML_BSTORM_SRC_DIR=$(BCM_FSBUILD_DIR)/private/include
CMAKE_OPT_BML_SDK += BML_BSTORM_LIB_DIR=$(BCM_FSBUILD_DIR)/private/lib
endif

CMAKE_OPT_BML_SDK += BML_UV_SRC_DIR=$(BCM_FSBUILD_DIR)/public/
CMAKE_OPT_BML_SDK += BML_CJSON_SRC_DIR=$(BCM_FSBUILD_DIR)/public/include/cjson
CMAKE_OPT_BML_SDK += BML_URIPARSER_SRC_DIR=$(BCM_FSBUILD_DIR)/public/include
CMAKE_OPT_BML_SDK += BML_PCAP_SRC_DIR=$(BCM_FSBUILD_DIR)/public/include

CMAKE_OPT_BML_SDK += BML_UV_LIB_DIR=$(BCM_FSBUILD_DIR)/public/lib/
CMAKE_OPT_BML_SDK += BML_CJSON_LIB_DIR=$(BCM_FSBUILD_DIR)/public/lib/
CMAKE_OPT_BML_SDK += BML_URIPARSER_LIB_DIR=$(BCM_FSBUILD_DIR)/public/lib/
CMAKE_OPT_BML_SDK += BML_PCAP_LIB_DIR=$(BCM_FSBUILD_DIR)/public/lib/

ifneq ($(strip $(BUILD_BAS2)),)
CMAKE_OPT_BML_SDK += BML_BAS_SRC_DIR=$(BUILD_DIR)/userspace/private/apps/basd2/bas
CMAKE_OPT_BML_SDK += BML_BAS_LIB_DIR=$(BCM_FSBUILD_DIR)/private/lib
endif

CMAKE_OPT_BML_SDK += BML_TFLITE_SRC_DIR=$(BCM_FSBUILD_DIR)/public/include
CMAKE_OPT_BML_SDK += BML_TFLITE_LIB_DIR=$(BCM_FSINSTALL_DIR)/lib
CMAKE_OPT_BML_SDK += BML_TFLITE_LIB=tensorflow-lite
CMAKE_OPT_BML_SDK += BML_EXTRA_LDFLAGS="-lbcm_score -lssl -lcrypto -lsqlite3 -lgen_util"
CMAKE_OPT_BML_SDK += BML_EXTRA_CFLAGS="-I$(BUILD_DIR)/userspace/public/libs/bcm_score -I$(BUILD_DIR)/bcmdrivers/opensource/include/bcm963xx"

CMAKE_OPT_BML_SDK += BUILD_APP_BEST_D=Off
CMAKE_OPT_BML_SDK += BUILD_APP_BEST_L=Off
CMAKE_OPT_BML_SDK += BUILD_APP_CAD=Off
CMAKE_OPT_BML_SDK += BUILD_APP_TCD=Off
CMAKE_OPT_BML_SDK += BUILD_APP_TCD_DPI=Off
CMAKE_OPT_BML_SDK += BUILD_FLOW_PACE=On
CMAKE_OPT_BML_SDK += BUILD_APP_TCAML=Off
CMAKE_OPT_BML_SDK += BUILD_APP_SIMPLE_BML=Off
CMAKE_OPT_BML_SDK += BUILD_APP_VOICE_SQM=Off

ifneq ($(strip $(BUILD_BML_WIFI_SENSING)),)
CMAKE_OPT_BML_SDK += BUILD_APP_WIFI_SENSING=On
else
CMAKE_OPT_BML_SDK += BUILD_APP_WIFI_SENSING=Off
endif

ifneq ($(strip $(BUILD_BML_IDS)),)
CMAKE_OPT_BML_SDK += BUILD_APP_BML_IDS=On
else
CMAKE_OPT_BML_SDK += BUILD_APP_BML_IDS=Off
endif

install:
	$(MAKE) -f Makefile $(CMAKE_OPT_BML_SDK)
ifneq ($(strip $(BUILD_BML_WIFI_SENSING)),)
	mkdir -p $(BCM_FSINSTALL_DIR)/bin/models
	install -p -m 755 $(BML_BIN_DIR)/wifisensing/models/wifi_sensing_v1.tflite $(BCM_FSINSTALL_DIR)/bin/models
	install -p -m 755 $(BML_BIN_DIR)/wifisensing/wifisensing $(BCM_FSINSTALL_DIR)/bin/wifisensing
	install -p -m 755 $(BML_BIN_DIR)/wifisensing/wifisensing_cm.config $(BCM_FSINSTALL_DIR)/bin
endif
ifneq ($(strip $(BUILD_BML_IDS)),)
	rsync -a --chmod=755 $(BML_BIN_DIR)/ids $(BCM_FSINSTALL_DIR)/bin
endif
	install -p -m 755 $(BML_BIN_DIR)/libbml-base.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -p -m 755 $(BML_BIN_DIR)/libflowpace_agent.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	install -p -m 755 $(BML_BIN_DIR)/lib/libflowpace.so $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
clean:
	-$(MAKE) -f Makefile clean

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
