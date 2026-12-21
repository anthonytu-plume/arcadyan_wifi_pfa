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
bin_PROGRAMS = cutest_epon_hal

cutest_epon_hal_SOURCES = main.c suite_epon.c
cutest_epon_hal_LDFLAGS = -ldl -rdynamic -lcutest -lcms_msg -lpthread -lbcm_util -lcms_core \
    -lmdm_cbk_epon -lbcm_generic_hal -lbcm_generic_epon_hal -leponctl \
    -lhal_epon -lbcm_comp_md -lmdm_cli -lframework_cli
