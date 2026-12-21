/****************************************************************************
*
*     <:copyright-BRCM:2001:proprietary:voice
*     
*        Copyright (c) 2001 Broadcom 
*        All Rights Reserved
*     
*      This program is the proprietary software of Broadcom and/or its
*      licensors, and may only be used, duplicated, modified or distributed pursuant
*      to the terms and conditions of a separate, written license agreement executed
*      between you and Broadcom (an "Authorized License").  Except as set forth in
*      an Authorized License, Broadcom grants no license (express or implied), right
*      to use, or waiver of any kind with respect to the Software, and Broadcom
*      expressly reserves all rights in and to the Software and all intellectual
*      property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*      NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*      BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*     
*      Except as expressly set forth in the Authorized License,
*     
*      1. This program, including its structure, sequence and organization,
*         constitutes the valuable trade secrets of Broadcom, and you shall use
*         all reasonable efforts to protect the confidentiality thereof, and to
*         use this information only in connection with your use of Broadcom
*         integrated circuit products.
*     
*      2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*         AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*         WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*         RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*         ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*         FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*         COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*         TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*         PERFORMANCE OF THE SOFTWARE.
*     
*      3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*         ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*         INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*         WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*         IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*         OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*         SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*         SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*         LIMITED REMEDY.
*     :>
*****************************************************************************
*
*  haus_hapi.h
*
*  PURPOSE:
*
*     This file contains global definitions for
*
*  NOTES:
*
****************************************************************************/

#if !defined( HAUS_HAPI_H )
#define HAUS_HAPI_H

/* ---- Include Files ---------------------------------------------------- */

/* ---- Constants and Types ---------------------------------------------- */


/* HAL identifiers */
enum
{
   HAPIHAL0 = 0,
   HAPIHAL1,
   HAPIHAL2,
   HAPIHAL3,
   HAPIHAL4,
   HAPIHAL5,
   HAPIHAL6,
   HAPIHALMAX,
};



/* VHD identifiers */
enum
{
   HAPIVHD0 = 0x0050,
   HAPIVHD1,
   HAPIVHD2,
   HAPIVHD3,
   HAPIVHD4,
   HAPIVHD5,
   HAPIVHD6,
   HAPIVHD7,
   HAPIVHD8,
   HAPIVHD9,
   HAPIVHD10,
   HAPIVHD_HOST  = 0x00FE,  /* VHD handle reserved for the host application */
   HAPIVHD_INVALID = 0x00FF
};

/* In order to send a command to the host, it needs a reserved DSP number 
 * that is unique from the DSP. A DSP number of 0xFF will be reserved 
 * for the host since it is unlikely we shall have 256 DSPs talking to one 
 * host. If we do, we would have to reserve more than 8 bits in the handle
 * for the DSP number  */

#define HAPI_HOST_DSPNUM     0xFF

/*
** Note: HAPI_VhdHandleResult should be a signed type so that it can be
**       compared to HAPIFAILURE (which is a -ve number).
*/
/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/****************************************************************************
*
****************************************************************************/

#endif /* HAUS_HAPI_H */

