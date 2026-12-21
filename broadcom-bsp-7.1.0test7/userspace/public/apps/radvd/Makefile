VER := 2.21
PKG := radvd-$(VER)
EXE := radvd


BCM_BLT32_FLAGS += --with-configfile=/etc/$(EXE).conf --with-systemdsystemunitdir=no


check_config: $(PKG).tar.gz
	@if [ ! -e $(EXE)/$@ ]; then \
	    rm -rf $(EXE); \
	    echo "Untarring original $(EXE) source and configure"; \
		mkdir -p $(EXE); \
		( tar --strip-components=1 -xzf $(PKG).tar.gz -C $(EXE) 2> /dev/null || true ); \
	    echo "*********************Applying patches to $(EXE)"; \
		patch -p1 -b -s -d $(EXE) < $(EXE)-$(VER)-coverity.patch; \
	    if [ "x$(BUILD_BRCM_BDK)" != "x" ] || [ "x$(BUILD_BRCM_CMS)" != "x" ]; then \
		patch -p1 -b -s -d $(EXE) < $(EXE)-$(VER)-bdk-cms.patch; \
	    fi; \
		( cd $(EXE); ./autogen.sh; ./configure --prefix=$(BCM_FSBUILD_DIR) --host=$(TOOLCHAIN_PREFIX) --enable-silent-rules $(BCM_BLT32_FLAGS) && touch $@ ); \
	fi

install: check_config
	if [ ! -d $(EXE)/.libs ]; then \
		$(MAKE) -C $(EXE); \
	    $(MAKE) -C $(EXE) install; \
	fi;

clean:
	-[ ! -e $(EXE_INSTALL_DIR)/$(EXE) ] || $(MAKE) -C $(EXE) uninstall
	-rm -rf $(EXE)
