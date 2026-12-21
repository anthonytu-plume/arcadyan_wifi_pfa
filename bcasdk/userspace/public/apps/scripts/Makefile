# Apps build rules.

.PHONY: build dynamic install
build dynamic install: bin-install init-install rc3-install scripts-install inittab-install
.PHONY: clean
clean: bin-clean init-clean rc3-clean scripts-clean inittab-clean

CURR_DIR  := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

INIT :=
INITTAB :=
BIN :=
SCRIPTS :=
RC3 :=

ifneq ($(strip $(BRCM_PARTITION_CFG_FILE)),)
  RC3 := S30defaults
  RC3 += S29partitioncfg
  $(shell mkdir -p $(INSTALL_DIR)/local)
endif
RC3 += S49net-config

ifneq ($(strip $(BUILD_TC)),)
  RC3 += S49tc-config
endif

ifneq ($(strip $(BRCM_KERNEL_FTRACE)),)
  RC3 += S29trace
endif

$(info BRCM_DRIVER_LOG: $(BRCM_DRIVER_LOG))

ifeq ($(strip $(BRCM_DRIVER_LOG)),y) # true
  SCRIPTS += procbcmlog/bcmlog
endif

ifneq ($(strip $(BUILD_BDK_SYSTEM_MANAGEMENT)),)
  ifneq ($(strip $(BUILD_NF_TABLES)),)
    SCRIPTS += debug/reset_base_tables_chains
  endif
endif

BIN += bin/bcm_restoredefault
BIN += bin/mem_report.sh
BIN += bin/nft_bcm_trace.sh
ifeq ($(strip $(BUILD_OPENWRT_ZRAM)),)
  BIN += bin/zramcfg
endif

ifneq ($(strip $(BRCM_DRIVER_SPU)),)
  ifneq ($(strip $(BRCM_DRIVER_PKTFLOW)),)
    ifeq ($(filter-out 63158,$(BRCM_CHIP)),)
      BIN += bin/spu_blog_enable
    endif
  endif
endif

ifneq ($(strip $(BUILD_BRCM_CPEROUTER)),)
  BIN += bin/dump-mod-sections.sh
endif

ifeq ($(strip $(CONSOLE_SHELL_CONSOLED)),y)
  INITTAB := consoled/inittab
else
  INITTAB := console_shell/inittab
endif

.PHONY: init-install
init-install: $(INIT)
ifneq ($(INIT),)
	@echo "init-install: $^"
	@install -Dp $^ $(INSTALL_DIR)/etc/init.d
endif
.PHONY: init-clean
init-clean:
	for f in $(INIT); do rm -f $(INSTALL_DIR)/etc/init.d/$$f; done

.PHONY: inittab-install
inittab-install: $(INITTAB)
ifneq ($(INITTAB),)
	@echo "inittab-install: $^"
	@test -z "$^" || install -Dp $^ $(INSTALL_DIR)/etc/
endif
.PHONY: inittab-clean
inittab-clean:
	for f in $(INITTAB); do rm -f $(INSTALL_DIR)/etc/init.d/$$f; done

# RC3 names must match /^[KS][0-9][0-9]/
# Read partition config and insert it into init script
.PHONY: rc3-install
rc3-install:
ifneq ($(RC3),)
	mkdir -p $(INSTALL_DIR)/etc/init.d/
	mkdir -p $(INSTALL_DIR)/etc/rc3.d/
	@echo "rc3-install: $(RC3)"
	@for f in $(RC3); do \
	  f3=$${f:3}; \
	  case $$f3 in \
	    partitioncfg) \
	      rm -rf $(INSTALL_DIR)/etc/init.d/$$f3; \
	      filenames=$(BRCM_PARTITION_CFG_FILE); \
	      for i in $${filenames//,/ }; do \
	        echo "Looking for cfg file: $$i";\
	        if [ -e  $(PROFILE_DIR)/$$i ]; then CFG_FILE=$(PROFILE_DIR)/$$i; \
	        elif [ -e  $(TARGETS_DIR)/arch/$$i ]; then CFG_FILE=$(TARGETS_DIR)/arch/$$i; \
	        else echo "Error: Cant find partition config file: $$i!"; exit 1; fi; \
	        if [ -z "$$CFG_FILE_NAMES" ]; then CFG_FILE_NAMES="$$CFG_FILE"; \
	        else CFG_FILE_NAMES="$$CFG_FILE_NAMES,$$CFG_FILE"; fi; \
	      done; \
	      $(HOSTTOOLS_DIR)/scripts/parse_partition_cfg.pl $$CFG_FILE_NAMES init/$$f3 $(INSTALL_DIR)/etc/init.d/$$f3; \
	      if [ ! -e $(INSTALL_DIR)/etc/init.d/$$f3 ]; then exit 1; fi; \
	      ;; \
	    *) \
	      cat init/$$f3 > $(INSTALL_DIR)/etc/init.d/$$f3; \
	  esac; \
	  chmod +x $(INSTALL_DIR)/etc/init.d/$$f3; ln -fs ../init.d/$$f3 $(INSTALL_DIR)/etc/rc3.d/$$f; \
	done
endif
.PHONY: rc3-clean
rc3-clean:
	for f in $(RC3); do rm -f $(INSTALL_DIR)/etc/rc3.d/$$f; done

.PHONY: bin-install
bin-install: $(BIN)
ifneq ($(BIN),)
	@echo "bin-install: $(BIN)"
	@test -z "$(BIN)" || mkdir -p $(INSTALL_DIR)/bin && \
	for f in $(BIN); do \
	  if [ -f "$$f" ]; then \
	    echo "Installing: $$f"; \
	    install -p "$$f" $(INSTALL_DIR)/bin/; \
	  elif [ -d "$$f" ]; then \
	    echo "Skipping directory: $$f"; \
	  else \
	    echo "Warning: $$f not found - skipping installation"; \
	  fi; \
	done
endif
.PHONY: bin-clean
bin-clean: $(BIN)
	for f in $(BIN); do rm -f $(INSTALL_DIR)/bin/$$f; done

.PHONY: scripts-install
scripts-install: $(SCRIPTS)
ifneq ($(SCRIPTS),)
	@echo "scripts-install: $(SCRIPTS)"
	test -z "$(SCRIPTS)" || install -d $(INSTALL_DIR)/opt/scripts/ && install $(SCRIPTS) $(INSTALL_DIR)/opt/scripts/
endif
.PHONY: scripts-clean
	for f in $(SCRIPTS); do rm -f $(INSTALL_DIR)/opt/scripts/$$f; done
