EXE	:= qoed
SAVED	:= $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

name	:= $(lastword $(MAKEFILE_LIST))
mdir	:= $(realpath $(dir $(name)))

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)
include $(mdir)/Makefile.fullsrc
else
$(EXE): $(SAVED)
	@echo " COPY     $@"
	$(Q)cat $< > $@
endif

HEADERS_TO_INSTALL := $(addprefix $(HEADER_INSTALL_DIR)/,$(HEADERS_TO_INSTALL))

$(HEADER_INSTALL_DIR)/%.h: include/%.h
	@echo " INSTALL $@"
	$(Q)mkdir -p $(dir $@)
	$(Q)install -p -m 644 -t $(dir $@) $<

$(EXE_INSTALL_DIR)/$(EXE): $(EXE)
	@echo " INSTALL  $@"
	$(Q)mkdir -p $(dir $@)
	$(Q)install -p -m 755 -t $(dir $@) $^

install: $(EXE_INSTALL_DIR)/$(EXE) $(HEADERS_TO_INSTALL) ;

clean:
	$(Q)rm -f *.d *.o $(EXE)
	$(Q)rm -f $(EXE_INSTALL_DIR)/$(EXE)
	$(QO)rm -f $(HEADERS_TO_INSTALL)
