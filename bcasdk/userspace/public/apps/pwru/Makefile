

all dynamic install: conditional_build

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
APP=pwru
.PHONY: conditional_build 

ifneq ($(strip $(BRCM_BUILD_PWRU)),)
conditional_build: $(INSTALL_DIR)/bin/$(APP)
else 
conditional_build: sanity_check
	@echo "skipping $(APP) (not configured)"
endif


$(INSTALL_DIR)/bin/$(APP): 
	$(INSTALL) -m 755 ./pwru  $(INSTALL_DIR)/bin/.

clean:
	rm -f $(INSTALL_DIR)/bin/pwru
