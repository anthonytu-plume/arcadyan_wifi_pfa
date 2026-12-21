ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

else

all: install

install:

save_binaries:

delete_source:

endif

clean:
ifneq ($(wildcard $(BUILD_BVOICE_DIR)),)
	-$(MAKE) -C $(BUILD_BVOICE_DIR) clean
endif
	rm -rf $(BUILD_BVOICE_DIR) aarch64 docs sample
