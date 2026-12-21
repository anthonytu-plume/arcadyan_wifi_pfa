LIB := libeponsdk.so

SAVED := $(LIB)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(LIB)

name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))

# Set VPATH so we can compile in a seperate dir than source.
VPATH=$(mdir)

ifneq ($(findstring DPOE_OAM_BUILD, $(CMS_COMPILE_FLAGS)),)
dpoe_install:
	mkdir -p $(INSTALL_DIR)/etc/X509
	install $(mdir)/oamprocess/App/DpoeAuth/X509/certificate.default $(INSTALL_DIR)/etc/X509/certificate
	install $(mdir)/oamprocess/App/DpoeAuth/X509/certificatehost.default $(INSTALL_DIR)/etc/X509/certificatehost
	install $(mdir)/oamprocess/App/DpoeAuth/X509/rsakey.default $(INSTALL_DIR)/etc/X509/rsakey
else
dpoe_install:
	@echo "Skipping DPoE authentication and scripts install (not configured)"
endif

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)
include $(mdir)/Makefile.fullsrc
else
$(LIB): $(SAVED)
	cat $< > $@
save_binaries:
delete_source:

clean:
	rm -f *.d *.o $(LIB)
	rm -f $(LIB_INSTALL_DIR)/$(LIB)
endif


install: all dpoe_install
	mkdir -p $(LIB_INSTALL_DIR)
	install -p -m 755 -t $(LIB_INSTALL_DIR) $(LIB)
