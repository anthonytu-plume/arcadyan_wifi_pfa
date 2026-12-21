CUR_DIR := $(srctree)/drivers/net/bcmbca/phy/port_macro/phymod

# Standard global compiler flags
ccflags-y += -DPHYMOD_SUPPORT -DPHYMOD_INCLUDE_CUSTOM_CONFIG
ccflags-y += -fno-builtin -fno-tree-loop-distribute-patterns
ccflags-y += -I$(CUR_DIR) -I$(CUR_DIR)/include -I$(CUR_DIR)/chip -I$(CUR_DIR)/chip/merlin7/tier1 -I$(CUR_DIR)/chip/blackhawk7_l8p2/tier1
ccflags-y += -fno-stack-protector

# Force position independent execution optimization paths
ccflags-y += -fPIC -fPIE -pie

# Define guard isolating target payload preprocessor macros
ccflags-y += -DCOMPILING_PHYMOD_BIN

# Force source files to inject table tracking header maps
ccflags-y += -include $(CUR_DIR)/phymod_jump_table.h
ccflags-y += -fvisibility=hidden -Wno-unused-variable -Wno-unused-value

# Dynamically collect all implementation source files
PHYMOD_SRCS    := $(shell cd $(CUR_DIR) && find . -type f -name '*.c')
phymod-objs    := $(patsubst %.c,%.o,$(PHYMOD_SRCS))
PHYMOD_SUBDIRS := $(sort $(foreach obj,$(phymod-objs),$(dir $(obj))))

# Intercept foundational Kbuild execution path
__build: $(obj)/phymod.bin

# Execution logic blocks packaging the target binaries
$(obj)/phymod.bin:
	# Create payload output subfolder skeletons
	$(Q)for dir in $(PHYMOD_SUBDIRS); do \
		mkdir -p $(obj)/$$dir; \
	done

# Compile internal payload source targets natively
	$(Q)for src_file in $(PHYMOD_SRCS); do \
		echo "    CC      $(obj)/$${src_file%.c}.o"; \
		$(CC) $(filter-out -fno-pic -fno-pie,$(c_flags)) -c -o $(obj)/$${src_file%.c}.o $(CUR_DIR)/$${src_file} || exit 1; \
	done

# Preprocess the linker script template so it shares the GOT cookie constants
# defined in phymod_got_cookie.h with phymod_interface_export.c
	@echo "===================================================="
	@echo " Preprocessing Phymod Linker Script"
	@echo "===================================================="
	$(Q)$(CPP) -D__ASSEMBLY__ -x assembler-with-cpp -std=c99 -P \
		-I$(CUR_DIR) -o $(obj)/phymod.lds $(CUR_DIR)/phymod.lds.S

# Link objects natively into a flat static block using a custom linker script
	@echo "===================================================="
	@echo " Linking Isolated Position-Independent Phymod Layout"
	@echo "===================================================="
	$(Q)$(LD) $(KBUILD_LDFLAGS) -Bstatic -T $(obj)/phymod.lds --gc-sections \
		-e phymod_isolated_lib_init \
		-o $(obj)/phymod.elf $(addprefix $(obj)/,$(phymod-objs))

# Fortified build-time constraint validating BSS segment size against host allocation limits
	$(Q)end_hex=$$($(NM) $(obj)/phymod.elf | grep -w __bss_end | cut -d' ' -f1); \
	start_hex=$$($(NM) $(obj)/phymod.elf | grep -w __bss_start | cut -d' ' -f1); \
	bss_size=$$((0x$$end_hex - 0x$$start_hex)); \
	if [ $$bss_size -gt 65536 ]; then \
		echo "===================================================="; \
		echo " FATAL BUILD ERROR: Phymod BSS allocation failure"; \
		echo " Current BSS footprint ($$bss_size bytes) exceeds the 64KB safety headroom limit"; \
		echo "===================================================="; \
		exit 1; \
	fi

# Extract raw machine instructions into the final payload destination
	@echo "===================================================="
	@echo " Extracting Standalone Raw Firmware Blob: $@"
	@echo "===================================================="
	$(Q)if [ -n "$(OBJCOPY)" ]; then \
		$(OBJCOPY) -O binary -S $(obj)/phymod.elf $@; \
	else \
		$(CROSS_COMPILE)objcopy -O binary -S $(obj)/phymod.elf $@; \
	fi
