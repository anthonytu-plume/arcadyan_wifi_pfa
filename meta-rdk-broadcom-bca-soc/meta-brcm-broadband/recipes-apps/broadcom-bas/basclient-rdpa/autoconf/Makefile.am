#============================================================================
# Copyright (c) 2025 Broadcom. All rights reserved.
#============================================================================
#
AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

AM_CPPFLAGS = -Wall -Werror

ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu


EXTRA_DIST = ../make.proj_flags
# Include it only at make time (not at automake parsing time)
-include $(top_srcdir)/../make.proj_flags
AM_CFLAGS += $(PROJ_DEFS)

bin_PROGRAMS = rdd_rdpa

rdd_rdpa_SOURCES = bas_rdpa.c rdpa_event.c rdpa_main.c rdpa_telemetry.c
rdd_rdpa_LDFLAGS = -rdynamic
rdd_rdpa_LDADD = -ldl -lrdd-client -lcjson -luv -luriparser
rdd_rdpa_LDADD += -lm -lsys_util -lbcm_util -lgen_util -lbdmf
