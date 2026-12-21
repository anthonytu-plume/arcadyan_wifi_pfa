/*
 * <:copyright-BRCM:2015:proprietary:voice
 * 
 *    Copyright (c) 2015 Broadcom 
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
 ***************************************************************************/
#ifndef _SLICSLAC_SILABS_H
#define _SLICSLAC_SILABS_H

#include <linux/kernel.h>
#include <linux/jiffies.h>

#include <bcm_country.h>
#include <bcm_slicslac.h>

#include <slicslac_log.h>
#include <proslic.h>
#include <proslic_rtp.h>
#include <vdaa.h>

/* Constants and enums */
#define MAX_FXS_PER_DEVICE   2
#define MAX_FXO_PER_DEVICE   1

#define SIDAAOFFHLCMIN       0x04   /* minimum current needed for off-hook  */
#define SIDAA_LCS_SCALE_NUM  33     /* Line Current Status Scale - from vdaa.c */
#define SIDAA_LCS_SCALE_DEN  10     /* Line Current Status Scale - from vdaa.c */

#define LF_MASK             0x07
#define LFS_BIT_OFFSET      4

#define SILABS_RINGBLOCK_DELAY     msecs_to_jiffies(1000)

/* Since the SI drivers each use different values for representings the PCM
 * modes, we store and work with a common mode saved in the driver struct. This
 * mode is mapped into a device-specific index during the device-specific
 * init(). */
enum si_pcm_mode
{
   SI_PCM_INVALID = -1,
   SI_PCM_LINEAR = 0,
   SI_PCM_LINEAR_WB,
   SI_PCM_ULAW,
   SI_PCM_ALAW,

   SI_PCM_MAX
};

/* Index of locale parameters for an Silabs SLIC */
enum si_locale
{
   SI_AUSTRALIA,
   SI_AUSTRIA,
   SI_BELGIUM,
   SI_BRAZIL,
   SI_CHILE,
   SI_CHINA,
   SI_CZECH,
   SI_DENMARK,
   SI_ETSI,
   SI_FINLAND,
   SI_FRANCE,
   SI_GERMANY,
   SI_HUNGARY,
   SI_ITALY,
   SI_JAPAN,
   SI_MEXICO,
   SI_NETHERLANDS,
   SI_NEW_ZEALAND,
   SI_NORTH_AMERICA,
   SI_POLAND,
   SI_SPAIN,
   SI_SWEDEN,
   SI_NORWAY,
   SI_SWITZERLAND,
   SI_TR57,
   SI_UK,
   SI_TAIWAN,
   SI_INDIA,
   SI_UNITED_ARAB_EMIRATES,
   SI_CYPRUS,

   SI_LOCALE_MAX
};

typedef enum
{
   SILABS_FLYBACK,
   SILABS_BUCKBOOST,
   SILABS_QCUK,
   SILABS_FIXEDRAIL,
   SILABS_FB_TSS,
   SILABS_FB_TSS_ISO,
   SILABS_PMOS_BUCK_BOOST,
   SILABS_LCQCUK,
   SILABS_LCCB,
   SILABS_LCUB,
   SILABS_UNDEFINED
} SILABS_DEVICE_PROFILE;


/* Types and structs */
struct si_channel_info
{
   enum si_pcm_mode    pcmMode;       /* PCM mode */
   unsigned int        chan;          /* Physical SLIC channel, NOT endpt #, NOT line # */
   unsigned int        txTimeSlot;    /* PCM highway transmit timeslot */
   unsigned int        rxTimeSlot;    /* PCM highway receive timeslot */
   SiVoiceChanType_ptr pProSlicChan;  /* Store ProSlic Channel Pointer address */
   unsigned int        devPcmMode;    /* Device-specific PCM mode index */
   unsigned int        phaseReversalActive;   /* Phase Reversal Flag */
   int                 ringBurstBlockFlag; /* while block ring mode flag */
   struct timer_list   ringtripTimer;       /* the timer to block ring mode */ 
   int                 lastOffhookStatus;   /* the flag to change mode to lcf once when offhook */
   int                 previousSlicMode;/* last time the slic mode set */
   struct mutex        silabsEquCriMutex;
   struct mutex        silabsPolRevMutex; 
};

struct si_slic_device_drv
{
   struct si_channel_info slicChannel[MAX_FXS_PER_DEVICE];
   struct si_channel_info daaChannel[MAX_FXO_PER_DEVICE];

   /* Normally we reset the device and then start initialization.
   ** However sometimes few devices might be connected to a same reset pin.
   ** In this case the board hal will need to reset only the first device.
   ** Set this value to TRUE if the device requires reset, FALSE otherwise */
   int                   requiresReset;

   /* Device id (0-based). Set to 0 if only one device exists on the board */
   unsigned int          deviceId;
   unsigned int          daisychain;    /* Connection between 2 devices */
   unsigned int          mspiDevId;     /* Device ID on MSPI bus  */
   VRG_COUNTRY           locale;        /* VRG locale */
   enum si_locale        siLocale;      /* Silabs locale id */
   int                   deviceProfile; /* Device Profile */

   struct silabs_funs   *funs;          /* Device-specific functions */
   struct silabs_maps   *maps;          /* Device-specific maps */

   /*****************************************************************
    *  Private PROSlic variables                                    *
    *                                                               *
    * Depending on how many different devices are present, whether  *
    * they are single slic/dual slic, whether they have different   *
    * mspi ids, whether they are daisy chained or not, the sizes    *
    * of the following arrays will change. Currently this driver is *
    * configured as follows:                                        *
    *    - Single SLIC channel per device                           *
    *    - Different mspi id per device                             *
    *    - Non-daisy chain mode connection                          *
    *                                                               *
    * The array elements are interconnected by the PROSlic api as   *
    * follows:                                                      *
    *                                                               *
    *  +-----------------+           +-------------------+          *
    *  | pProSlicChanPtr | --------> | ProslicDeviceType | -----+   *
    *  +-----------------+           +-------------------+      |   *
    *                                                           |   *
    *                                                           |   *
    *                                +----------------------+   |   *
    *                                | controlInterfaceType | <-+   *
    *                                +----------------------+       *
    *                                                               *
    *****************************************************************/
   SiVoiceControlInterfaceType *pProHWIntf;       /* Ptr to controller interfaces */
   SiVoiceDeviceType           *pProSlicDevice;   /* Ptr to Proslic Device types */
   unsigned int                 chipType;
   unsigned int                 bomType;
};

/* This is the set of functions specific to each individual device */
struct silabs_funs
{
   int              (*init)(struct si_slic_device_drv *device_drv);
   void             (*mode_control)(unsigned int ept_id, unsigned int mode);
   void             (*phase_reversal_control)(unsigned int ept_id, unsigned int value);
   int              (*is_offhook)(unsigned int ept_id);
   int              (*is_ring_active)(unsigned int ept_id);
   enum ss_daa_loop (*get_loop_current)(unsigned int ept_id);
   int              (*line_test)(unsigned int ept_id, unsigned int test_id, void *data);
};

/* This struct contains mappings for generic to SLIC-specific data. This struct
 * is filled in by the specific SLIC driver init and can be used later by the
 * generic driver framework. */
struct silabs_maps
{
   int pcm_mode[SI_PCM_MAX]; /* Device-specific mode id, indexed by SI_PCM_MODE */
};

/* This maps mode requests to corresponding Silabs line states */
struct si_mode_state_map
{
   unsigned int  ss_mode;
   unsigned int  line_state;
   const char   *name;
};

/* This maps generic boardparm codec parameters to a silabs pcm mode */
struct si_codec_mode_map
{
   int comp;
   int rate;
   enum si_pcm_mode  silabs_mode;
};

/* Generic map structure for mapping a bcm id to a Silabs id */
struct si_id_map
{
   unsigned int bcm_id;
   unsigned int si_id;
};

/* Helper Functions */
uInt8 siReadRegister(void *pDev, uInt8 channel, uInt8 regAddr);
int siWriteRegister(void *pDev, uInt8 channel, uInt8 regAddr, uInt8 data);
uInt32 siReadRAM(void *pDev, uInt8 channel, uInt16 ramAddr);
int siWriteRAM(void *pDev, uInt8 channel, uInt16 ramAddr, ramData data);
short int silabsSlicGetDlp(VRG_COUNTRY country);
short int silabsSlicGetTxGain(VRG_COUNTRY country);
unsigned int silabsMapBcmIdToSi(struct si_id_map* map, unsigned int id);


/* Common API function implementations */
void siCommonModeControl(unsigned int ept_id, unsigned int mode);
void siCommonPhaseReversalControl(unsigned int ept_id, unsigned int value);
int siCommonIsOffhook(unsigned int ept_id);
int siCommonIsRingActive(unsigned int ept_id);
enum ss_daa_loop siCommonGetLoopCurrent(unsigned int ept_id);
int siCommonLineTest(unsigned int ept_id, unsigned int test_id, void *data);


/* Global per-slic initialization functions */
int daaSi3050Init(struct si_slic_device_drv* pDev);
int slicSi3215Init(struct si_slic_device_drv* pDev);
int slicSi3216Init(struct si_slic_device_drv* pDev);
int slicSi32172Init(struct si_slic_device_drv* pDev);
int slicSi32173Init(struct si_slic_device_drv* pDev);
int slicSi32176Init(struct si_slic_device_drv* pDev);
int slicSi32178Init(struct si_slic_device_drv* pDev);
int slicSi32261Init(struct si_slic_device_drv* pDev);
int slicSi32267Init(struct si_slic_device_drv* pDev);
int slicSi32182Init(struct si_slic_device_drv* pDev);
int slicSi32184Init(struct si_slic_device_drv* pDev);
int slicSi32280Init(struct si_slic_device_drv* pDev);
int slicSi32281Init(struct si_slic_device_drv* pDev);
int slicSi32282Init(struct si_slic_device_drv* pDev);
int slicSi32284Init(struct si_slic_device_drv* pDev);
int slicSi32286Init(struct si_slic_device_drv* pDev);
int slicSi32192Init(struct si_slic_device_drv* pDev);
int slicSi32291Init(struct si_slic_device_drv* pDev);
int slicSi32293Init(struct si_slic_device_drv* pDev);
int slicSi32295Init(struct si_slic_device_drv* pDev);
int slicSi32297Init(struct si_slic_device_drv* pDev);

/* Global per-slic extra functions */
void daaSi3050ModeControl(unsigned int ept_id, unsigned int mode);
int daaSi3050IsOffhook(unsigned int ept_id);
int daaSi3050IsRingActive(unsigned int ept_id);
enum ss_daa_loop daaSi3050GetLoopCurrent(unsigned int ept_id);


/* Global externed variables */
extern const struct ss_slicfuns ss_silabs_funs;

#endif /* _SLICSLAC_SILABS_H */
