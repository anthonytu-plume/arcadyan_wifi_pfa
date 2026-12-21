/******************************************************************************
 * Copyright (c) 2007-2021 by Skyworks Solutions,Inc.
 *
 * $Id: si_voice_datatypes.h 10133 2021-11-16 23:09:28Z zajerkn@ad.skynet $
 *
 * This file contains proprietary information.
 * No dissemination allowed without prior written permission from
 * Skyworks Solutions,Inc.
 *
 * File Description:
 * This is the header file that contains
 * type definitions for the data types
 * used in the demonstration code and API's.
 *
 */

#ifndef SI_VOICE_DATATYPES_H
#define SI_VOICE_DATATYPES_H

#include "proslic_api_config.h"

#ifndef TRUE
#define TRUE (1)
#endif
#ifndef FALSE
#define FALSE (0)
#endif

#ifndef NULL
#define NULL ((void *) 0)
#endif

#if 0
#if defined(__linux__) && defined(__KERNEL__)
#include <linux/types.h>
typedef u_int8_t           BOOLEAN;
typedef int8_t			    int8;
typedef u_int8_t            uInt8;
typedef uInt8				uChar;
typedef int16_t  			int16;
typedef u_int16_t           uInt16;
typedef int32_t             int32;
typedef u_int32_t   		uInt32;
#elif defined(WIN32)
#include <wtypes.h>
typedef char				int8;
typedef unsigned char		uInt8;
typedef uInt8				uChar;
typedef short int			int16;
typedef unsigned short int	uInt16;
typedef long				int32;
typedef unsigned long		uInt32;
#else
#include <stdint.h>
typedef uint8_t           BOOLEAN;
typedef int8_t			    int8;
typedef uint8_t            uInt8;
typedef uint8_t				uChar;
typedef int16_t  			int16;
typedef uint16_t           uInt16;
typedef int32_t             int32;
typedef uint32_t   		uInt32;
#endif
#endif

#if 1
#if !defined(BCMTYPES_H) && !defined(_TYPEDEFS_H_) && !defined(VP_API_H)
#ifdef __arm__
typedef signed char			int8;
#else
typedef char				int8;
#endif
typedef short int			int16;
typedef signed int			int32;
#endif
typedef unsigned char      BOOLEAN;
typedef unsigned char		uInt8;
typedef uInt8				   uChar;
typedef unsigned short int	uInt16;
typedef unsigned long		uInt32;
#endif

/*
** RAM data
*/

#define ramData uInt32

#ifndef DISABLE_MALLOC
/* If building for kernel, need to include some kernel headers */
#ifdef __KERNEL__
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#define SIVOICE_CALLOC(elems, esize)   kzalloc(elems * esize, GFP_KERNEL)
#define SIVOICE_MALLOC(size)           kmalloc(size, GFP_KERNEL)
#define SIVOICE_FREE                   kfree
#define SIVOICE_MEMSET                 memset
#define SIVOICE_MEMCPY                 memcpy
#define SIVOICE_STRCPY                 strcpy
#define SIVOICE_STRNCPY       strncpy
#define SIVOICE_ABS           abs
#else
#include <stdlib.h>
#define SIVOICE_CALLOC calloc
#define SIVOICE_FREE   free
#define SIVOICE_MALLOC malloc
#endif
#define SIVOICE_MEMSET memset
#endif

#endif
