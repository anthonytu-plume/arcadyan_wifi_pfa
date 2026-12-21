LIB := oal.a

FULL_SOURCE_OBJS = KissFft.o SeltBldProfileDep.o
BINARY_ONLY_OBJS = seltctl.o SeltUtils.o SeltAfeCalibration.o
OBJS = $(FULL_SOURCE_OBJS) $(BINARY_ONLY_OBJS)


# Note that FloatUtil.h, SeltAfeCalibration.h and SeltUtils.h are also
# marked as RED.  Do not release to customers.  See dorel963xx.


all: $(LIB)

$(LIB): $(OBJS)
	$(AR) -rcs $@ $(OBJS)

clean:
	rm -f *.o *.d $(LIB)


# Set VPATH because we want to compile in a seperate dir than source.
name := $(lastword $(MAKEFILE_LIST))
mdir := $(realpath $(dir $(name)))
VPATH=$(mdir)


# Generate and use dependencies.
CFLAGS += -MD
-include $(FULL_SOURCE_OBJS:.o=.d)

HAVESRC= $(wildcard $(mdir)/seltctl.c)

ifeq ($(strip $(HAVESRC)),)

seltctl.o: seltctl.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

SeltUtils.o: SeltUtils.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

SeltAfeCalibration.o: SeltAfeCalibration.o.$(PROFILE_ARCH_PREBUILT).save
	cat $< >$@

else

-include $(BINARY_ONLY_OBJS:.o=.d)

endif
