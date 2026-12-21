#
# Linux WBD hld Makefile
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
# <<Broadcom-WL-IPTag/Open:>>
#
# $Id: Makefile 821275 2023-02-07 05:38:38Z $
#

CFLAGS += -I. -I$(TOP)/shared -I$(SRCBASE)/../components/proto/include \
	 -I$(SRCBASE)/../components/opensource/jsonc \
	 -I$(BCM_FSBUILD_DIR)/public/include/json-c \
	 -I$(SRCBASE)/include
CFLAGS	+= -O2 -g -Wall -Werror -fPIC
LDFLAGS += -L.
LDFLAGS += -L$(SRCBASE)/../components/opensource/jsonc/installbin/lib

PREBUILTDIR = ../prebuilt
LIB = libwbdhld.so
SOURCES = wbd_hld_control.c
LIBOBJS = $(SOURCES:.c=.o)
ifeq ($(CM_BUILDROOT),)
TARGET = wb_hld_demo
else
override TARGET = wb_hld_demo
endif # CM_BUILDROOT
OBJS = wbd_hld.o bcmstdlib_s.o
LDFLAGS += -ljson-c
LDFLAGS += -L$(BCM_FSBUILD_DIR)/public/lib

ifeq ($(BUILD_ASAN), y)
CFLAGS := $(filter-out -O% -g% -s, $(CFLAGS)) -Og -g3
endif

vpath %.c $(SRCBASE)/shared

all: $(LIB) $(TARGET)

install: all
	install -m 755 $(TARGET) $(LIB) $(PREBUILTDIR)

clean:
	rm -f *.o *.so $(LIB) $(TARGET)

$(LIB): $(LIBOBJS)
	$(CC) -shared -o $(LIB) $(LIBOBJS)

$(TARGET): $(OBJS) $(LIB)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@
