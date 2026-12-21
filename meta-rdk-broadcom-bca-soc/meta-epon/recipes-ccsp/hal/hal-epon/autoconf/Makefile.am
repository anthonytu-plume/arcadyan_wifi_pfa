#============================================================================
# Copyright (c) 2026 Broadcom. All rights reserved.
#============================================================================
#
AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

AM_CPPFLAGS = -Wall -Werror
ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu
lib_LTLIBRARIES = libhal_epon.la

libhal_epon_la_SOURCES = epon_hal.c
libhal_epon_la_LDFLAGS = -lbcm_comp_md \
    -lbcm_util -lsys_util -lgen_util -lbcm_boardctl -lcms_util \
    -lbcm_generic_epon_hal -leponctl -lvlansubif-linux_std -lbcm_generic_hal

