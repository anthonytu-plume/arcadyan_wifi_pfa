SDEI_ENTRY_START      := 0
SDEI_ENTRY_END        := 0
PSCI_SECONDARY_ENTRY  := 0
PSCI_CPU_RESUME       := 0

ifneq ("$(wildcard $(KERNEL_DIR)/vmlinux)","")
SDEI_ENTRY_START     := $(shell addr=$$($(CROSS_COMPILE)nm $(KERNEL_DIR)/vmlinux | awk '/__entry_tramp_text_start/ {print $$1}'); printf "0x%x" $$(( 0x$$addr & 0xFFFFFFF )) )
SDEI_ENTRY_END       := $(shell addr=$$($(CROSS_COMPILE)nm $(KERNEL_DIR)/vmlinux | awk '/__entry_tramp_text_end/ {print $$1}'); printf "0x%x" $$(( 0x$$addr & 0xFFFFFFF )) )

ifeq ($(strip $(KERNEL_ARCH)),aarch64)
PSCI_SECONDARY_ENTRY := $(shell addr=$$($(CROSS_COMPILE)nm $(KERNEL_DIR)/vmlinux | awk '$$3 == "secondary_entry" {print $$1}'); printf "0x%x" $$(( 0x$$addr & 0xFFFFFFF )) )
else
PSCI_SECONDARY_ENTRY := $(shell addr=$$($(CROSS_COMPILE)nm $(KERNEL_DIR)/vmlinux | awk '$$3 == "secondary_startup" {print $$1}'); printf "0x%x" $$(( 0x$$addr & 0xFFFFFFF )) )
endif
PSCI_CPU_RESUME      := $(shell addr=$$($(CROSS_COMPILE)nm $(KERNEL_DIR)/vmlinux | awk '$$3 == "cpu_resume" {print $$1}'); printf "0x%x" $$(( 0x$$addr & 0xFFFFFFF )) )
endif

$(shell printf '#define SDEI_ENTRY_START %s\n#define SDEI_ENTRY_END %s\n' \
	"$(SDEI_ENTRY_START)" "$(SDEI_ENTRY_END)" > $(KERNEL_DIR)/include/dt-bindings/firmware/sdei_entry.h)

$(shell printf '#define PSCI_SECONDARY_ENTRY %s\n#define PSCI_CPU_RESUME %s\n' \
        "$(PSCI_SECONDARY_ENTRY)" "$(PSCI_CPU_RESUME)" > $(KERNEL_DIR)/include/dt-bindings/firmware/psci_entry.h)


dts-dirs += $(CONFIG_BCM_CHIP_NUMBER)
dts-dirs += overlays

subdir-y	+= $(dts-dirs)

