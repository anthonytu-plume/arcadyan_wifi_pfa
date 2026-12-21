ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

else

all: install

install:

save_binaries:

delete_source:

endif

clean:
ifneq ($(wildcard $(BUILD_BHOME_DIR)),)
	-$(MAKE) -C $(BUILD_BHOME_DIR) clean
endif

