LIB   := libxtmctl.so

SAVED := $(LIB)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(LIB)


# Set VPATH because we want to compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(LIB): $(SAVED)
	cat $< > $@

clean:
	rm -f *.d *.o $(LIB)
	rm -f $(LIB_INSTALL_DIR)/$(LIB)
	rm -f $(LIB_INSTALL_DIR)/libatmctl.so

endif


install: all
	mkdir -p $(LIB_INSTALL_DIR)
	install -p -m 755 -t $(LIB_INSTALL_DIR) $(LIB)
	ln -sf $(LIB) $(LIB_INSTALL_DIR)/libatmctl.so
