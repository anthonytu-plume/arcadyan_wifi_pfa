/****************************************************************************
*
* <:copyright-BRCM:2014:DUAL/GPL:voice
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*
****************************************************************************
*    Filename: codec.h
*
****************************************************************************
*    Description:
*
*        This file contains common definitions for codec types and
*        static RTP payload types.
*
****************************************************************************/

#ifndef CODEC_H
#define CODEC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Include Files ---------------------------------------------------- */
#include <env.h>
#include <endpoint_api.h>

/* ---- Constants and Types ---------------------------------------------- */

/* Voice codec class for checking. */
typedef enum
{
   CODEC_G722x,
   CODEC_G723x_53,
   CODEC_G723x_63,
   CODEC_G723x_VAR,
   CODEC_G723x,
   CODEC_G726x,
   CODEC_G729x,
   CODEC_ILBCx,
   CODEC_AMRWBx,
   CODEC_AMRWBx_OA,
   CODEC_T38x,
   CODEC_PCMx,
   CODEC_VBDx,
   CODEC_WIDEBAND,
   CODEC_AMRx,
   CODEC_AMRx_OA,
   CODEC_ALL_PTIME,
   CODEC_NON_10MS,
   CODEC_NON_VOICE,

   CODEC_NULL_CLASS

} CODEC_CLASS;

enum
{
   CODEC_UNSUPPORTED = 0,
   CODEC_SUPPORTED   = 1
};

/* Bit-flags for named telephone event types (RFC 2833) */
enum
{
   /* NTE Events */
   CODEC_NTE_RING    =  (1 << 0),      /* Ringing event */
   CODEC_NTE_ONHOOK  =  (1 << 1),      /* Onhook event */
   CODEC_NTE_OSI     =  (1 << 2),      /* Open switch interval event */
   CODEC_NTE_DTMF0   =  (1 << 3),      /* DTMF Tone 0 */
   CODEC_NTE_DTMF1   =  (1 << 4),      /* DTMF Tone 1 */
   CODEC_NTE_DTMF2   =  (1 << 5),      /* DTMF Tone 2 */
   CODEC_NTE_DTMF3   =  (1 << 6),      /* DTMF Tone 3 */
   CODEC_NTE_DTMF4   =  (1 << 7),      /* DTMF Tone 4 */
   CODEC_NTE_DTMF5   =  (1 << 8),      /* DTMF Tone 5 */
   CODEC_NTE_DTMF6   =  (1 << 9),      /* DTMF Tone 6 */
   CODEC_NTE_DTMF7   =  (1 << 10),     /* DTMF Tone 7 */
   CODEC_NTE_DTMF8   =  (1 << 11),     /* DTMF Tone 8 */
   CODEC_NTE_DTMF9   =  (1 << 12),     /* DTMF Tone 9 */
   CODEC_NTE_DTMFS   =  (1 << 13),     /* DTMF Tone * */
   CODEC_NTE_DTMFH   =  (1 << 14),     /* DTMF Tone # */
   CODEC_NTE_DTMFA   =  (1 << 15),     /* DTMF Tone A */
   CODEC_NTE_DTMFB   =  (1 << 16),     /* DTMF Tone B */
   CODEC_NTE_DTMFC   =  (1 << 17),     /* DTMF Tone C */
   CODEC_NTE_DTMFD   =  (1 << 18)      /* DTMF Tone D */

};


enum
{
   /* Mask for inlcuding all DTMF events */
   CODEC_NTE_DTMF = CODEC_NTE_DTMF0    | \
                    CODEC_NTE_DTMF1    | \
                    CODEC_NTE_DTMF2    | \
                    CODEC_NTE_DTMF3    | \
                    CODEC_NTE_DTMF4    | \
                    CODEC_NTE_DTMF5    | \
                    CODEC_NTE_DTMF6    | \
                    CODEC_NTE_DTMF7    | \
                    CODEC_NTE_DTMF8    | \
                    CODEC_NTE_DTMF9    | \
                    CODEC_NTE_DTMFS    | \
                    CODEC_NTE_DTMFH    | \
                    CODEC_NTE_DTMFA    | \
                    CODEC_NTE_DTMFB    | \
                    CODEC_NTE_DTMFC    | \
                    CODEC_NTE_DTMFD,


   /* Mask for inlcuding all LCS events */
   CODEC_NTE_LCS  = CODEC_NTE_RING   | \
                    CODEC_NTE_ONHOOK | \
                    CODEC_NTE_OSI
};


/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   codecGetBaseFrameRate
**
** PURPOSE:    To retrieve the base frame rate associated a codec type.
**
** PARAMETERS: codec (in)  codec type.
**
** RETURNS:    Native frame rate associated with codec. O if error.
**
** NOTE:
*****************************************************************************
*/
unsigned int codecGetBaseFrameRate( CODEC_TYPE codec );


/*
*****************************************************************************
** FUNCTION:   codecGetBasePayloadSize
**
** PURPOSE:    To retrieve the payload size associated a codec type, running
**             at the base frame rate.
**
** PARAMETERS: codec (in)  codec type.
**
** RETURNS:    Base payload packet size. 0 if error.
**
** NOTE:
*****************************************************************************
*/
unsigned int codecGetBasePayloadSize( CODEC_TYPE codec );


/*
*****************************************************************************
** FUNCTION:   codecGetPayloadSize
**
** PURPOSE:    To retrieve the payload size associated a codec type and a
**             packetization time
**
** PARAMETERS: codec (in)  codec type
**             ptime (in)  packetization time
**
** RETURNS:    Payload packet size. 0 if error.
**
** NOTE:
*****************************************************************************
*/
unsigned int codecGetPayloadSize( CODEC_TYPE codec, unsigned int ptime );

/*
*****************************************************************************
** FUNCTION:   codecCheckClass
**
** PURPOSE:    To check whether a codec belongs to a specific pre-defined
**             class
**
** PARAMETERS: codec (in)  codec type
**             class (in)  class type
**
** RETURNS:    1 if codec belongs to the class. 0 otherwise.
**
** NOTE:
*****************************************************************************
*/
unsigned int codecCheckClass( CODEC_TYPE codec, CODEC_CLASS cclass );

#ifdef __cplusplus
    }
#endif

#endif /* CODEC_H */
