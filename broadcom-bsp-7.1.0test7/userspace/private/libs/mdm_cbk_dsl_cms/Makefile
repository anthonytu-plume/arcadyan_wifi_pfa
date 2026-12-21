LIB := libmdm_cbk_dsl.so

SAVED := $(LIB)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(LIB)


ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

install: all

else

$(LIB): $(SAVED)
	cat $< > $@

install: all
	mkdir -p $(LIB_INSTALL_DIR)
	install -p -m 755 -t $(LIB_INSTALL_DIR) $(LIB)

endif


clean:
	rm -f *.d *.o $(LIB)
	rm -f $(LIB_INSTALL_DIR)/$(LIB)
