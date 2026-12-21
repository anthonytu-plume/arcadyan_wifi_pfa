openthread: conditional_build

OPENTHREAD_ZIP       := brcm_ot0930.zip
OPENTHREAD_PATCH_DIR := ../brcm_patches
APP                  := brcm_ot0930
OPENTHREAD_BUILD_DIR := $(APP)/build/posix/src/posix

CURR_DIR  := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

BCM_HOST := $(TOOLCHAIN_PREFIX)

ifneq ($(strip $(BUILD_OPENTHREAD)),)
conditional_build: all
else
conditional_build:
	@echo "skipping OpenThread (not configured)"
endif

$(APP)/.untar: $(OPENTHREAD_ZIP)
	unzip -o $(OPENTHREAD_ZIP); cd $(APP) && \
		(for p in $(OPENTHREAD_PATCH_DIR)/*.patch; do \
			patch -p1 -s < "$$p"; \
		done)
	touch $@
	echo "openthread is untarred"

$(APP)/.ot-cli_done: $(APP)/.untar
	echo "building ot-cli"
	@-[ -d $(APP)/build ] && $(RM) -r $(APP)/build ||:
	mkdir -p $(INSTALL_DIR)/lib/public/
	cd $(APP) && chmod +x make_brcm_ot-cli.sh && ./make_brcm_ot-cli.sh
	$(INSTALL) $(OPENTHREAD_BUILD_DIR)/ot-cli $(INSTALL_DIR)/bin
	touch $@

$(APP)/.ot-daemon_done: $(APP)/.untar $(APP)/.ot-cli_done
	echo "building ot-daemon"
	@-[ -d $(APP)/build ] && $(RM) -r $(APP)/build ||:
	mkdir -p $(INSTALL_DIR)/lib/public/
	cd $(APP) && chmod +x make_brcm_ot-daemon.sh && ./make_brcm_ot-daemon.sh
	$(INSTALL) $(OPENTHREAD_BUILD_DIR)/ot-daemon $(INSTALL_DIR)/bin
	$(INSTALL) $(OPENTHREAD_BUILD_DIR)/ot-ctl $(INSTALL_DIR)/bin
	touch $@

ot-cli: $(APP)/.ot-cli_done

ot-daemon: $(APP)/.ot-daemon_done

all: ot-cli ot-daemon

clean:
	@-[ -d $(APP) ] && $(RM) -r $(APP) ||:

clean_cli:
	@-[ $(APP)/.ot-cli_done ] && $(RM) $(APP)/.ot-cli_done ||:

clean_daemon:
	@-[ $(APP)/.ot-daemon_done ] && $(RM) $(APP)/.ot-daemon_done ||:

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i
