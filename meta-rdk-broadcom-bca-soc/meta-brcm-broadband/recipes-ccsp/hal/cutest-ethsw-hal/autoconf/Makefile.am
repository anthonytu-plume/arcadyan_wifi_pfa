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
bin_PROGRAMS = cutest_ethsw_hal

cutest_ethsw_hal_SOURCES = main.c suite_ethsw.c
cutest_ethsw_hal_LDFLAGS = -ldl -rdynamic -lcutest -lhal_ethsw -lethctl -lethswctl -lbcm_util -lsys_util -lbcm_flashutil -lbcm_boardctl -lgen_util -lpthread -lbridgeutil -lcms_util

