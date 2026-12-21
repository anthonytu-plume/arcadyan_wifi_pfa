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
bin_PROGRAMS = json_hal_server_gpon

json_hal_server_gpon_SOURCES = json_hal_server_gpon.c
json_hal_server_gpon_LDFLAGS = -ldl -rdynamic -lbcm_generic_gpon_hal -ljson_hal_server_glue -ljson_hal_server -lbcm_util -lbcm_comp_md -lcms_core

