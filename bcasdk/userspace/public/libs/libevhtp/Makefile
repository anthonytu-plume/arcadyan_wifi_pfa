APP = libevhtp
VERSION = 1.2.18
APP_NAME = $(APP)-$(VERSION)

ifneq ($(strip $(RDK_BUILD)),)
FIND_ROOT_PATH = $(ROOT_PATH);$(RDKB_BCALINUX_SYSROOT)
else
FIND_ROOT_PATH = $(ROOT_PATH)
endif

check_cmake: $(APP_NAME).tar.gz
	if [ ! -e $(APP)/Makefile ]; then \
	    echo "Untarring original $(APP_NAME) source and configure"; \
		mkdir -p $(APP); \
		( cd $(APP); tar --strip-components=1 -xzf ../$(APP_NAME).tar.gz; \
		patch -p1 -b -N -s -d ./ <../$(APP_NAME).patch; \
		cp ../TestBigEndian.cmake.fixed cmake/TestBigEndian.cmake; \
		cmake \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DCMAKE_BUILD_TYPE=release \
		-DBUILD_SHARED_LIBS=ON \
		-DCMAKE_RANLIB=$(RANLIB) \
		-DCMAKE_STRIP=$(STRIP) \
		-DCMAKE_NM:FILEPATH=$(NM) \
		-DCMAKE_OBJCOPY:FILEPATH=$(OBJCOPY) \
		-DCMAKE_OBJDUMP=$(OBJDUMP) \
		-DCMAKE_LINKER:FILEPATH="$(LD)" \
		-DCMAKE_AR:FILEPATH=$(AR) \
		-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
		-DCMAKE_FIND_ROOT_PATH:PATH="$(FIND_ROOT_PATH)" \
		-DCMAKE_PREFIX_PATH:PATH="$(PREFIX)" \
		-DCMAKE_INSTALL_PREFIX:PATH=$(PREFIX) ); \
	fi

install: check_cmake
	$(MAKE) -C $(APP)
	$(MAKE) -C $(APP) install

clean:
	[ ! -e $(APP)/install_manifest.txt ] || cat $(APP)/install_manifest.txt | xargs rm -f
	rm -rf $(APP)

