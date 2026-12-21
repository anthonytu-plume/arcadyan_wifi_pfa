LIB=libp11-0.4.12
MLIBTOOL ?= $(HOSTTOOLS_DIR)/mlibtool/mlibtool
UNTAR_COMPLETE_FILE = .untar_complete
CONFIG_FLAGS = \
	--host=$(TOOLCHAIN_PREFIX) \
	--prefix=/lib \
	--enable-silent-rules \
	OPENSSL_CFLAGS="-Wno-deprecated-declarations" \
	OPENSSL_LIBS="-lcrypto"

$(LIB)/$(UNTAR_COMPLETE_FILE): $(LIB).tar.gz
	@echo "Untarring libp11 source from $(LIB).tgz..."
	tar xzf $(LIB).tar.gz
	patch -p1 -b -s -d$(LIB) < $(LIB).patch
	touch $(LIB)/$(UNTAR_COMPLETE_FILE)
	(cd $(LIB); ./configure $(CONFIG_FLAGS);)

install: $(LIB)/$(UNTAR_COMPLETE_FILE)
	$(MAKE) -C $(LIB) LIBTOOL="$(MLIBTOOL) $(CURDIR)/$(LIB)/libtool" --eval=.NOTPARALLEL: V=1 INCLUDES=-I$(BCM_FSBUILD_DIR)/public/include CFLAGS=-L$(BCM_FSBUILD_DIR)/public/lib


clean:
	rm -f $(LIB)/$(UNTAR_COMPLETE_FILE)
	$(MAKE) -C $(LIB) --eval=.NOTPARALLEL: clean


