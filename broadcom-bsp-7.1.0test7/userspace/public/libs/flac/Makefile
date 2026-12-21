all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PREFIX := $(BCM_FSBUILD_DIR)/public
SRC := flac-1.5.0

CFLAGS  := $(BCM_LD_FLAGS)
LDFLAGS := -L$(PREFIX)/lib -Wl,-rpath-link=$(PREFIX)/lib $(BCM_LD_FLAGS)

.PHONY: conditional_build clean distclean shell

$(SRC)/configure: $(SRC).tar.xz
	@if [ -d $(SRC) ] && ! grep -q "$(BCM_FSBUILD_DIR)" $(SRC)/Makefile 2>/dev/null; then \
		echo "Profile changed, cleaning $(SRC)..."; \
		rm -rf $(SRC); \
	fi
	@if [ ! -d $(SRC) ]; then tar xf $(SRC).tar.xz; fi
	touch -c $(SRC)/configure

$(SRC)/Makefile: $(SRC)/configure Makefile
	cd $(SRC) && ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) \
		--enable-silent-rules \
		--disable-static --disable-cpplibs --disable-programs --with-ogg=$(PREFIX) \
		--disable-oggtest CFLAGS="$(CFLAGS)" LDFLAGS="$(LDFLAGS)"
	# mlibtool requires the include path to be attached to -I when linking archives.
	sed -i '/^replaygain_synthesis_libreplaygain_synthesis_la_CFLAGS =/s/-I /-I/' $(SRC)/src/share/Makefile

conditional_build: $(SRC)/Makefile
	$(MAKE) -C $(SRC) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(SRC)/libtool"
	$(MAKE) -C $(SRC) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(SRC)/libtool" install

clean:
	-[ ! -d $(SRC) ] || $(MAKE) -C $(SRC) clean
	rm -rf $(SRC)

distclean: clean

shell:
	bash -i
