# Common build rules for emf, igs modules.
#
# Copyright (C) 2026, Broadcom. All Rights Reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose with or without fee is hereby granted, provided that the above
# copyright notice and this permission notice appear in all copies.
#
# THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
# WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
# SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
# WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
# OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
# CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
#
#
# <<Broadcom-WL-IPTag/Dual>>

_this_mk := $(abspath $(lastword $(MAKEFILE_LIST)))
WLAN_TreeBaseA := $(subst \,/,$(realpath $(dir \
  $(lastword $(MAKEFILE_LIST)))../../..))
include $(dir $(_this_mk))../../bcmutils/make/utils.mk
$(call .bcmstd1)

JOBS := 4

# Root name for object dir - could be just a prefix, could be a directory.
ObjPfx := obj-

# Export these values so they can be used by scripts or nmake/pmake makefiles.
export WLAN_TreeBaseA

# We may eventually remove this and require an
# explicit absolute-vs-relative choice.
export WLAN_TreeBase := $(WLAN_TreeBaseA)

# For compatibility, due to the prevalence of $(SRCBASE)
WLAN_SrcBaseA := $(WLAN_TreeBaseA)/components

BCM_KVERSIONSTRING := $(word 1,$(subst -,$(space),$(LINUXVER)))
export KBUILD_EXTRA_SYMBOLS := \
  $(WLAN_SrcBaseA)/router/emf/emf/$(ObjPfx)emf-$(LINUXVER)/Module.symvers

# Basic options, include current obj dir for wl driver config file.
DFLAGS := -DLINUX

DFLAGS += -DSRCBASE=\"$(WLAN_SrcBaseA)\" -DBCMDRIVER

ifneq (arm64,$(ARCH))
  DFLAGS += -D__LINUX_ARM_ARCH__=7 -march=armv7-a
  CFLAGS += -D__ARM_ARCH_7A__
endif

ifeq ($(CONFIG_STBAP),y)
  DFLAGS += -DSTBLINUX=1
  CFLAGS += -O2
endif # CONFIG_STBAP

IFLAGS :=
IFLAGS += -I$(LINUXDIR)/include

IFLAGS += -I$(LINUXDIR)/include/uapi
IFLAGS += -I$(LINUXDIR)/include/generated/uapi

IFLAGS += -include $(LINUXDIR)/include/linux/kconfig.h

LINUXDIR_INC_BASE := $(LINUXDIR)/arch/$(WLARCH)

IFLAGS += -I$(LINUXDIR_INC_BASE)/include
IFLAGS += -I$(LINUXDIR_INC_BASE)/include/generated

IFLAGS += -I$(LINUXDIR_INC_BASE)/include/uapi
IFLAGS += -I$(LINUXDIR_INC_BASE)/include/generated/uapi

IFLAGS += -I$(LINUXDIR_INC_BASE)/include/asm/mach-brcmstb
IFLAGS += -I$(LINUXDIR_INC_BASE)/include/asm/mach-generic

# Global include/source path.
WLAN_StdSrcDirs := src/shared src/bcmcrypto
WLAN_StdIncDirs := src/include components/proto/include src/common/include \
  src/common/include/devctrl_if components/router/bcmdrv/include/emf/igs/ \
  components/router/bcmdrv/include/emf/emf/

WLAN_SrcIncDirs := src/shared src/bcmcrypto

export WLAN_StdIncDirsA	:= $(addprefix $(WLAN_TreeBaseA)/,$(WLAN_StdIncDirs))
export WLAN_StdIncPathA	:= $(addprefix -I,$(WLAN_StdIncDirsA))

IFLAGS += -I.
IFLAGS += $(WLAN_ComponentIncPathA)
IFLAGS += -I$(WLAN_SrcBaseA)/include
IFLAGS += -I$(WLAN_SrcBaseA)/shared
IFLAGS += -I$(WLAN_SrcBaseA)/../src/shared
IFLAGS += -I$(WLAN_SrcBaseA)/shared/bcmwifi/include
IFLAGS += -I$(WLAN_SrcBaseA)/include/emf/emf
IFLAGS += -I$(WLAN_SrcBaseA)/include/emf/igs
IFLAGS += -I$(WLAN_SrcBaseA)/router/emf/$(TARGET)
IFLAGS += -I$(WLAN_SrcBaseA)/router/bcmdrv/include
IFLAGS += $(WLAN_StdIncPathA)

WFLAGS := \
  -Wall -Wstrict-prototypes -Werror -Wno-unused-local-typedefs \
  -Wno-unused-variable -Wno-unused-function -Wno-unused-but-set-variable \
  -Wno-implicit-function-declaration -Wframe-larger-than=2048

LDFLAGS := -r

MODULES := $(TARGET).o
KMODULES := $(TARGET).ko

###########################################################
# (TARGET) specified, determine OBJDIR and WLCONFS
###########################################################

# Directory name includes target.
OBJDIR := $(ObjPfx)$(TARGET)-$(LINUXVER)

CROSS_COMPILE ?= arm-linux-

# CROSS_COMPILE was decided by arch
CC := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
NM := $(CROSS_COMPILE)nm
OBJCOPY := $(CROSS_COMPILE)objcopy
STRIP := $(CROSS_COMPILE)strip

OBJS := $(CFILES:.c=.o)

# Add our custom CFLAGS
CFLAGS += $(DFLAGS) $(IFLAGS) $(WFLAGS)

CFLAGS += -D__KERNEL__

export WLCFLAGS := $(CFLAGS) -I$(CURDIR)
export WLOFILES := $(OBJS)

# Local.
builddir := $(call .stdd,$(STB_BUILDDIR))
objs := $(addprefix $(builddir),$(OBJS))
objdir := $(builddir)$(OBJDIR)
$(call .generate_mkdir_rules,$(builddir) $(objdir))
# Component name for progress messages.
stb_c := $(TARGET)

########################################################
# TARGET is one of completed $(TARGETS)
########################################################

TARGETS:
	+$(MAKE) objdir

.PHONY: objdir
objdir: | $(objdir)
	# kernel-mode driver target requested.
	# Build modules.
	+$(strip $(MAKE) --directory=$(objdir) $(if $(JOBS),--jobs=$(JOBS)) \
	  --makefile=$(WLAN_SrcBaseA)/router/emf/$(TARGET)/Makefile \
	  INOBJDIR=true modules)

# Show compiler version for the current target build.
.PHONY: showenv
showenv:
	@$(strip echo CC=$(CC), ver=$$($(CC) -dumpversion) \
	  host=$$(hostname) processor=$$(uname -m))

.PHONY: modules
modules: $(objs)
	test -r ./Makefile || \
	  ln -s $(WLAN_SrcBaseA)/router/emf/$(TARGET)/makefile.stb ./Makefile
	$(strip $(MAKE) --directory=$(LINUXDIR) M=$(CURDIR) \
	  $(if $(VERBOSE),V=1) KBUILD_EXTRA_SYMBOLS=$(KBUILD_EXTRA_SYMBOLS) \
	  modules 2>&1 | tee $(builddir),BUILD_LOG)
# For most module builds (except for usermode and sdio) exit on
# undefined symbols as driver will not be useable anyway

.%.c.preprocessor: %.c
	$(CC) -E -C $(CFLAGS) $< > $@

vpath %.c $(addprefix \
  $(WLAN_SrcBaseA)/,emf/$(TARGET) router/emf/$(TARGET) ../src/shared)

$(builddir)%.o: %.c
	$(call .nv_progress,CC,$(stb_c))
	$(strip \
	  $(if $(filter-out $(addprefix %/,$(GENERATED_SOURCES)),$(<F)),test \
	    -r $(<F) || ln -s $< .) \
	  $(if $(findstring wluser,$(TARGET)), && $(CC) $(call \
	    .ccline,$(CFLAGS) -g -c -MMD -MP -o $@ $(<F))))

.PRECIOUS: $(objs:%.o=%.d)
$(call .include,$(objs:%.o=%.d),-)

%.o: %.o_shipped
	test -r ./$(<F) || ln -s $< .

.PHONY: clean
clean:
ifeq ($(filter %/,$(ObjPfx)),)
	$(RM) -r $(ObjPfx)*
else
	$(RM) -r $(ObjPfx)
endif

-include $(wildcard .*.depend)

.PHONY: $(TARGETS:%=%-$(LINUXVER))

# This comment block must stay at the bottom of the file.
# Local Variables:
# mode: makefile-gmake
# fill-column: 80
# End:
#
# vim: filetype=make sw=2 tw=80 cc=+1 noet
