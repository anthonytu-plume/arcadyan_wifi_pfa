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

bin_PROGRAMS = rdd_gpon

rdd_gpon_SOURCES = gpon_main.c bas_gpon.c gpon_telemetry.c gpon_event.c optTrx_event.c gpon_ubm.c bas_omci.c
rdd_gpon_LDFLAGS = -rdynamic -pthread
rdd_gpon_LDADD = -ldl -lrdd-client -lcjson -luv -luriparser
rdd_gpon_LDADD += -lm -lgponctl -lsys_util -lbcm_util -lgen_util -lcms_util -lomciutil -lbcmipc

