/******************************************************************************
 * Copyright (c) 2008-2021 by Skyworks Solutions,Inc.
 *
 * $Id: vdaa_api_config.h 10131 2021-11-10 23:53:58Z zajerkn@ad.skynet $
 *
 * This file contains proprietary information.
 * No dissemination allowed without prior written permission from
 * Skyworks Solutions,Inc.
 *
 * File Description:
 * This header file configures certain build options for the VDAA API's and
 * demos.
 */

#ifndef VDAA_API_CFG_H
#define VDAA_API_CFG_H

/* #define DISABLE_MALLOC */
/* #define DISABLE_VDAA_RING_DETECT_SETUP */
/* #define DISABLE_VDAA_AUDIO_GAIN_SETUP */
/* #define DISABLE_VDAA_PCM_SETUP */
/* #define DISABLE_VDAA_COUNTRY_SETUP */
/* #define DISABLE_VDAA_HYBRID_SETUP */
#define DISABLE_VDAA_LOOPBACK_SETUP
#define DISABLE_VDAA_IMPEDANCE_SETUP

/* 
#ifndef ENABLE_DEBUG
#define ENABLE_DEBUG
#endif
*/
/*
#include "stdio.h"
#define LOGPRINT printf
*/

#endif