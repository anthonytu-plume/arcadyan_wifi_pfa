#============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
#============================================================================
#
AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

AM_CPPFLAGS = -Wall -Werror
ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu
bin_PROGRAMS = cutest_platform_hal

cutest_platform_hal_SOURCES = main.c suite_platform.c
cutest_platform_hal_LDFLAGS = -ldl -rdynamic -lcutest -lhal_platform -lethctl -lethswctl -lbcm_util -lsys_util -lbcm_flashutil -lbcm_boardctl -lgen_util -lpthread -lbridgeutil -lcms_util

