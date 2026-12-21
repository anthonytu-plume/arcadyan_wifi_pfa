APP = ncurses-6.6

check_config: $(APP).tar.gz
	@if [ ! -e $(APP)/Makefile ]; then \
	   tar xvf $(APP).tar.gz; \
	   cd $(APP); ./configure \
	    --host=$(TOOLCHAIN_PREFIX) \
	    --prefix=$(FINAL_DESTDIR) \
	    --without-ada \
	    --without-cxx \
	    --without-cxx-binding \
	    --without-manpages \
	    --without-progs \
	    --without-tack \
	    --without-tests \
	    --without-debug \
	    --without-profile \
	    --without-develop \
	    --disable-widec \
	    --disable-home-terminfo \
	    --with-terminfo-dirs=/share/terminfo \
	    --with-default-terminfo-dir=\$${prefix}/share/terminfo \
	    --enable-echo \
	    --enable-const \
	    --enable-overwrite \
	    --disable-rpath \
	    --disable-big-core \
	    --with-shared \
	    --enable-termcap \
	    --with-termlib=tinfo \
	    --enable-pc-files \
	    --with-pkg-config-libdir=$(FINAL_DESTDIR)/lib/pkgconfig \
	    CFLAGS="-s -Os -Wno-strict-aliasing" \
	    CPPFLAGS="-P"; \
	   echo "$(APP) is configured"; \
	 cd ..; \
	fi;

install: check_config
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install
	echo "Done building $(APP)"

clean:
	-[ ! -e $(APP)/Makefile ] || $(MAKE) -C $(APP) uninstall
	rm -rf $(APP)
