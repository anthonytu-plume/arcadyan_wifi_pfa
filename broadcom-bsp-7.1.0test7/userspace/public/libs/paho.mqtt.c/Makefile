SRC := paho.mqtt.c-1.3.16
LIB_DIR := paho-mqtt3

#patch from bas-d to avoid large cache data stalling connection
PAHO_PATCH = paho-src.patch

HEADERS = MQTTAsync.h MQTTClient.h MQTTClientPersistence.h \
		MQTTProperties.h MQTTReasonCodes.h MQTTSubscribeOpts.h \
		MQTTExportDeclarations.h
		
# remove ld "--sysroot=" if musl (not GLIBC) 
ifeq ($(strip $(BRCM_GLIBC)),) 
LD_CMAKE := $(firstword $(LD))
else
LD_CMAKE := $(LD)
endif            

check_cmake: $(SRC).tar.gz
	@if [ ! -e $(LIB_DIR)/Makefile ]; then \
	    echo "Untarring original $(SRC) source and cmake"; \
		mkdir -p $(LIB_DIR); \
		( cd $(LIB_DIR); tar --strip-components=1 -xzf ../$(SRC).tar.gz; \
		patch -p1 -b -s < ../$(PAHO_PATCH); \
		cmake \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DCMAKE_BUILD_TYPE=Release \
		-DPAHO_BUILD_SHARED=TRUE \
		-DPAHO_WITH_SSL=TRUE \
		-DOPENSSL_ROOT_DIR=$(LIB_INSTALL_DIR) \
		-DOPENSSL_INCLUDE_DIR=$(INCLUDE_DIR) \
		-DPAHO_ENABLE_TESTING=FALSE \
		-DPAHO_BUILD_SAMPLES=FALSE \
		-DCMAKE_RANLIB=$(RANLIB) \
		-DCMAKE_STRIP=$(STRIP) \
		-DCMAKE_NM:FILEPATH=$(NM) \
		-DCMAKE_OBJCOPY:FILEPATH=$(OBJCOPY) \
		-DCMAKE_OBJDUMP=$(OBJDUMP) \
		-DCMAKE_LINKER:FILEPATH="$(LD_CMAKE)" \
		-DCMAKE_AR:FILEPATH=$(AR) \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH:PATH="$(ROOT_PATH)" \
		-DCMAKE_PREFIX_PATH:PATH="$(PREFIX)" \
		-DCMAKE_INSTALL_LIBDIR=$(LIB_INSTALL_DIR) \
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) ); \
	fi

install: check_cmake
	if [ ! -d $(LIB_DIR)/.libs ]; then \
		$(MAKE) -C $(LIB_DIR)/lib; \
	    $(MAKE) -C $(LIB_DIR) install; \
	fi;

clean:
	rm -f $(LIB_INSTALL_DIR)/$(LIB)*.so*
	rm -f $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS))
	rm -rf $(LIB_DIR)
