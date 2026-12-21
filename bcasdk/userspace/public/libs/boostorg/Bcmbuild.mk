LIB := libboost
Q	:= $(if $(filter 1 y,$(V)),,@)

all install: conditional_build

BOOST_VERSION := 1_85_0
BOOST_SRC := boost_$(BOOST_VERSION).tar.gz
BOOST_SRC_EXTRACTED := boost_$(BOOST_VERSION)
BOOST_HISTOGRAM_VERSION := 1.85.0
BOOST_HISTOGRAM_SRC := histogram-boost-$(BOOST_HISTOGRAM_VERSION).tar.gz

CURR_DIR :=$(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PUBLIC_INC_PATH := $(BCM_FSBUILD_DIR)/public/include

ifneq ($(strip $(BUILD_LIBBOOST)),)
conditional_build:
	$(Q)set -e; if [ ! -e $(BOOST_SRC_EXTRACTED)/boost/version.hpp ]; then \
            echo "Untarring original $(BOOST_SRC) and $(BOOST_HISTOGRAM_SRC) source"; \
            tar -xzf $(BOOST_SRC); \
            tar -xzf $(BOOST_HISTOGRAM_SRC); \
            rm -rf $(PUBLIC_INC_PATH)/boost && cp -r $(BOOST_SRC_EXTRACTED)/boost $(PUBLIC_INC_PATH); \
            cp -r histogram-boost-$(BOOST_HISTOGRAM_VERSION)/include/boost/* $(PUBLIC_INC_PATH)/boost; \
	fi
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	$(Q)rm -rf $(BOOST_SRC_EXTRACTED)
	$(Q)rm -rf histogram-boost-$(BOOST_HISTOGRAM_VERSION)
	$(Q)rm -rf $(PUBLIC_INC_PATH)/boost
