python3: conditional_build
APP:=python3
HOSTAPP:=Python-3.11.8
TAR:=$(HOSTAPP).tar.xz
XZ_TAR=xz-5.4.5.tar.bz2
XZ_APP=xz
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
CFLAGS += -DHAVE_GETHOSTBYNAME_R_6_ARG=1 -I$(BCM_FSBUILD_DIR)/public/include/uuid -I$(BCM_FSBUILD_DIR)/public/include -L$(BCM_FSBUILD_DIR)/public/lib -L$(INSTALL_DIR)/lib
# -I$(PWD)/userspace/public/apps/python3/xz/src/liblzma/api
CPPFLAGS += -DHAVE_GETHOSTBYNAME_R_6_ARG=1 -I$(BCM_FSBUILD_DIR)/public/include -L$(BCM_FSBUILD_DIR)/public/lib -L$(INSTALL_DIR)/lib
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib -L$(INSTALL_DIR)/lib
export LINUX_VER_STR TOOLCHAIN_PREFIX

ifneq ($(strip $(BUILD_PYTHON3)),)
conditional_build: all
else
conditional_build:
	@echo "skipping python3 (not configured)"
endif

$(APP)/Makefile: $(TAR)
	tar xJf $(TAR)
	( cd $(HOSTAPP) ; unset CC CPP AS AR NM LD CXX ; ./configure ; make ; ln python python3.11 )
	mkdir -p $(APP)
	cd $(APP) ; tar --strip-components=1 -xJf ../$(TAR)
	( cd $(APP) ; PATH=$(PWD)/userspace/public/apps/python3/$(HOSTAPP):$(PATH) ac_cv_linux_vers=$(LINUX_VER_STR) ./configure \
		CFLAGS="$(CFLAGS)" \
		CPPFLAGS="$(CPPFLAGS)" \
		LDFLAGS="$(LDFLAGS)" \
		LIBUUID_CFLAGS="-I$(BCM_FSBUILD_DIR)/public/include/uuid" \
		--host=$(TOOLCHAIN_PREFIX) \
		--build=$(USER_ARCH) \
		--with-build-python \
		ac_cv_file__dev_ptmx=yes \
		ac_cv_file__dev_ptc=no \
		ac_cv_buggy_getaddrinfo=no \
		ac_cv_lib_bz2_BZ2_bzCompress=yes \
		--prefix=/ \
		--exec_prefix=/ )
	patch -p0 < python3_Makefile.patch
	mv $(APP)/Makefile $(APP)/Makefile.orig_install
	#
	# prefix and exec_prefix are root directory "/", as it should be on the target file system
	# and hardcoded into python environment, but during image preparation, the files should be
	# copied (installed) into ${INSTALL_DIR}. To resolve this cross-compilation issue,  we use
	# "jail_install.sh install" as install command, which take path like //lib/python3.11/ and
	# install into ${INSTALL_DIR}/lib/python3.11/
	#
	cat $(APP)/Makefile.orig_install | awk '{ if ($$1 == "INSTALL=") { $$1 = ""; print "INSTALL='`pwd`'/jail_install.sh " $$0; } else print $$0; }' > $(APP)/Makefile

$(XZ_TAR):
	ln ../../../../hostTools/$(XZ_TAR)

$(XZ_APP)/Makefile: $(XZ_TAR)
	mkdir -p $(XZ_APP)
	cd $(XZ_APP); tar --strip-components=1 -xjf ../$(XZ_TAR)
	cd $(XZ_APP) ; ac_cv_linux_vers=$(LINUX_VER_STR) ./configure \
		CFLAGS="$(CFLAGS)" \
		--host=$(TOOLCHAIN_PREFIX) \
		--prefix=$(BCM_FSBUILD_DIR)/public \
		--exec_prefix=$(BCM_FSBUILD_DIR)/public
	touch -c $(XZ_APP)/Makefile

liblzma.la: $(XZ_APP)/Makefile
	make -C $(XZ_APP) install
	cd $(INSTALL_DIR)/lib ; \
	rm -f $(BCM_FSBUILD_DIR)/public/lib/liblzma.so* ; \
	cp -f liblzma.so.5 $(BCM_FSBUILD_DIR)/public/lib/liblzma.so.5 ; \
	cd $(BCM_FSBUILD_DIR)/public/lib ; \
	ln -sf liblzma.so.5 liblzma.so

check_config: $(APP)/Makefile liblzma.la

all: check_config
	PATH=$(realpath .)/$(HOSTAPP):$(PATH) DESTDIR=$(INSTALL_DIR) make -C $(APP)
	PATH=$(realpath .)/$(HOSTAPP):$(PATH) DESTDIR=$(INSTALL_DIR) make -C $(APP) install
	mv -f $(INSTALL_DIR)/usr/local/bin/pip* $(INSTALL_DIR)/bin/
	cp -rf $(INSTALL_DIR)/usr/local/lib/python3.11/site-packages/* $(INSTALL_DIR)/lib/python3.11/site-packages/
	rm -rf $(INSTALL_DIR)/usr/local/lib/python3.11/site-packages/*
	cd $(INSTALL_DIR)/usr && rmdir --ignore-fail-on-non-empty local/bin && rmdir --ignore-fail-on-non-empty -p local/lib/python3.11/site-packages 

shell:
	bash -i

clean:
	rm -rf $(INSTALL_DIR)/lib/python3.11 $(INSTALL_DIR)/lib64/python3.11 $(INSTALL_DIR)/include/python3.11 $(INSTALL_DIR)/bin/python3* \
	       $(INSTALL_DIR)/lib/pkgconfig/python* $(INSTALL_DIR)/lib/libpython3.11.a $(INSTALL_DIR)/share/man/man1/python3* \
	       $(INSTALL_DIR)/bin/pip3 $(INSTALL_DIR)/bin/pip3.11
	rm -fr $(APP) $(HOSTAPP)
