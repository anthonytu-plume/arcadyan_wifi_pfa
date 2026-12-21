all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PREFIX := $(BCM_FSBUILD_DIR)/gpl
SRC := libid3tag-0.15.1b

CFLAGS  := -I$(BCM_FSBUILD_DIR)/public/include $(BCM_LD_FLAGS)
LDFLAGS := -L$(BCM_FSBUILD_DIR)/public/lib -Wl,-rpath-link=$(PREFIX)/lib \
	-Wl,-rpath-link=$(BCM_FSBUILD_DIR)/public/lib $(BCM_LD_FLAGS)

.PHONY: conditional_build clean distclean shell

$(SRC)/configure: $(SRC).tar.gz
	@if [ -d $(SRC) ] && ! grep -q "$(BCM_FSBUILD_DIR)" $(SRC)/Makefile 2>/dev/null; then \
		echo "Profile changed, cleaning $(SRC)..."; \
		rm -rf $(SRC); \
	fi
	@if [ ! -d $(SRC) ]; then \
		tar xzf $(SRC).tar.gz; \
		cp -f config.sub $(SRC)/config.sub; \
	fi
	touch -c $(SRC)/configure

$(SRC)/Makefile: $(SRC)/configure Makefile
	cd $(SRC) && ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) \
		--disable-static CFLAGS="$(CFLAGS)" LDFLAGS="$(LDFLAGS)"
	# Older Automake passes a .la filename; mlibtool needs the directory.
	sed -i 's|$$(DESTDIR)$$(libdir)/$$$$f|$$(DESTDIR)$$(libdir)|g' $(SRC)/Makefile

conditional_build: $(SRC)/Makefile
	$(MAKE) -C $(SRC) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(SRC)/libtool"
	$(MAKE) -C $(SRC) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/$(SRC)/libtool" install

clean:
	-[ ! -d $(SRC) ] || $(MAKE) -C $(SRC) clean
	rm -rf $(SRC)

distclean: clean

shell:
	bash -i
