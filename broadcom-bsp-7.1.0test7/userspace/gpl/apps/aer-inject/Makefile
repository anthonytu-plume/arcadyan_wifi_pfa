
TOOL := aer-inject
VER := main
TOOL_VER := $(TOOL)-$(VER)
SRC_DIR := $(TOOL)-$(VER)

$(TOOL): conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export LINUX_VER_STR TOOLCHAIN_PREFIX
export CFLAGS LDFLAGS
CFLAGS=-I$(BCM_FSBUILD_DIR)/public/include -I$(TOOLCHAIN_INCLUDE_DIR) -I$(CURR_DIR)/$(SRC_DIR)

# Avoid warnings for this oss applications.
CFLAGS+=-w -std=gnu99

# -DNDEBUG=1 -O0
LDFLAGS=-L$(BCM_FSBUILD_DIR)/public/lib 



ifneq ($(strip $(BUILD_PCIUTILS)),)
conditional_build: all
else
conditional_build:
	@echo "skipping $(TOOL) (not configured)"
endif


check_config: $(TOOL_VER).zip
	if [ ! -e $(SRC_DIR)/Makefile ]; then \
	(unzip $(TOOL_VER).zip 2> /dev/null || true); echo "$(TOOL) is unzipped"; \
	fi

all: check_config
	$(MAKE) -C $(SRC_DIR) CC="$(CC)" CROSS_COMPILE=$(CROSS_COMPILE) HOST=$(TOOLCHAIN_PREFIX)\
							  depend $(TOOL)
	mkdir -p $(INSTALL_DIR)/bin
	install -m 755 ./$(SRC_DIR)/aer-inject $(INSTALL_DIR)/bin

clean:
	rm -rf $(INSTALL_DIR)/aer-inject
	rm -rf ./$(SRC_DIR)

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

