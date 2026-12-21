# Makefile to build libsndfile

LIB_NAME:= libsndfile
LIB_VER := 1.1.0
LIB     := $(LIB_NAME)-$(LIB_VER)
LIB_TAR := $(LIB).tar.gz
LIB_URL := https://github.com/libsndfile/libsndfile/archive/refs/tags/$(LIB_VER).tar.gz
LIB_MD5 := 8abca5a608e88838636fd5f46fd39799

all: install
# Ensure the tar file is present.  In the Broadcom development repo the file
# is checked in; in customer release environments it must be downloaded from
# the upstream open-source server.  Make only runs this rule when the file is
# absent, so no network access occurs in the normal (BCA internal) flow.
$(LIB_TAR):
	@echo "WARNING: $(LIB_TAR) not found in repository."
	@echo "  Downloading from upstream: $(LIB_URL)"
	@if command -v curl >/dev/null 2>&1; then \
		curl -L -o $@ $(LIB_URL); \
	else \
		echo "ERROR: Neither curl nor wget is available. Cannot download $(LIB_TAR)."; \
		exit 1; \
	fi
	@echo "Verifying MD5 checksum for $(LIB_TAR)..."
	@COMPUTED=$$(md5sum $@ | awk '{print $$1}'); \
	if [ "$$COMPUTED" != "$(LIB_MD5)" ]; then \
		echo "ERROR: MD5 mismatch for $(LIB_TAR)"; \
		echo "  Expected: $(LIB_MD5)"; \
		echo "  Got:      $$COMPUTED"; \
		rm -f $@; \
		exit 1; \
	fi
	@echo "MD5 OK: $(LIB_TAR)"

check_untar_configure: $(LIB_TAR)
	if [ ! -e $(LIB)/Makefile.in ]; then              \
	  echo "Untarring source and overrides..." ;      \
	  (tar xzf $(LIB_TAR) 2> /dev/null || true) ;    \
	  cd $(LIB);                                      \
	  ./autogen.sh;                                   \
	  ./configure --host=${TOOLCHAIN_PREFIX} --prefix=$(INSTALL_DESTDIR) --enable-shared CFLAGS="-O2 -pipe -std=c17"; \
	fi

install: check_untar_configure
	@echo "Making $(LIB)"
	$(MAKE) -C $(LIB) install

clean:
	@if [ -e $(LIB)/Makefile ]; then \
	  $(MAKE) -C $(LIB) clean ;      \
	fi
	rm -rf $(LIB)

distclean: clean

fullclean: clean
	rm -f $(LIB_TAR)

.PHONY: install check_untar_configure clean distclean fullclean
