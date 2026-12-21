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
bin_PROGRAMS = json_hal_server_voice

json_hal_server_voice_SOURCES = json_hal_server_voice.c
json_hal_server_voice_LDFLAGS = -ldl -rdynamic -ljson_hal_server_glue -lbcm_voice_hal -lmdm_cbk_voice -lbcm_util -lsys_util -ljson-c -lcms_util \
                                -lcms_core -lbcm_comp_md -lbcm_generic_hal

