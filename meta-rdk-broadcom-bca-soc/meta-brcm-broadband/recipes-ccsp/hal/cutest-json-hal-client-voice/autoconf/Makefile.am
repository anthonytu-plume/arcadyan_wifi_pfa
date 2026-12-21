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
bin_PROGRAMS = cutest_json_hal_client_voice

cutest_json_hal_client_voice_SOURCES = main.c suite_json_hal_client_voice.c
cutest_json_hal_client_voice_LDFLAGS = -ldl -rdynamic -lcutest -ljson_hal_client -ljson-c -lcms_msg -lpthread -lbcm_util

