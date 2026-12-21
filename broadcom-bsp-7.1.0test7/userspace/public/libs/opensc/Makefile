LIB:=opensc-0.27.1
PCSC:=pcsc-lite-2.3.0
PCSC_PATH = $(BUILD_DIR)/userspace/public/libs/opensc/$(PCSC)/src/PCSC
UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_FLAGS =  \
	--host=$(TOOLCHAIN_PREFIX) \
	--prefix=/lib \
	--enable-openssl \
	PCSC_CFLAGS=-I$(PCSC_PATH) \
	OPENSSL_CFLAGS=" " \
	OPENSSL_LIBS="-lssl -lcrypto" \
	LDL_LIBS="-ldl -lssl -lcrypto"

$(LIB)/$(UNTAR_COMPLETE_FILE): $(LIB).tar.gz
	@echo "Untarring opensc source from $(LIB).tar.gz..."
	tar xzf $(LIB).tar.gz
	patch -p1 -b -N -s < $(LIB).patch
	@echo "Untarring pcsc-lite source from $(PCSC).tar.xz..."
	tar fx $(PCSC).tar.xz
	@cp $(PCSC_PATH)/pcsclite.h.in $(PCSC_PATH)/pcsclite.h
	touch $(LIB)/$(UNTAR_COMPLETE_FILE)
	(cd $(LIB); ./bootstrap;)
	(cd $(LIB); ./configure $(CONFIG_FLAGS);)

install: $(LIB)/$(UNTAR_COMPLETE_FILE)
	$(MAKE) -C $(LIB) V=1 INCLUDES=-I$(BCM_FSBUILD_DIR)/public/include CFLAGS=-L$(BCM_FSBUILD_DIR)/public/lib

clean:
	rm -f $(LIB)/$(UNTAR_COMPLETE_FILE)
	$(MAKE) -C $(LIB) clean
	rm -fr $(LIB) $(PCSC)

