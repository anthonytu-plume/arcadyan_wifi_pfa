# Makefile for minidlna and its dependencies

CURR_DIR := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

PREFIX := $(BCM_FSBUILD_DIR)/public

# CFLAGS and LDFLAGS for dependencies
DEPCFLAGS := -I$(PREFIX)/include -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/gpl/include $(BCM_LD_FLAGS)
DEPLDFLAGS := -L$(PREFIX)/lib -L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSBUILD_DIR)/gpl/lib -Wl,-rpath-link=$(PREFIX)/lib -Wl,-rpath-link=$(BCM_FSBUILD_DIR)/public/lib -Wl,-rpath-link=$(BCM_FSBUILD_DIR)/gpl/lib $(BCM_LD_FLAGS)

MINIDLNA := minidlna-1.3.3

.PHONY: all minidlna install clean distclean

all: install

# minidlna
$(MINIDLNA):
	@if [ ! -d $(MINIDLNA) ]; then \
		tar xzf $(MINIDLNA).tar.gz; \
		patch -p1 -b -s -d $(MINIDLNA) < $(MINIDLNA)-brcm.patch; \
	fi

minidlna: $(MINIDLNA)
	@if [ -d $(MINIDLNA) ] && [ -f $(MINIDLNA)/Makefile ] && ! grep -q "$(BCM_FSBUILD_DIR)" $(MINIDLNA)/Makefile 2>/dev/null; then \
		echo "Profile changed, cleaning $(MINIDLNA)..."; \
		rm -rf $(MINIDLNA); \
		tar xzf $(MINIDLNA).tar.gz; \
		patch -p1 -b -s -d $(MINIDLNA) < $(MINIDLNA)-brcm.patch; \
	fi
	@if [ ! -f $(MINIDLNA)/Makefile ]; then \
		export LD_LIBRARY_PATH="$(PREFIX)/lib:$(BCM_FSBUILD_DIR)/public/lib:$(BCM_FSBUILD_DIR)/gpl/lib:$$LD_LIBRARY_PATH"; \
		cd $(MINIDLNA) && ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) \
			--enable-silent-rules \
			--with-db-path=/var/cache/minidlna \
			--with-log-path=/var/log \
			--disable-nls \
			CFLAGS="$(DEPCFLAGS) -I$(BCM_FSBUILD_DIR)/public/include/ffmpeg" \
			LDFLAGS="$(DEPLDFLAGS) -lavformat -lavcodec -lavutil -lsqlite3 -ljpeg -lexif -lid3tag -lvorbisfile -lvorbis -lFLAC -logg -lpthread -lz -lm"; \
	fi
	$(MAKE) -C $(MINIDLNA)

install: minidlna
	mkdir -p $(INSTALL_DIR)/usr/sbin
	$(INSTALL) -m 755 $(MINIDLNA)/minidlnad $(INSTALL_DIR)/usr/sbin/minidlnad
	$(STRIP) $(INSTALL_DIR)/usr/sbin/minidlnad

clean:
	-[ ! -d $(MINIDLNA) ] || $(MAKE) -C $(MINIDLNA) clean
	rm -f $(INSTALL_DIR)/usr/sbin/minidlnad
	rm -rf $(MINIDLNA)

distclean: clean
	rm -rf $(MINIDLNA)
