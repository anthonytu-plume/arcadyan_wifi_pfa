# Makefile to build pipewire

APP=pipewire-1.0.4

check_untar_configure: 
	if [ ! -e $(APP)/meson.build ]; then       \
	  	echo "Untarring source ..." ;      \
		tar -xvzf $(APP).tar.gz;           \
		touch -c $(APP)/meson.build;       \
		mkdir -p $(APP)/subprojects/packagefiles; \
		cp -f patches/wireplumber.wrap $(APP)/subprojects/;   \
		cp -f patches/wireplumber-0.5.3.tar.gz $(APP)/subprojects/packagefiles/; \
	fi
	mkdir -p objs
	cd objs/; $(MESON) setup ../$(APP) --cross-file $(CROSS_CONF) $(PIPEWIRE_MESON_OPTIONS) $(PIPEWIRE_PROJECT_OPTIONS)

install: check_untar_configure
	@echo "Making $(APP)"
	cd objs; DESTDIR=$(INST_DESTDIR) $(MESON) install
	cd objs; DESTDIR=$(BUILD_DESTDIR) $(MESON) install

clean:
	@if [ -e $(APP)/meson.build ]; then \
	    rm -rf $(APP);                \
	fi
	rm -rf objs
