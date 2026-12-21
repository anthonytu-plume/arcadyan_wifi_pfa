all dynamic install: conditional_build

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

PREFIX := $(BCM_FSBUILD_DIR)/public
SRC := libogg-1.3.6

CFLAGS  := $(BCM_LD_FLAGS)
LDFLAGS := -Wl,-rpath-link=$(PREFIX)/lib $(BCM_LD_FLAGS)

.PHONY: conditional_build clean distclean shell

$(SRC)/configure: $(SRC).tar.gz
	@if [ -d $(SRC) ] && ! grep -q "$(BCM_FSBUILD_DIR)" $(SRC)/Makefile 2>/dev/null; then \
		echo "Profile changed, cleaning $(SRC)..."; \
		rm -rf $(SRC); \
	fi
	@if [ ! -d $(SRC) ]; then tar xzf $(SRC).tar.gz; fi
	touch -c $(SRC)/configure

$(SRC)/Makefile: $(SRC)/configure
	cd $(SRC) && ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) \
		--enable-silent-rules \
		--disable-static CFLAGS="$(CFLAGS)" LDFLAGS="$(LDFLAGS)"

conditional_build: $(SRC)/Makefile
	$(MAKE) -C $(SRC)
	$(MAKE) -C $(SRC) install

clean:
	-[ ! -d $(SRC) ] || $(MAKE) -C $(SRC) clean
	rm -rf $(SRC)

distclean: clean

shell:
	bash -i
