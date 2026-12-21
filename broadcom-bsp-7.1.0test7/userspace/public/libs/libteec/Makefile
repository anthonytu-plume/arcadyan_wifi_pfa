# Libteec makefile
OPTEE_VER := 4.10.0
OPTEE_TAR := optee_$(OPTEE_VER).tar.gz
OPTEE_DIR := optee_client-$(OPTEE_VER)
OPTEE_OUT := $(OPTEE_DIR)/out

all: conditional_build

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


ifeq ($(strip $(BCM_OPTEE)),y)
conditional_build: libteec
clean: libteec_clean
else
conditional_build clean: ;
endif

$(OPTEE_DIR)/Makefile: $(OPTEE_TAR)
	@rm -rf $(OPTEE_DIR)
	@echo "Untarring source and overrides..."
	@tar xf $(OPTEE_TAR) 2> /dev/null
	@patch -p1 -b -N -s -d optee_client-$(OPTEE_VER) < optee_$(OPTEE_VER).patch
	@touch $@

libteec: $(OPTEE_DIR)/Makefile
	$(MAKE) -C $(OPTEE_DIR) build-libteec build-libckteec
	@mkdir -p $(INSTALL_DIR)/lib/
	@cp -a $(OPTEE_OUT)/libteec/libteec.so* $(INSTALL_DIR)/lib/
	@cp -a $(OPTEE_OUT)/libteec/libteec.so* $(BCM_FSBUILD_DIR)/public/lib/
	@cp -a $(OPTEE_OUT)/libteec/libteec.a   $(BCM_FSBUILD_DIR)/public/lib/
	@cp -a $(OPTEE_OUT)/libckteec/libckteec.so* $(INSTALL_DIR)/lib/
	@cp -a $(OPTEE_OUT)/libckteec/libckteec.so* $(BCM_FSBUILD_DIR)/public/lib/
	@cp -a $(OPTEE_OUT)/libckteec/libckteec.a   $(BCM_FSBUILD_DIR)/public/lib/
	@cp $(OPTEE_DIR)/libteec/include/*.h $(BCM_FSBUILD_DIR)/public/include/
	@cp $(OPTEE_DIR)/libckteec/include/*.h $(BCM_FSBUILD_DIR)/public/include/

libteec_clean:
	$(MAKE) -C $(OPTEE_DIR) clean-libteec clean-libckteec
	@rm -f $(INSTALL_DIR)/lib/libteec.*
	@rm -f $(INSTALL_DIR)/lib/libckteec.*

bcm_dorel_distclean: distclean

distclean:
	-rm -rf $(OPTEE_DIR)

