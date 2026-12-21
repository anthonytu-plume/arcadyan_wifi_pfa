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

bin_PROGRAMS = rdd_epon

rdd_epon_SOURCES = epon_main.c bas_epon.c epon_telemetry.c epon_event.c optTrx_event.c
rdd_epon_CFLAGS = $(PTHREAD_CFLAGS)
rdd_epon_LDFLAGS = $(PTHREAD_CFLAGS)
rdd_epon_LDADD = -lrdd-client -lcjson -luv -luriparser $(PTHREAD_LIBS) -lm
rdd_epon_LDADD += -leponctl -lsys_util -lbcm_util -lgen_util

