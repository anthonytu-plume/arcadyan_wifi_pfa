build dynamic install: bin-install scripts-install
clean:                 bin-clean scripts-clean

CURR_DIR  := $(shell pwd)
BUILD_DIR := $(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR := $(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))

include $(BUILD_DIR)/make.common

# Currently handles only bin
BIN:=

# Add pciectl if PCIe driver is enabled
ifneq ($(strip $(BRCM_DRIVER_PCI)),)
BIN:=
SCRIPTS:= pciectl
endif

all: install

bin-install: ${BIN}
	@echo "pcie bin-install: ${BIN}"
	@test -z "${BIN}" || install -Dp ${BIN} ${INSTALL_DIR}/bin

bin-clean: ${BIN}
	for f in ${BIN}; do rm -f ${INSTALL_DIR}/bin/$$f; done

scripts-install: ${SCRIPTS}
	@echo "pcie scripts-install: ${SCRIPTS}"
	@test -z "${SCRIPTS}" || for f in ${SCRIPTS}; do install -DTp $${f}.sh ${INSTALL_DIR}/bin/$$f; done

scripts-clean: ${SCRIPTS}
	for f in ${SCRIPTS}; do rm -f ${INSTALL_DIR}/bin/$$f; rm -f $$f; done

.PHONY: build dynamic install clean bin-install bin-clean scripts-install scripts-clean
