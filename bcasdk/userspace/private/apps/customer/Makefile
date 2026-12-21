
all dynamic install:
clean:

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


#################### section start ####################
## In most cases, you only need to modify this section.

ifneq ($(strip $(BUILD_VENDOR_CTC)),)
CUSTOMER_APP_DIRS += chipspec
SCRIPTS_BIN := $(wildcard scripts/*.sh)
endif

#################### section end   ####################

all dynamic install: $(CUSTOMER_APP_DIRS) scripts-install

clean: ACTION = clean
clean: $(CUSTOMER_APP_DIRS) scripts-clean

.PHONY: $(CUSTOMER_APP_DIRS) scripts-install scripts-clean

$(CUSTOMER_APP_DIRS):
	if [ -e $@ ]; then \
	  $(MAKE) -C $@ $(ACTION); \
	fi;

scripts-install: $(SCRIPTS_BIN)
ifneq ($(SCRIPTS_BIN),)
	@echo "scripts-install: $(SCRIPTS_BIN)"
	@mkdir -p $(INSTALL_DIR)/bin
	@for f in $(SCRIPTS_BIN); do \
	  if [ -f "$$f" ]; then \
	    echo "Installing: $$f"; \
	    install -m 755 -p "$$f" $(INSTALL_DIR)/bin/; \
	  elif [ -d "$$f" ]; then \
	    echo "Skipping directory: $$f"; \
	  else \
	    echo "Warning: $$f not found - skipping installation"; \
	  fi; \
	done
endif

scripts-clean:
ifneq ($(SCRIPTS_BIN),)
	for f in $(SCRIPTS_BIN); do rm -f $(INSTALL_DIR)/bin/$$(basename $$f); done
endif

