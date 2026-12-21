# Makefile to build libsamplerate

APP = libsamplerate-0.2.2

check_untar_patch_configure:
	if [ ! -e $(APP)/Makefile.in ]; then             \
	  echo "Untarring source and overrides..." ;     \
	  (tar xfz $(APP).tar.gz 2> /dev/null || true) ; \
	  cd $(APP);     \
	  ./autogen.sh ; \
	  ./configure --host=${TOOLCHAIN_PREFIX} --prefix=$(BCM_FSBUILD_DIR)/public --enable-shared --disable-sndfile; \
	fi

install: check_untar_patch_configure
	@echo "Making $(APP)"
	@cd $(APP); \
	$(MAKE);       \
	$(MAKE) install 

clean:
	@if [ -e $(APP)/Makefile ]; then \
	  cd $(APP);                     \
	  $(MAKE) clean;                 \
	fi
	rm -rf $(APP)
