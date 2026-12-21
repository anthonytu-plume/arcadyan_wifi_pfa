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
 ****************************************************************************
 * Implementation of API for Zarlink slics.
 ****************************************************************************/
#include <linux/string.h>
#include <bcm_slicslac.h>
#include <slicslac_private.h>
#include <slicslac_zarlink.h>

/****************************************************************************
* Local function declaration
****************************************************************************/
/* Api functions */
static int  zarlinkInit(unsigned int deviceId, VRG_COUNTRY country, VOICE_CARD_PARMS *vp);
static int  zarlinkDeinit(unsigned int deviceId);
static int  zarlinkModeControl(unsigned int ept_id, unsigned int mode);
static int  zarlinkPhaseReversalControl(unsigned int ept_id, unsigned int value);
static int  zarlinkIsOffhook(unsigned int ept_id);
static int  zarlinkGetDlp(unsigned int ept_id);
static int  zarlinkGetElp(unsigned int ept_id);
static int  zarlinkProcessEvents(unsigned int ept_id);
static int  zarlinkSetBoostedLoopCurrent(unsigned int ept_id, unsigned int value);
static int  zarlinkLineTest(unsigned int ept_id, unsigned int test_id, void *data);
static int  zarlinkIsRingActive(unsigned int ept_id);
static enum ss_daa_loop zarlinkGetLoopCurrent(unsigned int ept_id);
static void zarlinkDumpReg(unsigned int ept_id);
static void zarlinkRdWrReg(unsigned int ept_id, char *str);
static void zarlinkLineRing(unsigned int ept_id,char *str);
/* Helper functions */
static int  zarlinkInitLinesCommon(unsigned int deviceId);
static int  zarlinkInitDeviceCommon(unsigned int deviceId);
static int  zarlinkDeinitCommon(unsigned int deviceId);
static int  zarlinkWaitForEvent(VpDevCtxType* pZDevCtx, VpEventCategoryType category, unsigned int event);
static void zarlinkDoProcessEvents(VpDevCtxType* pDevCtx, VpEventCategoryType *category, unsigned int *eventid, unsigned int deviceChan);
static VpOptionCodecType zarlinkGetCodecType(VD_VOICE_CHANNEL* pChannel);
static void  zarlinkSetTestLoad(unsigned int ept_id, unsigned int enable);
static int zarlinkShutdownDevice(int);

extern void bcm_spi_voice_device_reset(int index,unsigned int active_delay, unsigned int post_delay);

/****************************************************************************
* Local variables
****************************************************************************/
/* This is the generic Zarlink API implementation of SLIC funs */
const struct ss_slicfuns ss_zarlink_funs = {
   .init                     = zarlinkInit,
   .deinit                   = zarlinkDeinit,
   .mode_control             = zarlinkModeControl,
   .phase_reversal_control   = zarlinkPhaseReversalControl,
   .is_offhook               = zarlinkIsOffhook,
   .get_dlp                  = zarlinkGetDlp,
   .get_elp                  = zarlinkGetElp,
   .process_events           = zarlinkProcessEvents,
   .set_boosted_loop_current = zarlinkSetBoostedLoopCurrent,
   .line_test                = zarlinkLineTest,

   /* DAA-specific functions */
   .is_ring_active           = zarlinkIsRingActive,
   .get_loop_current         = zarlinkGetLoopCurrent,

   /* debug */
   .dump_reg                 = zarlinkDumpReg,
   .readwrite_reg            = zarlinkRdWrReg,
   .line_ring                = zarlinkLineRing,
   .set_test_load            = zarlinkSetTestLoad,
   .shutdown_device          = zarlinkShutdownDevice,
};

static struct zarlink_funs funs_table[] = {
   /* Board type                Init function     Line test              */
   { VD_ZARLINK_88264,       slicLe88264Init,  NULL,                  },
   { VD_ZARLINK_88266,       slicLe88266Init,  NULL,                  },
   { VD_ZARLINK_88276,       slicLe88276Init,  NULL,                  },
   { VD_ZARLINK_88506,       slicLe88506Init,  NULL,                  },
   { VD_ZARLINK_88536,       slicLe88536Init,  NULL,                  },
   { VD_ZARLINK_88601,       slicZl88601Init,  zarlinkLineTestCommon, },
   { VD_ZARLINK_88701,       slicZl88701Init,  zarlinkLineTestCommon, },
   { VD_ZARLINK_88702_ZSI,   slicZl88702Init,  zarlinkLineTestCommon, },
   { VD_ZARLINK_88801,       slicZl88801Init,  zarlinkLineTestCommon, },
   { VD_ZARLINK_89010,       daaLe89010Init,   NULL,                  },
   { VD_ZARLINK_89116,       slicLe89116Init,  NULL,                  },
   { VD_ZARLINK_89136,       slicLe89136Init,  NULL,                  },
   { VD_ZARLINK_89316,       slicLe89316Init,  NULL,                  },
   { VD_ZARLINK_89336,       slicLe89336Init,  NULL,                  },
   { VD_ZARLINK_9641_ZSI,    slicLe9641Init,   NULL,                  },
   { VD_ZARLINK_9642_ZSI,    slicLe9642Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9642_ZSI_IB, slicLe9642Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9643_ZSI_IB, slicLe9643Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9652_ZSI_IB, slicLe9652Init,   NULL,                  },
   { VD_ZARLINK_9653_IB,     slicLe9653Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9661,        slicLe9661Init,   NULL,                  },
   { VD_ZARLINK_9662,        slicLe9662Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9672_ZSI,    slicLe9672Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9622_IB,     slicLe9622Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9632_IB,     slicLe9632Init,   zarlinkLineTestCommon, },
   { VD_ZARLINK_9632_FB,     slicLe9632Init,   zarlinkLineTestCommon, },
};

static struct zl_mode_state_map slic_mode_map[] = {
   { SLIC_MODE_LCFO,     VP_LINE_DISCONNECT,   "disconnect"                    },
   { SLIC_MODE_STANDBY,  VP_LINE_STANDBY,      "standby"                       },
   { SLIC_MODE_OHT,      VP_LINE_OHT,          "onhook CID"                    },
   { SLIC_MODE_OHTR,     VP_LINE_OHT_POLREV,   "onhook CID (reverse polarity)" },
   { SLIC_MODE_RING,     VP_LINE_RINGING,      "ringing"                       },
   { SLIC_MODE_LCF,      VP_LINE_TALK,         "talk"                          },
   { SLIC_MODE_RLCF,     VP_LINE_TALK_POLREV,  "talk (reverse polarity)"       },
};

static struct zl_mode_state_map daa_mode_map[] = {
   { DAA_MODE_ONHOOK,         VP_LINE_FXO_LOOP_OPEN,    "onhook"                   },
   { DAA_MODE_ONHOOK_DATA,    VP_LINE_FXO_OHT,          "onhook CID receive"       },
   { DAA_MODE_OFFHOOK,        VP_LINE_FXO_TALK,         "offhook"                  },
   { DAA_MODE_RING_VALID_ON,  VP_LINE_FXO_LOOP_CLOSE,   "ring validation enable"   },
   { DAA_MODE_RING_VALID_OFF, VP_LINE_FXO_LOOP_OPEN,    "ring validation disable"  },
};

/* This maps VpEvents to string representations for debug */
static struct name_map vpevtname_map[] = {
   STR_MAP(VP_DEV_EVID_DEV_INIT_CMP),
   STR_MAP(VP_LINE_EVID_LINE_INIT_CMP),
   STR_MAP(VP_EVID_CAL_CMP),
   STR_MAP(VP_LINE_EVID_RD_OPTION),
};

static struct zl_codec_mode_map pcm_mode_map[] = {
   { VD_VC_COMP_LINEAR, VD_VC_8KHZ,  VP_OPTION_LINEAR   },
   { VD_VC_COMP_LINEAR, VD_VC_16KHZ, VP_OPTION_WIDEBAND },
   { VD_VC_COMP_ULAW,   VD_VC_8KHZ,  VP_OPTION_MLAW     },
   { VD_VC_COMP_ALAW,   VD_VC_8KHZ,  VP_OPTION_ALAW     },
};


/****************************************************************************
* Function implementation
****************************************************************************/

/*****************************************************************************
 *
 * FUNCTION:   zarlinkInit
 *
 * PURPOSE:    Implementation of SS init API for Zarlink devices
 *
 * PARAMETERS: deviceId    - id of device in boardparms table
 *             country     - country id
 *             vp - voice boardparms
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
static int zarlinkInit(unsigned int deviceId, VRG_COUNTRY country, VOICE_CARD_PARMS *vp)
{
   unsigned int ctrlState = 0;
   unsigned int status, chanId = 0;
   struct slic_device_drv *pZDriver = &devices[deviceId].dev.zar;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;
   struct zarlink_funs *slicFuns = NULL;
   int i;

   i = ss_map_index(vp->voiceDevice[deviceId].voiceDeviceType, funs_table, type);
   if(i >= 0)
      slicFuns = &funs_table[i];
   else
   {
      SSLOG_WARNING("%s: No functions for device %d type %d\n", __FUNCTION__, deviceId, vp->voiceDevice[deviceId].voiceDeviceType);
      return 0;
   }

   if(devices[deviceId].initialized)
   {
      SSLOG_NOTICE("%s: device %d already initialized\n", __FUNCTION__, deviceId);
      return 0;
   }

   pZDriver->deviceId        = device_ids[vp->voiceDevice[deviceId].voiceDeviceType]++;
   pZDriver->locale          = country;
   pZDriver->mspiDevId       = vp->voiceDevice[deviceId].spiCtrl.spiDevId;
   pZDriver->requiresReset   = (vp->voiceDevice[deviceId].requiresReset) ? TRUE : FALSE;
   pZDriver->funs            = slicFuns;

   /* Configure FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      pZDriver->slicChannel[i].codecType   = zarlinkGetCodecType(&vp->voiceDevice[deviceId].channel[chanId]);
      pZDriver->slicChannel[i].txTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[0],
                                                 (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[1]);
      pZDriver->slicChannel[i].rxTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[0],
                                                 (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[1]);
      pZDriver->slicChannel[i].chan        = chanId;

      endpoints[num_epts].device = deviceId;
      endpoints[num_epts].channel = i;
      endpoints[num_epts].type = SLIC_TYPE_FXS;
      num_epts++;
      chanId++;
   }

   /* Configure DAA lines */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      pZDriver->daaChannel[i].codecType   = zarlinkGetCodecType(&vp->voiceDevice[deviceId].channel[chanId]);
      pZDriver->daaChannel[i].txTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[0],
                                                (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[1]);
      pZDriver->daaChannel[i].rxTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[0],
                                                (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[1]);
      pZDriver->daaChannel[i].chan        = 1; /* According to Zarlink driver, DAA channels are always 1 */

      endpoints[num_epts].device = deviceId;
      endpoints[num_epts].channel = i;
      endpoints[num_epts].type = SLIC_TYPE_DAA;
      num_epts++;
      chanId++;
   }

   switch(vp->deviceProfile)
   {
      case VD_FLYBACK:            pZDriver->deviceProfile = ZARLINK_FLYBACK;           break;
      case VD_FLYBACK_TH:         pZDriver->deviceProfile = ZARLINK_FLYBACK_THALASSA;  break;
      case VD_BUCKBOOST:          pZDriver->deviceProfile = ZARLINK_BUCKBOOST;         break;
      case VD_TRIPLE_BUCKBOOST:   pZDriver->deviceProfile = ZARLINK_TRIPLE_BUCKBOOST;  break;
      case VD_INVBOOST:           pZDriver->deviceProfile = ZARLINK_INVBOOST;          break;
      case VD_INVBOOST_TH:        pZDriver->deviceProfile = ZARLINK_INVBOOST_THALASSA; break;
      case VD_MASTERSLAVE_FB:     pZDriver->deviceProfile = ZARLINK_MASTERSLAVE_FB;    break;
      case VD_MASTERSLAVE_IB:     pZDriver->deviceProfile = ZARLINK_MASTERSLAVE_IB;    break;
      default:                       pZDriver->deviceProfile = ZARLINK_UNDEFINED;         break;
   }

   if(vp->flags & FLAG_ZSI_SUPPORT)
   {
      /* SPI setup for SLAC */
      ctrlState = SPI_CONTROLLER_STATE_SET | SPI_CONTROLLER_STATE_GATE_CLK_SSOFF;
      status = bcm_spi_voice_reserve_dev_ex(MSPI_BUS_ID, vp->voiceDevice[deviceId].spiCtrl.spiDevId, 1024000, SPI_MODE_2, ctrlState);

      /* MSPI DEV ID is modified to indicate it is a ZSI device for the vp_hal. */
      pZDriver->mspiDevId |= (ZARLINK_ZSI);
   }
   else if((vp->flags & FLAG_THALASSA_SUPPORT) != 0)
   {
      /* SPI setup for SLAC */
      ctrlState = SPI_CONTROLLER_STATE_SET | SPI_CONTROLLER_STATE_GATE_CLK_SSOFF;
      status = bcm_spi_voice_reserve_dev_ex(MSPI_BUS_ID, vp->voiceDevice[deviceId].spiCtrl.spiDevId, MSPI_CLK_FREQUENCY, SPI_MODE_3, ctrlState);
      if(status != SPI_STATUS_OK)
      {
         SSLOG_CRIT("%s: Unable to reserve SPI slave\n", __FUNCTION__);
         goto err;
      }

      SSLOG_INFO("%s: Initializing Le88004 device ...\n", __FUNCTION__);
      if(pZDriver->requiresReset)
      {
         bcm_spi_voice_device_reset(vp->voiceDevice[deviceId].spiCtrl.spiIndex, RST_ACTIVE_DELAY, RST_POST_DELAY);
         /* 'requiresReset' field must be forced to FALSE for SLACS behind the
          * Thalassa device since the Thalassa device would have undergone a
          * reset and represents the reset for the device. */
         pZDriver->requiresReset = FALSE;
      }
      slicLe88004Init(pZDriver);

      /* MSPI DEV ID must be modified for SLACS behind the Thalassa device
       * since the MSPI DEV ID translates to the DEV ID when VpMakeDeviceObject
       * is called. */
      pZDriver->mspiDevId |= (ZARLINK_THALASSA | ZARLINK_THALASSA_SUBSLAC1);
   }
   else
   {
      /* SPI setup for SLAC */
      ctrlState |= (SPI_CONTROLLER_STATE_SET | SPI_CONTROLLER_STATE_GATE_CLK_SSOFF);
      status = bcm_spi_voice_reserve_dev_ex(MSPI_BUS_ID, pZDriver->mspiDevId, MSPI_CLK_FREQUENCY, SPI_MODE_3, ctrlState);
   }

   if(status != SPI_STATUS_OK)
   {
      SSLOG_CRIT("%s: Error reserving SPI channel for SLIC - %d\n", __FUNCTION__, status);
      goto err;
   }
   else
      SSLOG_DEBUG("%s: Reserved SPI id %d for device %d\n", __FUNCTION__, pZDriver->mspiDevId, deviceId);

   SSLOG_INFO("%s: Initializing %s device %d...\n", __FUNCTION__, slicCfg->name, deviceId);

   /* Reset the device */
   if(pZDriver->requiresReset)
      bcm_spi_voice_device_reset(vp->voiceDevice[deviceId].spiCtrl.spiIndex, RST_ACTIVE_DELAY, RST_POST_DELAY);

   /* Call the driver-specific initialization */
   if(!slicFuns->init)
      SSLOG_WARNING("%s: No SLIC init function for %s device %d\n", __FUNCTION__, slicCfg->name, deviceId);
   else if((*slicFuns->init)(pZDriver))
   {
      SSLOG_ERR("%s [%d]: Error while initializing!\n", __FUNCTION__, __LINE__);
      goto err_cleanup_spi;
   }

   /* Initialize the global device settings and FXS lines */
   if(zarlinkInitDeviceCommon(deviceId))
   {
      SSLOG_ERR("%s [%d]: Error while initializing device %d\n", __FUNCTION__, __LINE__, deviceId);
      goto err_cleanup_spi;
   }
   if(zarlinkInitLinesCommon(deviceId))
   {
      SSLOG_ERR("%s [%d]: Error while initializing lines for device %d\n", __FUNCTION__, __LINE__, deviceId);
      goto err_cleanup_device;
   }

   devices[deviceId].initialized = 1;
   SSLOG_INFO("%s: Completed initialization for %s device %d\n", __FUNCTION__, slicCfg->name, deviceId);
   return 0;

err_cleanup_device:
   zarlinkDeinitCommon(deviceId);
err_cleanup_spi:
   bcm_spi_voice_release_dev(MSPI_BUS_ID, pZDriver->mspiDevId && 0xFF);
err:
   return -EINVAL;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkDeinit
 *
 * PURPOSE:    Implementation of SS deinit API for Zarlink devices
 *
 * PARAMETERS: deviceId - id of device in boardparms table
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
static int zarlinkDeinit(unsigned int deviceId)
{
   VOICE_CARD_PARMS* vp = ss_get_board_parms();
   struct slic_device_drv *pZDriver = &devices[deviceId].dev.zar;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;

   if(!devices[deviceId].initialized)
      return 0;

   SSLOG_INFO("%s: Deinit %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);
   if(zarlinkDeinitCommon(deviceId))
      SSLOG_ERR("%s: Error while deinitializing %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);
   else
      SSLOG_INFO("%s: Completed deinitialization of %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);
   device_ids[slicCfg->type]--;

   if((vp->flags & FLAG_ZSI_SUPPORT))
      pZDriver->mspiDevId &= 0xFF;    /* Revert MSPI DEV ID to the original */

   if((vp->flags & FLAG_THALASSA_SUPPORT))
   {
      SSLOG_INFO("%s: Deinitializing Le88004 device ...\n", __FUNCTION__);

      /* MSPI DEV ID must be modified for SLACS behind the Thalassa device
       * since the MSPI DEV ID translates to the DEV ID when VpMakeDeviceObject
       * is called. */
      pZDriver->mspiDevId &= 0xFF;

      /* 'requiresReset' field must be forced to TRUE for SLACS behind the
       * Thalassa device since the Thalassa device would of undergone a reset
       * and "represents the reset" for the device. */
      pZDriver->requiresReset = TRUE;
   }

   /* Unreserve slave ID */
   bcm_spi_voice_release_dev(MSPI_BUS_ID, pZDriver->mspiDevId && 0xFF);
   devices[deviceId].initialized = 0;
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkModeControl
 *
 * PURPOSE:    Implementation of SS mode control API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             mode    - mode to switch into
 *
 * RETURNS:    0 on success, err otherwise
 *
 *****************************************************************************/
static int zarlinkModeControl(unsigned int ept_id, unsigned int mode)
{
   int i;

   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];

      i = ss_map_index(mode, slic_mode_map, ss_mode);
      if(i >= 0)
      {
         SSLOG_DEBUG("%s: ept %d, SLIC entering mode '%s'\n", __FUNCTION__, ept_id, slic_mode_map[i].name);
         VpSetLineState(&pDev->lineCtx, slic_mode_map[i].line_state);
         return 0;
      }

      SSLOG_WARNING("%s: ept %d, SLIC invalid requested mode '%d'\n", __FUNCTION__, ept_id, mode);
   }
   else if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct daa_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.daaChannel[endpoints[ept_id].channel];

      i = ss_map_index(mode, daa_mode_map, ss_mode);
      if(i >= 0)
      {
         SSLOG_DEBUG("%s: ept %d, DAA entering mode '%s'\n", __FUNCTION__, ept_id, daa_mode_map[i].name);
         VpSetLineState(&pDev->lineCtx, daa_mode_map[i].line_state);
         return 0;
      }

      SSLOG_WARNING("%s: ept %d, DAA invalid requested mode '%d'\n", __FUNCTION__, ept_id, mode);
   }

   return -EINVAL;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkPhaseReversalControl
 *
 * PURPOSE:    Implementation of SS phase reversal API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             value   - reversal control
 *
 * RETURNS:    0 on success, err otherwise
 *
 *****************************************************************************/
static int zarlinkPhaseReversalControl(unsigned int ept_id, unsigned int value)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];
      VpLineStateType currentState;

      if(VpGetLineState(&pDev->lineCtx, &currentState) != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s [%d]: error getting line state\n", __FUNCTION__, __LINE__);
         return -EINVAL;
      }

      /* TODO: More than just flip this. */
      VpSetLineState(&pDev->lineCtx, VpGetReverseState(currentState));
   }

   return 0;
};


/*****************************************************************************
 *
 * FUNCTION:   zarlinkIsOffhook
 *
 * PURPOSE:    Implementation of SS is offhook API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
static int zarlinkIsOffhook(unsigned int ept_id)
{
   bool lineStatus = FALSE;

   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];

      VpGetLineStatus(&pDev->lineCtx, VP_INPUT_HOOK, &lineStatus);
   }
   else if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct daa_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.daaChannel[endpoints[ept_id].channel];
      VpLineCtxType    *pLineCtx = &pDev->lineCtx;
      VpLineInfoType    lineInfo;
      VpLineStateType   lineState = VP_LINE_FXO_LOOP_OPEN;
      bool              liuStatus = FALSE;
      bool              feedDisableStatus = FALSE;
      bool              disconnectStatus = FALSE;

      lineInfo.pLineCtx = pLineCtx;
      lineInfo.pDevCtx = VP_NULL;
      VpGetLineInfo(&lineInfo);

      VpGetLineStatus(pLineCtx, VP_INPUT_LIU, &liuStatus);
      VpGetLineStatus(pLineCtx, VP_INPUT_DISCONNECT, &disconnectStatus);
      VpGetLineStatus(pLineCtx, VP_INPUT_FEED_DIS, &feedDisableStatus);

      /* LIU, feedDisconnect, disconnect and line state table.
       * ----------------------------------------------------------------------------------------------
       *                                       liu    feedDisconnect    disconnect     lineState
       * Idle no FXO call, FXO line connected:  0           0              0           VP_LINE_FXO_OHT
       * Active FXO call , FXO line connected:  0           0              0           VP_LINE_FXO_TALK
       * FXO line disconnected               :  0           1              1           VP_LINE_FXO_OHT
       *
       */
      if((liuStatus         != pDev->liuStatus) ||
         (feedDisableStatus != pDev->feedDisableStatus) ||
         (disconnectStatus  != pDev->disconnectStatus))
      {
         SSLOG_DEBUG("%s: pLineCtx = 0x%08X, pDevCtx = 0x%08X, liu = %d, disconnect = %d, feedDisable = %d\n",
                __FUNCTION__,
                (unsigned int)(unsigned long)pLineCtx,
                (unsigned int)(unsigned long)lineInfo.pDevCtx,
                liuStatus,
                disconnectStatus,
                feedDisableStatus);
      }

      VpGetLineState(pLineCtx, &lineState);

      pDev->liuStatus         = liuStatus;
      pDev->feedDisableStatus = feedDisableStatus;
      pDev->disconnectStatus  = disconnectStatus;

      lineStatus = ((liuStatus && !feedDisableStatus && !disconnectStatus) ||
                    (lineState == VP_LINE_FXO_TALK) ||
                    (lineState == VP_LINE_FXO_LOOP_CLOSE));
   }

   return lineStatus;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkGetDlp
 *
 * PURPOSE:    Implementation of SS get dlp API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    DLP value
 *
 *****************************************************************************/
static int zarlinkGetDlp(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
      return zarlinkSlicGetDlp(devices[endpoints[ept_id].device].locale);

   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkGetElp
 *
 * PURPOSE:    Implementation of SS get elp API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    ELP value
 *
 *****************************************************************************/
static int zarlinkGetElp(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
      return zarlinkSlicGetTxGain(devices[endpoints[ept_id].device].locale);

   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkProcessEvents
 *
 * PURPOSE:    Implementation of SS process events API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    0 on success, err otherwise
 *
 *****************************************************************************/
static int zarlinkProcessEvents(unsigned int ept_id)
{
   VpEventCategoryType category = 0;
   unsigned int        eventid = 0;

   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      VpDevCtxType *pDevCtx   = &devices[endpoints[ept_id].device].dev.zar.devCtx;
      uint8         channelId = devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel].chan;

      zarlinkDoProcessEvents(pDevCtx, &category, &eventid, channelId);
   }
   else if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      VpDevCtxType *pDevCtx   = &devices[endpoints[ept_id].device].dev.zar.devCtx;
      uint8         channelId = devices[endpoints[ept_id].device].dev.zar.daaChannel[endpoints[ept_id].channel].chan;

      zarlinkDoProcessEvents(pDevCtx, &category, &eventid, channelId);
   }

   return 0;
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkSetTestLoad
 *
 * PURPOSE:    Implementation of SS set test load API for Zarlink
 *             devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             enable  - enable/disable test load
 *
 * RETURNS:    none
 *
 *****************************************************************************/
static void zarlinkSetTestLoad(unsigned int ept_id, unsigned int enable)
{
     struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];
     VpSetRelayState( &pDev->lineCtx, enable? VP_RELAY_BRIDGED_TEST : VP_RELAY_NORMAL);
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkShutdownDevice
 *
 * PURPOSE:    Shut down all initialized devices
 *
 * PARAMETERS: device id 
 *             
 * RETURNS:    0 success, other value failed.
 *
 *****************************************************************************/
static int zarlinkShutdownDevice(int deviceId)
{
#if defined(CONFIG_BCM_VOICE_PWRCTL)
    VpDevCtxType *pDevCtx;
    int ret = SS_STATUS_SUCCESS;

    if (devices[deviceId].initialized) 
    {
        pDevCtx = &devices[deviceId].dev.zar.devCtx;
        ret = VpShutdownDevice(pDevCtx);
        if(ret)
            SSLOG_ERR("%s: device%d shutting down failed(error=%d).\n", __func__, deviceId,ret);	
    }
    
    return ret;
#else
    return SS_STATUS_SUCCESS;
#endif
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkSetBoostedLoopCurrent
 *
 * PURPOSE:    Implementation of SS set boosted loop current API for Zarlink
 *             devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             value   - boosted loop current value
 *
 * RETURNS:    0 on success, err otherwise
 *
 *****************************************************************************/
static int zarlinkSetBoostedLoopCurrent(unsigned int ept_id, unsigned int value)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
   {
      struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];
      VpOptionDcFeedParamsType feedParms;

      pDev->boostedLoopCurrent = (value ? 1 : 0);

      /* Set new loop current value */
      feedParms.validMask = VP_OPTION_CFG_ILA;
      feedParms.ila = ( value ? 40000 : 25000 );
      VpSetOption(&pDev->lineCtx, VP_NULL, VP_OPTION_ID_DCFEED_PARAMS, &feedParms );
   }

   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkLineTest
 *
 * PURPOSE:    Implementation of SS line test API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             test_id - id of test (enum ss_line_test_id)
 *             data    - pointer to data to fill in
 *
 * RETURNS:    0 on success, error otherwise
 *
 * NOTES:      This function is called in the context of the work queue thread,
 *             so we can block until completion
 *
 *****************************************************************************/
static int zarlinkLineTest(unsigned int ept_id, unsigned int test_id, void *data)
{
   struct slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.zar;

   if(!pDev->funs->line_test)
   {
      SSLOG_WARNING("%s: no SLIC support\n", __FUNCTION__);
      return -EPERM;
   }

   return pDev->funs->line_test(ept_id, test_id, data);
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkIsRingActive
 *
 * PURPOSE:    Implementation of SS is ring active API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
static int zarlinkIsRingActive(unsigned int ept_id)
{
   bool lineStatus = FALSE;

   if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct daa_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.daaChannel[endpoints[ept_id].channel];

      VpGetLineStatus(&pDev->lineCtx, VP_INPUT_RINGING, &lineStatus);
   }

   return lineStatus;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkGetLoopCurrent
 *
 * PURPOSE:    Implementation of SS get loop current API for Zarlink devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    ss_daa_loop type
 *
 *****************************************************************************/
static enum ss_daa_loop zarlinkGetLoopCurrent(unsigned int ept_id)
{
   VpLineStateType   lineState;
   enum ss_daa_loop  ret = DAA_LOOP_OPEN;

   if(endpoints[ept_id].type == SLIC_TYPE_DAA)
   {
      struct daa_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.daaChannel[endpoints[ept_id].channel];

      VpGetLineState(&pDev->lineCtx, &lineState);

      if(lineState == VP_LINE_FXO_LOOP_CLOSE || lineState == VP_LINE_FXO_TALK)
      {
         ret = DAA_LOOP_CLOSED;
      }
   }
   return ret;
}


/****************************************************************************
 * FUNCTION:   zarlinkWaitForEvent
 *
 * PURPOSE:    Waiting for specific event category and event Id on device.
 *             USED ONLY DURING DEVICE INITIALIZATION!
 *
 * PARAMETERS: pZDevCtx  - VpDevCtxType
 *             category  - Event Category to wait for
 *             event     - Event Id to wait for
 *
 * RETURNS:    TRUE  - Event occurred.
 *             FALSE - Event did not occur.
 *
 ***************************************************************************/
static int zarlinkWaitForEvent(VpDevCtxType* pZDevCtx, VpEventCategoryType category, unsigned int event)
{
   VpEventCategoryType catid = 0;
   unsigned int        eventid = 0;
   unsigned int        i;

   SSLOG_DEBUG("%s: expecting (%s, %d)\n", __FUNCTION__, ss_map_name(event, vpevtname_map), category);
   for(i = 0; i < SLIC_INIT_TIMEOUT; i++)
   {
      /* Always use device channel 0 for initialization */
      zarlinkDoProcessEvents(pZDevCtx, &catid, &eventid, 0);

      if((catid == category) && (eventid == event))
         return 1;

      msleep(10);
   }

   /* Could not find any events if we reach here */
   return 0;
}


/****************************************************************************
 * FUNCTION:   zarlinkDoProcessEvents
 *
 * PURPOSE:    Call VpApiTick and process events.
 *
 * PARAMETERS:
 *
 * RETURNS:    none
 *
 ***************************************************************************/
static void zarlinkDoProcessEvents(VpDevCtxType* pDevCtx, VpEventCategoryType *category, unsigned int *eventid, unsigned int deviceChan)
{
   VpDeviceInfoType      deviceInfo;
   VpStatusType          status;
   VpEventType           pEvent;
   VpOptionEventMaskType pOptions;
   bool                  vpApiEventPending = FALSE;

   /* Get device info */
   deviceInfo.pLineCtx = VP_NULL;
   deviceInfo.pDevCtx  = pDevCtx;
   VpGetDeviceInfo(&deviceInfo);

   /* Note: Make exception for LE89010, because physical channel is 1, but it is single channel. */
   if((deviceChan != 0) && (deviceInfo.productCode != 0x2)) /* VP890_DEV_PCN_89010 */
      return;

   status = VpApiTick(pDevCtx, &vpApiEventPending);
   if((status != VP_STATUS_SUCCESS) || !vpApiEventPending)
      return;

   while(VpGetEvent(pDevCtx, &pEvent))
   {
      /* Expand this as needed, checking other parameters of VpEventType as required. */
      if(pEvent.eventCategory == VP_EVCAT_RESPONSE)
      {
         SSLOG_DEBUG("%s: Received %s event\n", __FUNCTION__, ss_map_name(pEvent.eventId, vpevtname_map));

         if(pEvent.eventId == VP_LINE_EVID_RD_OPTION)
         {
            VpGetResults(&pEvent, &pOptions);
            SSLOG_DEBUG("%s: Zarlink Event Mask: faults: 0x%04x\t signaling 0x%04x\n", __FUNCTION__, pOptions.faults, pOptions.signaling);
            SSLOG_DEBUG("%s: Zarlink Event Mask: response: 0x%04x\t test 0x%04x\n", __FUNCTION__, pOptions.response, pOptions.test);
            SSLOG_DEBUG("%s: Zarlink Event Mask: process: 0x%04x\t fxo 0x%04x\n", __FUNCTION__, pOptions.process, pOptions.fxo);
         }

         /* Save RESPONSE event category and event id retrieved. Used for Device Init purposes. */
         *category = pEvent.eventCategory;
         *eventid  = pEvent.eventId;
         return;
      }
      else if(pEvent.eventCategory == VP_EVCAT_TEST)
      {
         switch(pEvent.eventId)
         {
            case VP_LINE_EVID_TEST_CMP:
            case VP_LINE_EVID_ABORT:
               zarlinkHandleTestEvent(&pEvent);
               break;
         }
      }
      else if(pEvent.eventCategory == VP_EVCAT_SIGNALING)
      {
         /* Ignore */
      }
      else
         SSLOG_WARNING("%s: Unexpected Event from SLIC - Category: %d EventId: %d\n", __FUNCTION__, pEvent.eventCategory, pEvent.eventId);
   } /* while */
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkInitDeviceCommon
 *
 * PURPOSE:    Initialize Zarlink SLIC/SLAC device.
 *
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, err otherwise
 *
 ****************************************************************************/
static int zarlinkInitDeviceCommon(unsigned int deviceId)
{
   struct slic_device_drv *pDev = &devices[deviceId].dev.zar;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;
   unsigned int            i;
   VpDevCtxType           *pDevCtx = &pDev->devCtx;
   VpStatusType            status;

   SSLOG_INFO("%s: Initializing device %d\n", __FUNCTION__, deviceId);
   if(!slicCfg)
   {
      SSLOG_ERR("%s: No slicCfg defined for device %d\n", __FUNCTION__, deviceId);
      return -EINVAL;
   }

   /* Create the API-2 device */
   status = VpMakeDeviceObject(pDev->deviceType, pDev->mspiDevId, pDevCtx, &pDev->devObj);
   if(status != VP_STATUS_SUCCESS)
   {
      SSLOG_ERR("%s: VpMakeDeviceObject failed (%d)\n", __FUNCTION__, status);
      return -ENOMEM;
   }

   /* Create FXS line objects */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      SSLOG_DEBUG("%s: creating FXS line object, termtype %d, chan %d\n",
             __FUNCTION__, pDev->slicChannel[i].fxsTermType,
             pDev->slicChannel[i].chan);
      status = VpMakeLineObject(pDev->slicChannel[i].fxsTermType,
                                pDev->slicChannel[i].chan,
                                &(pDev->slicChannel[i].lineCtx),
                                &(pDev->slicChannel[i].lineObj),
                                pDevCtx);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpMakeLineObject failed (%d)\n", __FUNCTION__, status);
         return -ENOMEM;
      }
   }

   /* Create FXO line objects */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      SSLOG_DEBUG("%s: creating DAA line object, termtype %d, chan %d\n",
             __FUNCTION__, pDev->daaChannel[i].fxoTermType,
             pDev->daaChannel[i].chan);
      status = VpMakeLineObject(pDev->daaChannel[i].fxoTermType,
                                pDev->daaChannel[i].chan,
                                &(pDev->daaChannel[i].lineCtx),
                                &(pDev->daaChannel[i].lineObj),
                                pDevCtx);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpMakeLineObject failed (%d)\n", __FUNCTION__, status);
         return -ENOMEM;
      }
   }

   /* Initialize the device */
   status = VpInitDevice(pDevCtx,
                         pDev->pDevProfile,
                         VP_PTABLE_NULL,
                         pDev->pDcProfile,
                         pDev->pRingProfile,
                         VP_PTABLE_NULL,
                         VP_PTABLE_NULL);
   if(status != VP_STATUS_SUCCESS)
   {
      SSLOG_ERR("%s: VpInitDevice failed (%d)\n", __FUNCTION__, status);
      return -EINVAL;
   }

   /* Check if VP_DEV_EVID_DEV_INIT_CMP occurred */
   if(!zarlinkWaitForEvent(pDevCtx, VP_EVCAT_RESPONSE, VP_DEV_EVID_DEV_INIT_CMP))
   {
      SSLOG_ERR("%s: No VP_DEV_EVID_DEV_INIT_CMP event received. Device "
                "initialization was not completed.\n", __FUNCTION__);
      return -EINVAL;
   }

   SSLOG_INFO("%s: device %d initialized.\n", __FUNCTION__, deviceId);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   zarlinkInitLinesCommon
 *
 * PURPOSE:    Initialize lines of Zarlink device with dual lines.
 *
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, err otherwise
 *
 *****************************************************************************/
static int zarlinkInitLinesCommon(unsigned int deviceId)
{
   struct slic_device_drv *pDev = &devices[deviceId].dev.zar;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;
   unsigned int            channelId;
   unsigned int            i;
   VpOptionTimeslotType    timeslot;
   VpOptionAbsGainType     fxsGainType;
   VpOptionCriticalFltType criticalFlt; /* Device option */
   VpOptionEventMaskType   eventMask;
   VpDevCtxType           *pDevCtx = &pDev->devCtx;
   VpLineCtxType          *pLineCtx = NULL;
   VpStatusType            status;

   /* enable desired events of the API here */
   VpMemSet(&eventMask, 0xFF, sizeof(VpOptionEventMaskType));
   eventMask.faults    = VP_EVENT_MASK_ALL;
   eventMask.response  = ~(VP_EVID_CAL_CMP);
   eventMask.signaling = ~(VP_LINE_EVID_HOOK_OFF | VP_LINE_EVID_HOOK_ON | VP_LINE_EVID_PULSE_DIG | VP_LINE_EVID_STARTPULSE | VP_LINE_EVID_FLASH);
   eventMask.test      = ~(VP_LINE_EVID_TEST_CMP);
   eventMask.process   = VP_EVENT_MASK_ALL;
   eventMask.fxo       = VP_EVCAT_FXO_UNMASK_ALL;
   eventMask.packet    = VP_EVENT_MASK_ALL;

   SSLOG_INFO("%s: Locale set to %d\n", __FUNCTION__, pDev->locale);

   /* Initialize FXS line */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      pLineCtx    = &(pDev->slicChannel[i].lineCtx);
      channelId   = pDev->slicChannel[i].chan;
      timeslot.tx = pDev->slicChannel[i].txTimeSlot;
      timeslot.rx = pDev->slicChannel[i].rxTimeSlot;

      SSLOG_INFO("%s: Initializing FXS line %d\n", __FUNCTION__, channelId);
      status = VpInitLine(pLineCtx,
                          zarlinkFxsGetLocale(pDev->deviceType, pDev->locale, pDev->slicChannel[i].codecType),
                          pDev->pDcProfile,
                          pDev->pRingProfile);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpInitLine failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      /* Check if VP_LINE_EVID_LINE_INIT_CMP occurred */
      if(!zarlinkWaitForEvent(pDevCtx, VP_EVCAT_RESPONSE, VP_LINE_EVID_LINE_INIT_CMP))
      {
         SSLOG_ERR("%s: No VP_LINE_EVID_LINE_INIT_CMP event recieved. Line "
                   "initialization was not completed\n", __FUNCTION__);
         return -EINVAL;
      }

      /* Set the initial line state */
      status = VpSetLineState(pLineCtx, VP_LINE_STANDBY);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpSetLineState failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      status = VpSetOption(VP_NULL, pDevCtx, VP_OPTION_ID_EVENT_MASK, &eventMask);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpSetOption failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      /* Calibrate the line */
      status = VpCalLine(pLineCtx);
      if(status == VP_STATUS_SUCCESS)
      {
         /* Check if VP_EVID_CAL_CMP occurred */
         if(!zarlinkWaitForEvent(pDevCtx, VP_EVCAT_RESPONSE, VP_EVID_CAL_CMP))
         {
            SSLOG_ERR("%s: No VP_EVID_CAL_CMP event received. VpCalLine was "
                  "not completed for deviceId %d\n", __FUNCTION__, deviceId);
            return -EINVAL;
         }
      }
      else if(status != VP_STATUS_FUNC_NOT_SUPPORTED)
      {
         SSLOG_ERR("%s: VpCalLine failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      SSLOG_DEBUG("%s: FXS line %d, RX timeslot %d, TX timeslot %d\n", __FUNCTION__, channelId, timeslot.rx, timeslot.tx);

      /* Don't give device context (just give NULL) if you are configuring any parameters for a specific line */
      status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_TIMESLOT, (void*)&timeslot);
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);

      /* First time always try whatever codec type is set.
       * If we get an invalid argument error we try linear */
      status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_CODEC, (void*)&pDev->slicChannel[i].codecType);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);
         if(status == VP_STATUS_INVALID_ARG)
         {
            SSLOG_WARNING("%s: Defaulting to Linear codec\n", __FUNCTION__);
            pDev->slicChannel[i].codecType = VP_OPTION_LINEAR;
            status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_CODEC, (void*)&pDev->slicChannel[i].codecType);
            if(status != VP_STATUS_SUCCESS)
            {
               SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);
            }
         }
      }

      /* Configures FXS gain. Multiply by 10 because Zarlink defines 10 as 1dB */
      fxsGainType.gain_DToA = 10 * zarlinkSlicGetDlp(pDev->locale);
      fxsGainType.gain_AToD = 10 * zarlinkSlicGetTxGain(pDev->locale);
      SSLOG_DEBUG("%s: FXS channel %d, Rx Gain %d, Tx Gain %d\n", __FUNCTION__, channelId, fxsGainType.gain_DToA/10, fxsGainType.gain_AToD/10);
      status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_ABS_GAIN, (void*)&(fxsGainType));
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);

      SSLOG_INFO("%s: FXS line %d initialized.\n", __FUNCTION__, channelId);
   }

   /* Initialize FXO line */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      pLineCtx    = &(pDev->daaChannel[i].lineCtx);
      channelId   = pDev->daaChannel[i].chan;
      timeslot.tx = pDev->daaChannel[i].txTimeSlot;
      timeslot.rx = pDev->daaChannel[i].rxTimeSlot;

      SSLOG_INFO("%s: Initializing FXO line %d\n", __FUNCTION__, channelId);

      status = VpInitLine(pLineCtx,
                          zarlinkDaaGetLocale(pDev->deviceType, pDev->locale),
                          zarlinkDaaGetDialLocale(pDev->deviceType, pDev->locale),
                          VP_PTABLE_NULL);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpInitLine failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      /* Check if VP_LINE_EVID_LINE_INIT_CMP occurred */
      if(!zarlinkWaitForEvent(pDevCtx, VP_EVCAT_RESPONSE, VP_LINE_EVID_LINE_INIT_CMP))
      {
         SSLOG_ERR("%s: No VP_LINE_EVID_LINE_INIT_CMP event received. Line "
               "initialization was not completed\n", __FUNCTION__);
         return -EINVAL;
      }

      status = VpSetLineState(pLineCtx, VP_LINE_FXO_LOOP_OPEN);
      if(status != VP_STATUS_SUCCESS)
      {
         SSLOG_ERR("%s: VpSetLineState failed (%d)\n", __FUNCTION__, status);
         return -EINVAL;
      }

      SSLOG_DEBUG("%s: FXO line %d, RX timeslot %d, TX timeslot %d\n", __FUNCTION__, channelId, timeslot.rx, timeslot.tx);
      status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_TIMESLOT, (void*)&timeslot);
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);

      status = VpSetOption(pLineCtx, VP_NULL, VP_OPTION_ID_CODEC, (void*)&pDev->daaChannel[i].codecType);
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s [%d]: VpSetOption failed (%d)\n", __FUNCTION__, __LINE__, status);

      SSLOG_INFO("%s: FXO line %d initialized.\n", __FUNCTION__, channelId);
   }

   /* Disable Thermal Fault Auto-Disconnect at Device Level */
   criticalFlt.acFltDiscEn    = FALSE;
   criticalFlt.dcFltDiscEn    = FALSE;
   criticalFlt.thermFltDiscEn = FALSE;
   status = VpSetOption(VP_NULL, pDevCtx, VP_DEVICE_OPTION_ID_CRITICAL_FLT, &criticalFlt);
   if(status != VP_STATUS_SUCCESS)
   {
      if(status == VP_STATUS_OPTION_NOT_SUPPORTED)
         SSLOG_WARNING("%s: VpSetOption for criticalFlt not supported\n", __FUNCTION__);
      else
         SSLOG_ERR("%s: VpSetOption for criticalFlt failed (%d)\n", __FUNCTION__, status);
   }

   return 0;
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkDeinitCommon
 *
 * PURPOSE:    De-initialize Zarlink SLIC/SLAC device.
 *
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, err otherwise.
 *
 *****************************************************************************/
static int zarlinkDeinitCommon(unsigned int deviceId)
{
   struct slic_device_drv *pDev = &devices[deviceId].dev.zar;
   VpDevCtxType           *pDevCtx = &devices[deviceId].dev.zar.devCtx;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;
   unsigned int            i;
   VpStatusType            status;

   /* Deinitialize the FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      SSLOG_INFO("%s: Deinitializing FXS line %d\n", __FUNCTION__, pDev->slicChannel[i].chan);

      status = VpSetLineState(&pDev->slicChannel[i].lineCtx, VP_LINE_DISCONNECT);
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s: VpSetLineState failed (%d)\n", __FUNCTION__, status);
   }

   /* Deinitialize the FXO lines */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      SSLOG_INFO("%s: Deinitializing FXS line %d\n", __FUNCTION__, pDev->daaChannel[i].chan);

      status = VpSetLineState(&pDev->daaChannel[i].lineCtx, VP_LINE_FXO_LOOP_OPEN);
      if(status != VP_STATUS_SUCCESS)
         SSLOG_ERR("%s: VpSetLineState failed (%d)\n", __FUNCTION__, status);
   }

   /* reset the device */
   SSLOG_INFO("%s: Resetting device %u\n", __FUNCTION__, deviceId);
   VpShutdownDevice( pDevCtx ); 

   return 0;
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkGetCodecType
 *
 * PURPOSE:    Retrieve codec type specified.
 *
 * PARAMETERS: VP_VOICE_CHANNEL pointer
 *
 * RETURNS:    Codec type.
 *
 *****************************************************************************/
static VpOptionCodecType zarlinkGetCodecType(VD_VOICE_CHANNEL* pChannel)
{
   unsigned int i;
   for(i = 0; i < ARRAY_SIZE(pcm_mode_map); i++)
   {
      if(pChannel->sampleComp == pcm_mode_map[i].comp &&
         pChannel->sampleRate == pcm_mode_map[i].rate)
      {
         return pcm_mode_map[i].zarlink_codec;
      }
   }

   SSLOG_WARNING("%s: Couldn't map mode.\n", __FUNCTION__);
   return VP_OPTION_LINEAR;
}

/*****************************************************************************
 *
 * FUNCTION:    zarlinkDumpReg
 *
 * PURPOSE:     dump the SLAC registers
 *
 * PARAMETERS:  endpoint number
 *
 * RETURNS:     none.
 *
 *****************************************************************************/
static void zarlinkDumpReg(unsigned int ept_id)
{
    VpDevCtxType *pDevCtx   = &devices[endpoints[ept_id].device].dev.zar.devCtx;
    if( !pDevCtx )
    {
    	 SS_DEBUG_PRINT("Error:%s, NULL pDevCtx\r\n",__FUNCTION__);
    	 return;
    }    	
    	
    if( VpRegisterDump(pDevCtx) != VP_STATUS_SUCCESS )
    {
   	   SS_DEBUG_PRINT("Function not supported or failed on this line.\n");
    }

    return;
}
/*****************************************************************************
 *
 * FUNCTION:   zarlinkRdWrReg
 *
 * PURPOSE:    read or write reg of the endpoint based on the address and length
 *
 * PARAMETERS: endpoint ID, string  on ecVal, regAddr,lenth for read or content for write
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void zarlinkRdWrReg(unsigned int ept_id, char *str)
{
   int           iCnt = 0;
   char          *strRw, *p1 = NULL;
   unsigned int  regLen, i, val;      /* read: byte trying to read from */
   unsigned char bufferPtr[DEBUG_STR_LEN];
   struct slic_device_drv *pZDriver;

   p1 = strsep(&str, " ");
   while(p1 != NULL && iCnt < DEBUG_STR_LEN){
       if( NULL != p1 )
       {
           sscanf(p1, "%x", &val);
           bufferPtr[iCnt++] = val;
       }
       p1 = strsep(&str, " ");
   }

   if( iCnt < 3)
   {
     goto help;
   }
   
   if( bufferPtr[0] > 3) /* value: 0x01 for chan 1, 0x02 for chan 2, 0x03 for both */
   {
      SS_DEBUG_PRINT("%s: Error: unknow ecVal(%d)( <=3 always! ).\n", __FUNCTION__, bufferPtr[0]);
      return;
   }

   if( bufferPtr[1] & 0x01 ) /* odd=read, even=write command */
   {   
      strRw  = "Read";
      regLen = bufferPtr[2];
      if(regLen > sizeof( bufferPtr ) - 2)
      {
        regLen = sizeof( bufferPtr ) - 2;
        SS_DEBUG_PRINT("%s: read too many registers.Shows only %d registers.\n", __FUNCTION__, (int)regLen);
      }       
   }
   else
   {
       strRw="Write";
       regLen = iCnt - 2;
   }
   
   pZDriver = &devices[endpoints[ept_id].device].dev.zar;
   if( !pZDriver )
   {
      SS_DEBUG_PRINT("Error: %s channel%d device driver error.\n", __FUNCTION__, ept_id);
      return;
   }

   SS_DEBUG_PRINT("%s: RegAddr 0x%x\n",strRw, bufferPtr[1]);
   /* Zarlink takes two register IDs represent one register. Even number to write, odd number to read.
      For example: ZL88601, its timeslot register addresses are:
      TX write = 0x40   RX write = 0x42
      TX read  = 0x41   RX read  = 0x43*/
    VpMpiCmd( pZDriver->mspiDevId, (uint8)bufferPtr[0], (uint8)bufferPtr[1], regLen, &bufferPtr[2] );
    for( i = 0; i < regLen; i++ )
    {
        SS_DEBUG_PRINT("Reg[%03d]=0x%02X\n", i, (unsigned int)bufferPtr[i+2]);
    }

   return;

help:
   SS_DEBUG_PRINT("%s:Wrong number or format of parameters.\n",__FUNCTION__);
   SS_DEBUG_PRINT("use command:\necho \"0xEcVal 0xRegAddr 0xValue\">reg%u to write to line%u.\n",ept_id,ept_id);
   SS_DEBUG_PRINT("echo \"0xEcVal 0xRegAddr 0xLength\">reg%u to read from line%u.\n",ept_id,ept_id);
   return;
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkLineRing
 *
 * PURPOSE:    ring on/off based on the endpt
 *
 * PARAMETERS: endpoint ID,  "0" or "1"
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void zarlinkLineRing(unsigned int ept_id,char *str)
{
   int           ringStart;
   
   struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].dev.zar.slicChannel[endpoints[ept_id].channel];   
   if( !pDev )
   {
      SS_DEBUG_PRINT("Error: %s channel%d info pointer NULL.\n", __FUNCTION__, ept_id);
   	  return;
   }

   if( sscanf(str,"%d",&ringStart) != 1)
   {
     goto help;
   }
   
   if( ringStart )
   {
   	 VpSetLineState( &pDev->lineCtx, VP_LINE_RINGING );
   }
   else 
   {
   	 VpSetLineState( &pDev->lineCtx, VP_LINE_OHT );
   }	
   
   SS_DEBUG_PRINT("ringing is forced %s at line%u\n",ringStart>0 ? "on":"off",ept_id);
   return;
help:
   SS_DEBUG_PRINT("%s:Wrong number or format of parameters.\n",__FUNCTION__);
   SS_DEBUG_PRINT("use command:\necho \"1\">ring%d to ring on the line %d.\n",ept_id,ept_id);
   SS_DEBUG_PRINT("echo \"0\">ring%d to ring off the line %d.\n",ept_id,ept_id);
   return;	
}
/****************************************************************************
* Weak functions
****************************************************************************/
int __weak zarlinkLineTestCommon(unsigned int ept_id, unsigned int test_id, void *data)
{
   SSLOG_WARNING("%s: not implemented\n", __FUNCTION__);
   return 0;
}

void __weak zarlinkHandleTestEvent(VpEventType *pEvent) { }
