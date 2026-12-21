
all dynamic install: cpall_xdsl
	@echo executing private Makefile

.PHONY: all clean dynamic install

clean: generic_clean clean_xdsl

#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

WEBS_DIR := $(BCM_FSINSTALL_DIR)/webs
WEBS_LIB_DIR := $(WEBS_DIR)/lib
WEBS_LIB_PUBLIC_DIR := $(WEBS_LIB_DIR)/public
WEBS_LIB_PRIVATE_DIR := $(WEBS_LIB_DIR)/private

# minify doesn't work on the js files in xdsl folder, need to investigate why
# for now just copying over
#$(eval $(call CREATE_WEB_TRG, cpall_xdsl, xdsl, $(WEBS_LIB_PRIVATE_DIR)/xdsl, staging_xdsl, minimized_xdsl.tar, *.js))

.PHONY: cpall_xdsl clean_xdsl
ifeq "$(BRCM_DSL_PHY_BAS)" "y"
cpall_xdsl:
	@mkdir -p $(WEBS_LIB_PRIVATE_DIR)/xdsl
	@$(INSTALL) -D -m 664 -t $(WEBS_LIB_PRIVATE_DIR)/xdsl xdsl/*.js

clean_xdsl:
	rm -rf $(WEBS_LIB_PRIVATE_DIR)/xdsl
endif
