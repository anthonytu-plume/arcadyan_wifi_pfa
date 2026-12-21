EXE := exampleEE3

SAVED := $(EXE)_$(PROFILE_ARCH_PREBUILT).shipped

all: $(EXE)

# Set VPATH so we can compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)

ifneq ($(wildcard $(mdir)/Makefile.fullsrc),)

include $(mdir)/Makefile.fullsrc

else

$(EXE): $(SAVED)
	cat $< > $@

endif

clean:
	rm -f *.o *.d $(EXE)