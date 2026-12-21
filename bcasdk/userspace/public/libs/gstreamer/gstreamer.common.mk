# =========================================================
# Shared GStreamer build and install root directories
# Used by all GStreamer-related Makefiles to copy build artifacts
# into the target filesystem.
# =========================================================

GST_PUBLIC  := $(BCM_FSBUILD_DIR)/public
GST_INSTALL := $(BCM_FSINSTALL_DIR)

define copy_if_exists_or_glob
	@sh -c '\
	if [ -d "$(1)" ]; then \
		echo "Copying directory: $(1) -> $(2)"; \
		mkdir -p "$(2)"; \
		cp -a "$(1)" "$(2)/"; \
	elif ls $(1) >/dev/null 2>&1; then \
		echo "Copying files: $(1) -> $(2)"; \
		mkdir -p "$(2)"; \
		for f in $(1); do \
			cp -a "$$f" "$(2)/"; \
		done; \
	else \
		echo "Skipping: $(1) does not exist"; \
	fi'
endef

define install_gst_component
	@echo "Installing component: $(1) -> $(2)"
	$(call copy_if_exists_or_glob,$(1),$(2))
endef

define generate_cross_conf
	@echo "Generating cross file $1..."
	@echo "[binaries]" > $1
	@echo "c = '$(CC)'" >> $1
	@echo "cpp = '$(CXX)'" >> $1
	@echo "ar = '$(AR)'" >> $1
	@echo "strip = '$(STRIP)'" >> $1
	@echo "pkg-config = '/usr/bin/pkg-config'" >> $1
	@echo "" >> $1
	@echo "[host_machine]" >> $1
	@echo "system = 'linux'" >> $1
	@echo "cpu_family = '$(USER_ARCH)'" >> $1
	@echo "cpu = '$(KERNEL_ARCH)'" >> $1
	@echo "endian = 'little'" >> $1
endef

