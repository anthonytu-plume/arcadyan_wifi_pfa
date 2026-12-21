/****************************************************************************
 *
 * <:copyright-BRCM:2014:proprietary:voice
 * 
 *    Copyright (c) 2014 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ****************************************************************************/
#ifndef _SLICSLAC_ZARLINK_H
#define _SLICSLAC_ZARLINK_H

#include <bcm_country.h>
#include <vp_api.h>
#include <vp_profile.h>
#include <vp_api_int.h>
#include <slicslac_log.h>


/* Constants */
#define SLIC_INIT_TIMEOUT    500
#define MAX_FXS_PER_DEVICE   2
#define MAX_FXO_PER_DEVICE   1

#define ZARLINK_THALASSA           0x8000
#define ZARLINK_THALASSA_SUBSLAC1  0x0100
#define ZARLINK_THALASSA_SUBSLAC2  0x0200
#define ZARLINK_ZSI                0x4000


/* Types and structs */
struct slic_channel_info
{
   VpOptionCodecType codecType;     /* 16bit linear, 8bit u/a law */
   unsigned int      chan;          /* Physical SLIC channel, NOT endpt #, NOT line # */
   unsigned int      txTimeSlot;    /* pcm highway transmit timeslot */
   unsigned int      rxTimeSlot;    /* pcm highway receive timeslot */
   VpTermType        fxsTermType;   /* Type of terminal this channel represents */
   VpLineCtxType     lineCtx;       /* Line context */
   union
   {
      Vp880LineObjectType     vp880;
      Vp886LineObjectType     vp886;
      Vp890LineObjectType     vp890;
   } lineObj;                       /* Union of line objects */

   bool              boostedLoopCurrent;
};

struct daa_channel_info
{
   VpOptionCodecType codecType;        /* 16bit linear, 8bit u/a law, or wideband */
   unsigned int      chan;             /* Physical SLIC channel, NOT endpt #, NOT line # */
   unsigned int      txTimeSlot;       /* pcm highway transmit timeslot */
   unsigned int      rxTimeSlot;       /* pcm highway receive timeslot */
   VpTermType        fxoTermType;      /* Type of terminal this channel represents */
   VpLineCtxType     lineCtx;       /* Line context */
   union
   {
      Vp880LineObjectType     vp880;
      Vp886LineObjectType     vp886;
      Vp890LineObjectType     vp890;
   } lineObj;                       /* Union of line objects */

   bool              liuStatus;
   bool              feedDisableStatus;
   bool              disconnectStatus;
};

/*
** Device Driver information
*/
struct slic_device_drv
{
   struct slic_channel_info slicChannel[MAX_FXS_PER_DEVICE];
   struct daa_channel_info  daaChannel[MAX_FXO_PER_DEVICE];

   /* Normally we reset the device and then start initialization.
   ** However sometimes few devices might be connected to a same reset pin.
   ** In this case the board hal will need to reset only the first device.
   ** Set this value to TRUE if the device requires reset, FALSE otherwise */
   int               requiresReset;

   /* Device id (0-based). Set to 0 if only one device exists on the board */
   int               deviceId;
   int               mspiDevId;             /* Device ID on MSPI bus  */
   int               deviceProfile;         /* Device Profile */
   VRG_COUNTRY       locale;                /* locale */

   struct zarlink_funs *funs;               /* Device-specific functions */

   VpDeviceType      deviceType;            /* Device type */
   VpDevCtxType      devCtx;                /* Device context */
   union
   {
      Vp880DeviceObjectType   vp880;
      Vp886DeviceObjectType   vp886;
      Vp890DeviceObjectType   vp890;
   } devObj;                                /* Union of device objects */

   VpProfilePtrType  pDevProfile;           /* Device profile */
   VpProfilePtrType  pDcProfile;            /* DC Profile */
   VpProfilePtrType  pRingProfile;          /* Ring profile */

};

enum zarlink_device_profile
{
   ZARLINK_FLYBACK,
   ZARLINK_BUCKBOOST,
   ZARLINK_TRIPLE_BUCKBOOST,
   ZARLINK_INVBOOST,
   ZARLINK_MASTERSLAVE_FB,
   ZARLINK_MASTERSLAVE_IB,
   ZARLINK_INVBOOST_THALASSA,
   ZARLINK_FLYBACK_THALASSA,
   ZARLINK_UNDEFINED
};

/* This is the set of functions specific to each individual device */
struct zarlink_funs
{
   int                  type;
   int                  (*init)(struct slic_device_drv *device_drv);
   int                  (*line_test)(unsigned int ept_id, unsigned int test_id, void *data);
};

/* This maps mode requests to corresponding VpLineStates */
struct zl_mode_state_map
{
   unsigned int     ss_mode;
   VpLineStateType  line_state;
   const char       *name;
};

/* This maps generic boardparm codec parameters to a zarlink codec mode */
struct zl_codec_mode_map
{
   int comp;
   int rate;
   VpOptionCodecType zarlink_codec;
};


/* Global zarlink helper functions */
VpProfileDataType* zarlinkFxsGetLocale(VpDeviceType deviceType, VRG_COUNTRY country, VpOptionCodecType codec);
VpProfileDataType* zarlinkFxsGetRingLocale(VpDeviceType deviceType, VpDevCtxType* pDevCtx, VRG_COUNTRY country);
VpProfileDataType* zarlinkDaaGetLocale(VpDeviceType deviceType, VRG_COUNTRY country);
VpProfileDataType* zarlinkDaaGetDialLocale(VpDeviceType deviceType, VRG_COUNTRY country);
short int          zarlinkSlicGetDlp(VRG_COUNTRY country);
short int          zarlinkSlicGetTxGain(VRG_COUNTRY country);
int                zarlinkLineTestCommon(unsigned int ept_id, unsigned int test_id, void *data);
void               zarlinkHandleTestEvent(VpEventType *pEvent);


/* Global per-slic initialization functions */
#define DEF_SLIC_INIT(name)     int name(struct slic_device_drv *pDev)
DEF_SLIC_INIT( daaLe89010Init  );
DEF_SLIC_INIT( slicLe88004Init );
DEF_SLIC_INIT( slicLe88264Init );
DEF_SLIC_INIT( slicLe88266Init );
DEF_SLIC_INIT( slicLe88276Init );
DEF_SLIC_INIT( slicLe88506Init );
DEF_SLIC_INIT( slicLe88536Init );
DEF_SLIC_INIT( slicZl88601Init );
DEF_SLIC_INIT( slicZl88701Init );
DEF_SLIC_INIT( slicZl88702Init );
DEF_SLIC_INIT( slicZl88801Init );
DEF_SLIC_INIT( slicLe89116Init );
DEF_SLIC_INIT( slicLe89136Init );
DEF_SLIC_INIT( slicLe89316Init );
DEF_SLIC_INIT( slicLe89336Init );
DEF_SLIC_INIT( slicLe9641Init  );
DEF_SLIC_INIT( slicLe9642Init  );
DEF_SLIC_INIT( slicLe9643Init  );
DEF_SLIC_INIT( slicLe9652Init  );
DEF_SLIC_INIT( slicLe9653Init  );
DEF_SLIC_INIT( slicLe9661Init  );
DEF_SLIC_INIT( slicLe9662Init  );
DEF_SLIC_INIT( slicLe9672Init  );
DEF_SLIC_INIT( slicLe9622Init  );
DEF_SLIC_INIT( slicLe9632Init  );

/* Global externed variables */
extern const struct ss_slicfuns ss_zarlink_funs;


#endif /* _SLICSLAC_ZARLINK_H */
