EXE	:= qoectl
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

$(EXE_INSTALL_DIR)/$(EXE): $(EXE)
	@echo " INSTALL  $@"
	$(Q)mkdir -p $(dir $@)
	$(Q)install -p -m 755 -t $(dir $@) $^

install: $(EXE_INSTALL_DIR)/$(EXE) ;

clean:
	$(Q)rm -f *.d *.o $(EXE)
	$(Q)rm -f $(EXE_INSTALL_DIR)/$(EXE)
