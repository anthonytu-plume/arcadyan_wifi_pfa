# Makefile to build alsa-lib

LIB = alsa-lib-1.2.6

check_untar_configure: 
	if [ ! -e $(LIB)/Makefile.in ]; then              \
	  echo "Untarring source and overrides..." ;      \
	  (tar xfj $(LIB).tar.bz2 2> /dev/null || true) ; \
	  cd $(LIB);                                      \
	  ./autoreconf -f -i;                             \
	  ./configure --host=$(TOOLCHAIN_PREFIX) --prefix= --enable-shared --enable-silent-rules \
	              --disable-topology --disable-alisp --disable-old-symbols --disable-python; \
	fi

install: check_untar_configure
	@echo "Making $(LIB)"
	@cd $(LIB); \
	$(MAKE); \
	$(MAKE) install DESTDIR=$(INSTDIR)

clean:
	@if [ -e $(LIB)/Makefile ]; then \
	  cd $(LIB);                     \
	  $(MAKE) clean ;                \
	fi
	rm -rf $(LIB)
