bzip2: conditional_build 
APP:=bzip2
TAR:=bzip2-1.0.8.tar.gz

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common
export CFLAGS += -fPIC

export LINUX_VER_STR TOOLCHAIN_PREFIX

ifneq ($(strip $(BUILD_BZIP2))$(strip $(BUILD_NFDUMP)),)
conditional_build: all
else
conditional_build:
	@echo "skipping bzip2 (not configured)"
endif

$(APP)/Makefile: $(TAR)
	mkdir -p $(APP)
	cd $(APP); tar --strip-components=1 -xzf ../$(TAR)
	touch -c $(APP)/Makefile

check_config: $(APP)/Makefile

all: check_config
	cd $(APP); $(MAKE) CC="$(CC) -fPIC " AR=$(AR) RANLIB=$(RANLIB) libbz2.a
	cp -f $(APP)/libbz2.a $(BCM_FSBUILD_DIR)/public/lib/
	chmod a+r $(BCM_FSBUILD_DIR)/public/lib/libbz2.a
	cp -f $(APP)/bzlib.h $(BCM_FSBUILD_DIR)/public/include/
	chmod a+r $(BCM_FSBUILD_DIR)/public/include/bzlib.h

shell:
	bash -i

clean:
	rm -fr $(APP)
	rm -f $(BCM_FSBUILD_DIR)/public/include/bzlib.h $(BCM_FSBUILD_DIR)/public/lib/libbz2.a
