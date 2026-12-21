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
 ****************************************************************************
 * Implementation of API for Silabs slics.
 ****************************************************************************/

#include <linux/version.h>
#include <bcm_slicslac.h>
#include <slicslac_private.h>
#include <slicslac_silabs.h>
#include <linux/timekeeper_internal.h>
#include <linux/time.h>
/****************************************************************************
* Local types
****************************************************************************/
struct silabs_funs_map
{
   int                   type;
   struct silabs_funs    funs;
};

/****************************************************************************
* Local function declaration
****************************************************************************/
/* Api functions */
static int  silabsInit(unsigned int deviceId, VRG_COUNTRY country, VOICE_CARD_PARMS *vp);
static int  silabsDeinit(unsigned int deviceId);
static int  silabsModeControl(unsigned int ept_id, unsigned int mode);
static int  silabsPhaseReversalControl(unsigned int ept_id, unsigned int value);
static int  silabsIsOffhook(unsigned int ept_id);
static int  silabsGetDlp(unsigned int ept_id);
static int  silabsGetElp(unsigned int ept_id);
static int  silabsLineTest(unsigned int ept_id, unsigned int test_id, void *data);
static int  silabsIsRingActive(unsigned int ept_id);
static enum ss_daa_loop silabsGetLoopCurrent(unsigned int ept_id);
static void silabsDumpRam(unsigned int ept_id);
static void silabsDumpReg(unsigned int ept_id);
static void silabsRdWrRam(unsigned int ept_id, char *str);
static void silabsRdWrReg(unsigned int ept_id, char *str);
static void silabsLineRing(unsigned int ept_id,char *str);
static unsigned int silabsGetRamMaxNum( proslicChanType_ptr hProslic );
/* Helper functions */
static int  silabsInitDeviceCommon(unsigned int deviceId);
static int  silabsInitLinesCommon(unsigned int deviceId);
static int  silabsDeinitCommon(unsigned int deviceId);
static void silabsPostInitCfg(struct si_slic_device_drv *pDev, const struct ssdev_cfg *slicCfg);
static enum si_pcm_mode silabsGetPcmMode(VD_VOICE_CHANNEL *pChannel);
static enum si_locale silabsGetLocale(VRG_COUNTRY country);
static struct silabs_funs* silabsGetFuns(int type);
static int silabsTimerWrapper(void *hTimer, int tmsec);
static int silabsTimeElapsedWrapper(void *hTimer, void *startptr, int *out);
static int silabsGetTimeWrapper(void *hTimer, void *time);
static void silabsRingUnblock( struct timer_list *arg );
static void silabsSetTestLoad(unsigned int ept_id, unsigned int value);
static int silabsShutdownDevice(int);

extern int ProSLIC_testLoadTest( SiVoiceChanType_ptr pProslic, int value, unsigned int timeOffhookMsec );
extern void bcm_spi_voice_device_reset(int index,unsigned int active_delay, unsigned int post_delay);
extern void bcm_spi_voice_reset_all_dev(int active);
extern int pmc_pcm_apply_poweron_delay(int delay_ms);

/****************************************************************************
* Local variables
****************************************************************************/
static int daisychain_spi_reserved;
#if defined(CONFIG_BCM_VOICE_PWRCTL)
static bool device_shutdown_flag;
static DEFINE_MUTEX(shutdown_mutex);
#endif

/* This is the generic Silabs API implementation of SLIC funs */
const struct ss_slicfuns ss_silabs_funs = {
   .init                     = silabsInit,
   .deinit                   = silabsDeinit,
   .mode_control             = silabsModeControl,
   .phase_reversal_control   = silabsPhaseReversalControl,
   .is_offhook               = silabsIsOffhook,
   .get_dlp                  = silabsGetDlp,
   .get_elp                  = silabsGetElp,
   .line_test                = silabsLineTest,

   /* DAA-specific functions */
   .is_ring_active           = silabsIsRingActive,
   .get_loop_current         = silabsGetLoopCurrent,

   /* debug */
   .dump_ram                 = silabsDumpRam,
   .dump_reg                 = silabsDumpReg,
   .readwrite_ram            = silabsRdWrRam,
   .readwrite_reg            = silabsRdWrReg,
   .line_ring                = silabsLineRing,
   .set_test_load            = silabsSetTestLoad,
   .shutdown_device          = silabsShutdownDevice,
};

#define SI_MAX_REG_ID    127

#define SI_COMMON_FUNS    siCommonModeControl, siCommonPhaseReversalControl, siCommonIsOffhook, siCommonIsRingActive, siCommonGetLoopCurrent
#define SI_COMMON_LT      siCommonLineTest
static struct silabs_funs_map funs_map[] = {
   /* Board type               Init function     Mode control           Phase reversal control  Is offhook          Is ring active         Get loop current         Line test     */
   { VD_SILABS_3050,      { daaSi3050Init,    daaSi3050ModeControl,  NULL,                   daaSi3050IsOffhook, daaSi3050IsRingActive, daaSi3050GetLoopCurrent, NULL           }, },
   { VD_SILABS_32172_ISI, { slicSi32172Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32173_ISI, { slicSi32173Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32176,     { slicSi32176Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32178,     { slicSi32178Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32261,     { slicSi32261Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32267,     { slicSi32267Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32182_ISI, { slicSi32182Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32184,     { slicSi32184Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32280_ISI, { slicSi32280Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32281_ISI, { slicSi32281Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32282,     { slicSi32282Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32284_ISI, { slicSi32284Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32286,     { slicSi32286Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32192_ISI, { slicSi32192Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32291_ISI, { slicSi32291Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32293,     { slicSi32293Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32295_ISI, { slicSi32295Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
   { VD_SILABS_32297,     { slicSi32297Init,  SI_COMMON_FUNS,                                                                                                    SI_COMMON_LT   }, },
};

static struct si_codec_mode_map pcm_mode_map[] = {
   { VD_VC_COMP_LINEAR, VD_VC_8KHZ,   SI_PCM_LINEAR     },
   { VD_VC_COMP_LINEAR, VD_VC_16KHZ,  SI_PCM_LINEAR_WB  },
   { VD_VC_COMP_ULAW,   VD_VC_8KHZ,   SI_PCM_ULAW       },
   { VD_VC_COMP_ALAW,   VD_VC_8KHZ,   SI_PCM_ALAW       },
};

static struct si_id_map locale_map[] = {
#define COUNTRY_ARCHIVE_MAKE_NAME( country )   { VRG_COUNTRY_##country, SI_##country },
   #include <countryArchive.h>
};

/****************************************************************************
* Function implementation
****************************************************************************/

/*****************************************************************************
 *
 * FUNCTION:   silabsInit
 *
 * PURPOSE:    Implementation of SS init API for Silabs devices
 *
 * PARAMETERS: deviceId    - id of device in boardparms table
 *             country     - country id
 *             vp - voice boardparms
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
static int silabsInit(unsigned int deviceId, VRG_COUNTRY country, VOICE_CARD_PARMS *vp)
{
   unsigned int ctrlState = 0;
   unsigned int status = 0, i, chanId = 0;
   struct si_slic_device_drv *pSiDriver = &devices[deviceId].dev.si;
   const struct ssdev_cfg *slicCfg = devices[deviceId].cfg;
   struct silabs_funs *slicFuns = NULL;

   slicFuns = silabsGetFuns(vp->voiceDevice[deviceId].voiceDeviceType);
   if(!slicFuns)
   {
      SSLOG_WARNING("%s: No functions for device %d type %d\n", __FUNCTION__, deviceId, vp->voiceDevice[deviceId].voiceDeviceType);
      return 0;
   }
   if(devices[deviceId].initialized)
   {
      SSLOG_NOTICE("%s: device %d already initialized\n", __FUNCTION__, deviceId);
      return 0;
   }

   pSiDriver->funs            = slicFuns;
   pSiDriver->deviceId        = device_ids[vp->voiceDevice[deviceId].voiceDeviceType]++;
   pSiDriver->locale          = country;
   pSiDriver->mspiDevId       = vp->voiceDevice[deviceId].spiCtrl.spiDevId;
   pSiDriver->requiresReset   = vp->voiceDevice[deviceId].requiresReset ? TRUE : FALSE;
   pSiDriver->siLocale        = silabsGetLocale(country);
   pSiDriver->daisychain      = vp->flags & FLAG_DAISY_CHAIN;

   switch( vp->deviceProfile )
   {
      case VD_FLYBACK:          pSiDriver->deviceProfile = SILABS_FLYBACK;         break;
      case VD_BUCKBOOST:        pSiDriver->deviceProfile = SILABS_BUCKBOOST;       break;
      case VD_QCUK:             pSiDriver->deviceProfile = SILABS_QCUK;            break;
      case VD_LCQCUK:           pSiDriver->deviceProfile = SILABS_LCQCUK;          break;
      case VD_FIXEDRAIL:        pSiDriver->deviceProfile = SILABS_FIXEDRAIL;       break;
      case VD_FB_TSS:           pSiDriver->deviceProfile = SILABS_FB_TSS;          break;
      case VD_FB_TSS_ISO:       pSiDriver->deviceProfile = SILABS_FB_TSS_ISO;      break;
      case VD_PMOS_BUCK_BOOST:  pSiDriver->deviceProfile = SILABS_PMOS_BUCK_BOOST; break;
      case VD_LCCB:             pSiDriver->deviceProfile = SILABS_LCCB;            break;
      case VD_LCUB:             pSiDriver->deviceProfile = SILABS_LCUB;            break;
      default:                     pSiDriver->deviceProfile = SILABS_UNDEFINED;       break;
   }

   /* Configure FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      pSiDriver->slicChannel[i].pcmMode     = silabsGetPcmMode(&vp->voiceDevice[deviceId].channel[chanId]);
      pSiDriver->slicChannel[i].txTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[0],
                                                  (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[1]) / 2;
      pSiDriver->slicChannel[i].rxTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[0],
                                                  (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[1]) / 2;
      pSiDriver->slicChannel[i].chan        = chanId;

      endpoints[num_epts].device = deviceId;
      endpoints[num_epts].channel = i;
      endpoints[num_epts].type = SLIC_TYPE_FXS;
      num_epts++;
      chanId++;
   }

   /* Configure DAA lines */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      pSiDriver->daaChannel[i].pcmMode     = silabsGetPcmMode(&vp->voiceDevice[deviceId].channel[chanId]);
      pSiDriver->daaChannel[i].txTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[0],
                                                 (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.txTimeslot[1]) / 2;
      pSiDriver->daaChannel[i].rxTimeSlot  = min((unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[0],
                                                 (unsigned int)vp->voiceDevice[deviceId].channel[chanId].cfg.pcm.ts.rxTimeslot[1]) / 2;
      pSiDriver->daaChannel[i].chan        = chanId;

      endpoints[num_epts].device = deviceId;
      endpoints[num_epts].channel = i;
      endpoints[num_epts].type = SLIC_TYPE_DAA;
      num_epts++;
      chanId++;
   }

   /* SPI setup for SLAC */
   if(vp->flags & FLAG_ISI_SUPPORT)
   {
      /* 
         unset the default GATE_CLK_SSOFF bit because ISI need SPI clk always running 
      */
      ctrlState = SPI_CONTROLLER_STATE_SET;
      status = bcm_spi_voice_reserve_dev_ex(MSPI_BUS_ID, pSiDriver->mspiDevId, 2000000, SPI_MODE_1, ctrlState);
   }
   else
   {
      if( !daisychain_spi_reserved )
      {
        ctrlState = SPI_CONTROLLER_STATE_SET | SPI_CONTROLLER_STATE_GATE_CLK_SSOFF;
        status = bcm_spi_voice_reserve_dev_ex(MSPI_BUS_ID, pSiDriver->mspiDevId, MSPI_CLK_FREQUENCY, SPI_MODE_3, ctrlState);
        if( !status && vp->flags & FLAG_DAISY_CHAIN )
           daisychain_spi_reserved = 1;
      }
   }

   if(status != SPI_STATUS_OK)
   {
      SSLOG_CRIT("%s: Error reserving SPI channel for SLIC - %d\n", __FUNCTION__, status);
      goto err;
   }

   SSLOG_INFO("%s: Initializing %s device %d...\n", __FUNCTION__, slicCfg->name, deviceId);

   /* Reset the device */
   if(pSiDriver->requiresReset)
         bcm_spi_voice_device_reset(vp->voiceDevice[deviceId].spiCtrl.spiIndex, RST_ACTIVE_DELAY, RST_POST_DELAY);

   /* Call the driver-specific initialization */
   if(!slicFuns->init)
      SSLOG_WARNING("%s: No SLIC init function for %s device %d\n", __FUNCTION__, slicCfg->name, deviceId);
   else if((*slicFuns->init)(pSiDriver))
   {
      SSLOG_ERR("%s [%d]: Error while initializing!\n", __FUNCTION__, __LINE__);
      goto err_cleanup_spi;
   }

   /* We have just configured the per-driver settings. Do any post
    * configuration with the new data before calling the global
    * initialization. */
   silabsPostInitCfg(pSiDriver, slicCfg);

   /* Special case for Si3050, which does not use ProSLIC at all. Since all the
    * initialization has occurred already, end here. */
   if(slicCfg->type == VD_SILABS_3050)
      goto out;

   /* Initialize the global device settings and FXS lines */
   if(silabsInitDeviceCommon(deviceId))
   {
      SSLOG_ERR("%s [%d]: Error while initializing device %d\n", __FUNCTION__, __LINE__, deviceId);
      goto err_cleanup_spi;
   }
   if(silabsInitLinesCommon(deviceId))
   {
      SSLOG_ERR("%s [%d]: Error while initializing lines for device %d\n", __FUNCTION__, __LINE__, deviceId);
      goto err_cleanup_device;
   }

out:
   devices[deviceId].initialized = 1;
   SSLOG_INFO("%s: Completed initialization for %s device %d\n", __FUNCTION__, slicCfg->name, deviceId);
   return 0;

err_cleanup_device:
   if(slicCfg->type != VD_SILABS_3050)
      silabsDeinitCommon(deviceId);
err_cleanup_spi:
   bcm_spi_voice_release_dev(MSPI_BUS_ID, pSiDriver->mspiDevId && 0xFF);
err:
   return -1;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsDeinit
 *
 * PURPOSE:    Implementation of SS deinit API for Silabs devices
 *
 * PARAMETERS: deviceId - id of device in boardparms table
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
static int silabsDeinit(unsigned int deviceId)
{
   struct si_slic_device_drv *pSiDriver = &devices[deviceId].dev.si;
   const struct ssdev_cfg *slicCfg      = devices[deviceId].cfg;

   if(!devices[deviceId].initialized)
      return 0;

   SSLOG_INFO("%s: Deinit %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);

   /* Special case for Si3050, which does not use ProSLIC at all */
   if(slicCfg->type != VD_SILABS_3050 && silabsDeinitCommon(deviceId))
      SSLOG_ERR("%s: Error while deinitializing %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);
   else
      SSLOG_INFO("%s: Completed deinitialization of %s device %d\n", __FUNCTION__, slicCfg->name, device_ids[slicCfg->type]);

   device_ids[slicCfg->type]--;

   /* Unreserve slave ID */
   bcm_spi_voice_release_dev(MSPI_BUS_ID, pSiDriver->mspiDevId && 0xFF);
   devices[deviceId].initialized = 0;
   return 0;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsModeControl
 *
 * PURPOSE:    Implementation of SS mode control API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             mode    - mode to switch into
 *
 * RETURNS:    0 on success, -1 otherwise
 *
 *****************************************************************************/
static int silabsModeControl(unsigned int ept_id, unsigned int mode)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(pDev->funs->mode_control == NULL)
   {
      SSLOG_WARNING("%s: No SLIC function implemented.\n", __FUNCTION__);
      return 0;
   }

   (*pDev->funs->mode_control)(ept_id, mode);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsPhaseReversalControl
 *
 * PURPOSE:    Implementation of SS phase reversal API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             value   - reversal control
 *
 * RETURNS:    0 on success, -1 otherwise
 *
 *****************************************************************************/
static int silabsPhaseReversalControl(unsigned int ept_id, unsigned int value)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(pDev->funs->phase_reversal_control == NULL)
   {
      SSLOG_WARNING("%s: No SLIC function implemented.\n", __FUNCTION__);
      return 0;
   }

   (*pDev->funs->phase_reversal_control)(ept_id, value);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsIsOffhook
 *
 * PURPOSE:    Implementation of SS is offhook API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
static int silabsIsOffhook(unsigned int ept_id)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(pDev->funs->is_offhook == NULL)
   {
      SSLOG_WARNING("%s: No SLIC function implemented.\n", __FUNCTION__);
      return 0;
   }

   return (*pDev->funs->is_offhook)(ept_id);
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetDlp
 *
 * PURPOSE:    Implementation of SS get dlp API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    DLP value
 *
 *****************************************************************************/
static int silabsGetDlp(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
      return silabsSlicGetDlp(devices[endpoints[ept_id].device].locale);

   SSLOG_WARNING("%s: not applicable for non-FXS devices.\n", __FUNCTION__);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetElp
 *
 * PURPOSE:    Implementation of SS get elp API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    ELP value
 *
 *****************************************************************************/
static int silabsGetElp(unsigned int ept_id)
{
   if(endpoints[ept_id].type == SLIC_TYPE_FXS)
      return silabsSlicGetTxGain(devices[endpoints[ept_id].device].locale);

   SSLOG_WARNING("%s: not applicable for non-FXS devices.\n", __FUNCTION__);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsLineTest
 *
 * PURPOSE:    Implementation of SS line test API for Silabs devices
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
static int silabsLineTest(unsigned int ept_id, unsigned int test_id, void *data)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(!pDev->funs->line_test)
   {
      SSLOG_WARNING("%s: no SLIC support\n", __FUNCTION__);
      return -EPERM;
   }

   return (*pDev->funs->line_test)(ept_id, test_id, data);
}


/*****************************************************************************
 *
 * FUNCTION:   silabsIsRingActive
 *
 * PURPOSE:    Implementation of SS is ring active API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    TRUE or FALSE
 *
 *****************************************************************************/
static int silabsIsRingActive(unsigned int ept_id)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(pDev->funs->is_ring_active == NULL)
   {
      SSLOG_WARNING("%s: No SLIC function implemented.\n", __FUNCTION__);
      return 0;
   }

   return (*pDev->funs->is_ring_active)(ept_id);
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetLoopCurrent
 *
 * PURPOSE:    Implementation of SS get loop current API for Silabs devices
 *
 * PARAMETERS: ept_id  - id of endpoint
 *
 * RETURNS:    ss_daa_loop type
 *
 *****************************************************************************/
static enum ss_daa_loop silabsGetLoopCurrent(unsigned int ept_id)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;

   if(pDev->funs->get_loop_current == NULL)
   {
      SSLOG_WARNING("%s: No SLIC function implemented.\n", __FUNCTION__);
      return DAA_LOOP_OPEN;
   }

   return (*pDev->funs->get_loop_current)(ept_id);
}


/*****************************************************************************
 *
 * FUNCTION:   silabsInitDeviceCommon
 *
 * PURPOSE:    Initialize Silabs SLIC/SLAC device.
 *
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, -1 otherwise
 *
 ****************************************************************************/
static int silabsInitDeviceCommon(unsigned int deviceId)
{
   struct si_slic_device_drv *pDev = &devices[deviceId].dev.si;
   const struct ssdev_cfg    *slicCfg = devices[deviceId].cfg;
   unsigned int               i;

   SSLOG_INFO("%s: Initializing device %d\n", __FUNCTION__, deviceId);

   /* Create a control interface */
   SiVoice_createControlInterface(&pDev->pProHWIntf);

   /* Create Device */
   SiVoice_createDevice(&pDev->pProSlicDevice);

   for(i = 0; i < slicCfg->numFxs; i++)
   {
      SiVoice_createChannel(&pDev->slicChannel[i].pProSlicChan);
      SiVoice_SWInitChan(pDev->slicChannel[i].pProSlicChan,
                         pDev->slicChannel[i].chan,
                         pDev->chipType,
                         pDev->pProSlicDevice,
                         pDev->pProHWIntf);
      SiVoice_setSWDebugMode(pDev->slicChannel[i].pProSlicChan, TRUE);

      /* Setup timers and mutexes for ringtrip */
      timer_setup(&pDev->slicChannel[i].ringtripTimer, silabsRingUnblock, 0);
      mutex_init(&pDev->slicChannel[i].silabsPolRevMutex);
      mutex_init(&pDev->slicChannel[i].silabsEquCriMutex);
   }

   for(i = 0; i < slicCfg->numDaa; i++)
   {
      SiVoice_createChannel(&pDev->daaChannel[i].pProSlicChan);
      SiVoice_SWInitChan(pDev->daaChannel[i].pProSlicChan,
                         pDev->daaChannel[i].chan,
                         pDev->chipType,
                         pDev->pProSlicDevice,
                         pDev->pProHWIntf);
      SiVoice_setSWDebugMode(pDev->daaChannel[i].pProSlicChan, TRUE);
   }

   /* Configure the interface driver apis */
   SiVoice_setControlInterfaceCtrlObj( pDev->pProHWIntf, pDev );
   SiVoice_setControlInterfaceReset( pDev->pProHWIntf, NULL );
   SiVoice_setControlInterfaceWriteRegister( pDev->pProHWIntf, siWriteRegister );
   SiVoice_setControlInterfaceReadRegister( pDev->pProHWIntf, siReadRegister );
   SiVoice_setControlInterfaceWriteRAM( pDev->pProHWIntf, siWriteRAM );
   SiVoice_setControlInterfaceReadRAM( pDev->pProHWIntf, siReadRAM );
   SiVoice_setControlInterfaceTimerObj( pDev->pProHWIntf, NULL );
   SiVoice_setControlInterfaceDelay( pDev->pProHWIntf, silabsTimerWrapper );
   SiVoice_setControlInterfaceTimeElapsed( pDev->pProHWIntf, silabsTimeElapsedWrapper );
   SiVoice_setControlInterfaceGetTime( pDev->pProHWIntf, silabsGetTimeWrapper );
   SiVoice_setControlInterfaceSemaphore( pDev->pProHWIntf, NULL );

   {
      /* Notes: - In 5.2.0 of API, the second parameter (size) is suppose to include
       *          both FXS and FXO channels.
       *        - Until SiLabs fixes their mess, setup channel pointer list
       *          from list of devices and point channel pointer to FXS and use
       *          'numFxsPerDevice' instead of 'numChansPerDevice'.
       */
      proslicChanType_ptr slicChanList[MAX_FXS_PER_DEVICE + MAX_FXO_PER_DEVICE] = { 0 };
      int j = 0;

      for(i = 0; i < slicCfg->numFxs; i++)
         slicChanList[j++] = pDev->slicChannel[i].pProSlicChan;
      for(i = 0; i < slicCfg->numDaa; i++)
         slicChanList[j++] = pDev->daaChannel[i].pProSlicChan;

      ProSLIC_Init_MultiBOM((proslicChanType_ptr*)&slicChanList,
                            slicCfg->numFxs,
                            pDev->bomType);
   }

   SSLOG_INFO("%s: device %d BOM Type: %d initialized.\n", __FUNCTION__, deviceId, pDev->bomType);

   return 0;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsInitLinesCommon
 *
 * PURPOSE:    Initialize lines of SiLabs devices.
 *
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, -1 otherwise
 *
 *****************************************************************************/
static int silabsInitLinesCommon(unsigned int deviceId)
{
   struct si_slic_device_drv *pDev = &devices[deviceId].dev.si;
   const struct ssdev_cfg    *slicCfg = devices[deviceId].cfg;
   unsigned int               i;

   SSLOG_INFO("%s: Initializing lines on device %d\n", __FUNCTION__, deviceId);

   /* Configure all FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      SSLOG_INFO("%s: Initializing FXS channel %d\n", __FUNCTION__, pDev->slicChannel[i].chan);

      /* Setup some parameters */
      ProSLIC_DCFeedSetup(pDev->slicChannel[i].pProSlicChan, pDev->siLocale);
      ProSLIC_ZsynthSetup(pDev->slicChannel[i].pProSlicChan, pDev->siLocale);

      /* Configures FXS gain. The gain applied is RELATIVE to the built-in gain */
      SSLOG_DEBUG("%s: Rx Gain: %d\n", __FUNCTION__, silabsSlicGetDlp(pDev->locale));
      SSLOG_DEBUG("%s: Tx Gain: %d\n", __FUNCTION__, silabsSlicGetTxGain(pDev->locale));

      ProSLIC_AudioGainSetup(pDev->slicChannel[i].pProSlicChan,
                             silabsSlicGetDlp(pDev->locale),
                             silabsSlicGetTxGain(pDev->locale),
                             pDev->siLocale);
      ProSLIC_RingSetup(pDev->slicChannel[i].pProSlicChan, pDev->siLocale);

      /* PCM setup */
      SSLOG_DEBUG("%s: RX timeslot: %d\n", __FUNCTION__, pDev->slicChannel[i].rxTimeSlot);
      SSLOG_DEBUG("%s: TX timeslot: %d\n", __FUNCTION__, pDev->slicChannel[i].txTimeSlot);

      ProSLIC_PCMTimeSlotSetup(pDev->slicChannel[i].pProSlicChan,
                               (pDev->slicChannel[i].rxTimeSlot * 16) + 1,
                               (pDev->slicChannel[i].txTimeSlot * 16) + 1);
      ProSLIC_PCMSetup(pDev->slicChannel[i].pProSlicChan, pDev->slicChannel[i].devPcmMode);
      ProSLIC_PCMStart(pDev->slicChannel[i].pProSlicChan);

      /* Set initial linefeed state to disconnect (open) */
      ProSLIC_SetLinefeedStatus(pDev->slicChannel[i].pProSlicChan, LF_OPEN);

      /* init SLIC previous mode */ 
      pDev->slicChannel[i].previousSlicMode = SLIC_MODE_NULL;

      SSLOG_INFO("%s: FXS line %d initialized.\n", __FUNCTION__, pDev->slicChannel[i].chan);
   }

   /* Configure all FXO lines */
   for( i = 0; i < slicCfg->numDaa; i++ )
   {
      SSLOG_INFO("%s: Initializing FXO channel %d\n", __FUNCTION__, pDev->daaChannel[i].chan);

      /* NOTE: Until SiLabs fixes their mess, use size of 'numDaa' here and
       * point channel pointer to DAA. */
      ProSLIC_Init_MultiBOM(&(pDev->daaChannel[i].pProSlicChan), slicCfg->numDaa, pDev->bomType);
      Vdaa_Init(&(pDev->daaChannel[i].pProSlicChan), slicCfg->numDaa);

      /* Setup some parameters */
      Vdaa_CountrySetup(pDev->daaChannel[i].pProSlicChan, pDev->siLocale);
      Vdaa_RingDetectSetup(pDev->daaChannel[i].pProSlicChan, pDev->siLocale);

      /* PCM setup. Note: DAA uses different PCM mode enums and doesn't support wideband */
      SSLOG_DEBUG("%s: RX timeslot: %d\n", __FUNCTION__, pDev->daaChannel[i].rxTimeSlot);
      SSLOG_DEBUG("%s: TX timeslot: %d\n", __FUNCTION__, pDev->daaChannel[i].txTimeSlot);

      if(pDev->daaChannel[i].pcmMode == SI_PCM_LINEAR)
      {
         Vdaa_PCMTimeSlotSetup(pDev->daaChannel[i].pProSlicChan,
                               (pDev->daaChannel[i].rxTimeSlot * 16) + 1,
                               (pDev->daaChannel[i].txTimeSlot * 16) + 1);
      }
      else if(pDev->daaChannel[i].pcmMode == SI_PCM_ULAW || pDev->daaChannel[i].pcmMode == SI_PCM_ALAW)
      {
         Vdaa_PCMTimeSlotSetup(pDev->daaChannel[i].pProSlicChan,
                               (pDev->daaChannel[i].rxTimeSlot * 8) + 1,
                               (pDev->daaChannel[i].txTimeSlot * 8) + 1);
      }
      else
      {
         SSLOG_WARNING("%s: Unsupported DAA PCM mode %d\n", __FUNCTION__, pDev->daaChannel[i].pcmMode);
         continue;
      }
      Vdaa_PCMSetup(pDev->daaChannel[i].pProSlicChan, pDev->daaChannel[i].devPcmMode);
      Vdaa_PCMStart(pDev->daaChannel[i].pProSlicChan);

      /* Set initial hookstate state to disconnect (open) */
      Vdaa_SetHookStatus(pDev->daaChannel[i].pProSlicChan, VDAA_ONHOOK);

      SSLOG_INFO("%s: FXO line %d initialized.\n", __FUNCTION__, pDev->daaChannel[i].chan);
   }

   return 0;
}


/*****************************************************************************
*
* FUNCTION:   silabsDeinitCommon
*
* PURPOSE:    De-initialize SiLabs SLIC/SLAC device.
*
 * PARAMETERS: deviceId
 *
 * RETURNS:    0 on success, -1 otherwise
*
*****************************************************************************/
static int silabsDeinitCommon(unsigned int deviceId)
{
   struct si_slic_device_drv *pDev = &devices[deviceId].dev.si;
   const struct ssdev_cfg    *slicCfg = devices[deviceId].cfg;
   unsigned int               i;

   /* Deinit FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      SSLOG_INFO("%s: Deinitializing FXS line %d\n", __FUNCTION__, pDev->slicChannel[i].chan);

      /* Set initial linefeed state to disconnect (open), stop and destroy the
       * PCM channel */
      ProSLIC_SetLinefeedStatus(pDev->slicChannel[i].pProSlicChan, LF_OPEN);
      ProSLIC_PCMStop(pDev->slicChannel[i].pProSlicChan);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
      timer_delete_sync(&pDev->slicChannel[i].ringtripTimer);
#else
      del_timer_sync(&pDev->slicChannel[i].ringtripTimer);
#endif

      SiVoice_destroyChannel(&pDev->slicChannel[i].pProSlicChan);
   }

   /* Deinit FXO lines */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      SSLOG_INFO("%s: Deinitializing FXO line %d\n", __FUNCTION__, pDev->daaChannel[i].chan);

      Vdaa_PCMStop(pDev->daaChannel[i].pProSlicChan);
      SiVoice_destroyChannel(&pDev->daaChannel[i].pProSlicChan);
   }

   /* Destroy Device and control interface */
   SiVoice_destroyDevice(&pDev->pProSlicDevice);
   SiVoice_destroyControlInterface(&pDev->pProHWIntf);

   SSLOG_INFO("%s: device %d deinitialized OK\n", __FUNCTION__, deviceId);
   return 0;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsPostInitCfg
 *
 * PURPOSE:    Perform any extra configuration post the device-specific init
 *             config, but before the line/device driver init has been called.
 *
 * PARAMETERS: pDev    - pointer to SLIC driver struct
 *             slicCfg - pointer to SLIC config struct
 *
 * RETURNS:    PCM mode
 *
 *****************************************************************************/
static void silabsPostInitCfg(struct si_slic_device_drv* pDev, const struct ssdev_cfg* slicCfg)
{
   unsigned int i;
   int pcmMode, devMode;

   /* If the device has no maps defined, just return */
   if(!pDev->maps)
   {
      return;
   }

   /* Configure FXS lines */
   for(i = 0; i < slicCfg->numFxs; i++)
   {
      pcmMode = pDev->slicChannel[i].pcmMode;
      if(pcmMode < 0 || pcmMode >= SI_PCM_MAX)
         continue;

      devMode = pDev->maps->pcm_mode[pcmMode];
      if(devMode < 0)
      {
         SSLOG_ERR("%s: Invalid device index %d for PCM mode %d\n", __FUNCTION__, devMode, pcmMode);
         devMode = pcmMode;
      }

      pDev->slicChannel[i].devPcmMode = devMode;
   }

   /* Configure DAA lines */
   for(i = 0; i < slicCfg->numDaa; i++)
   {
      pcmMode = pDev->daaChannel[i].pcmMode;
      if(pcmMode < 0 || pcmMode >= SI_PCM_MAX)
         continue;

      devMode = pDev->maps->pcm_mode[pcmMode];
      if(devMode < 0)
      {
         SSLOG_ERR("%s: Invalid device index %d for PCM mode %d\n", __FUNCTION__, devMode, pcmMode);
         devMode = pcmMode;
      }

      pDev->daaChannel[i].devPcmMode = devMode;
   }
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetPcmMode
 *
 * PURPOSE:    Retrieve Silabs PCM mode.
 *
 * PARAMETERS: VP_VOICE_CHANNEL pointer
 *
 * RETURNS:    PCM mode
 *
 *****************************************************************************/
static enum si_pcm_mode silabsGetPcmMode(VD_VOICE_CHANNEL *pChannel)
{
   unsigned int i;

   for(i = 0; i < ARRAY_SIZE(pcm_mode_map); i++)
   {
      if(pcm_mode_map[i].comp == pChannel->sampleComp &&
         pcm_mode_map[i].rate == pChannel->sampleRate)
      {
         return pcm_mode_map[i].silabs_mode;
      }
   }

   SSLOG_WARNING("%s: Couldn't map mode.\n", __FUNCTION__);
   return SI_PCM_LINEAR;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetLocale
 *
 * PURPOSE:    Retrieve Silabs locale index.
 *
 * PARAMETERS: country - VRG_COUNTRY
 *
 * RETURNS:    si_locale
 *
 *****************************************************************************/
static enum si_locale silabsGetLocale(VRG_COUNTRY country)
{
   int i;

   i = ss_map_index(country, locale_map, bcm_id);
   if(i >= 0)
      return locale_map[i].si_id;

   SSLOG_WARNING("%s: Couldn't map locale.\n", __FUNCTION__);
   return SI_LOCALE_MAX;
}


/*****************************************************************************
 *
 * FUNCTION:   silabsGetFuns
 *
 * PURPOSE:    Retrieve Silabs SLIC functions.
 *
 * PARAMETERS: int
 *
 * RETURNS:    Function table on success, NULL otherwise
 *
 *****************************************************************************/
static struct silabs_funs *silabsGetFuns(int type)
{
   int i;
   i = ss_map_index(type, funs_map, type);
   if(i < 0)
      return NULL;

   return &funs_map[i].funs;
}

static int silabsTimerWrapper(void* hTimer, int tmsec)
{
   (void)hTimer;
   msleep(tmsec);
   return 0;
}

static int silabsTimeElapsedWrapper(void *hTimer, void *startptr, int *out)
{
   struct timespec64 cur, init;
   init = *(struct timespec64 *)startptr;
   ktime_get_real_ts64(&cur);
   *out  = (cur.tv_sec  - init.tv_sec) * 1000;
   *out += (cur.tv_nsec - init.tv_nsec) /1000000;   
   (void)hTimer;
   return 0;
}

static int silabsGetTimeWrapper(void *hTimer, void *time)
{
   struct timespec64 cur;
   ktime_get_real_ts64(&cur);
   *(struct timespec64 *)time = cur;
   (void)hTimer;
   return 0;
}

/*
*******************************************************************Merging using REL502L01->devel**********
** FUNCTION:   silabsRingUnblock
**
** PURPOSE:    timer function
**
** PARAMETERS: datap  - pointer to channel info.
**
** RETURNS:    none
**
*****************************************************************************
*/
static void silabsRingUnblock(struct timer_list *arg)
{
   struct si_channel_info *datap;
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 16, 0)
   datap = from_timer(datap, arg, ringtripTimer);
#else
   datap = timer_container_of(datap, arg, ringtripTimer);
#endif
   datap->ringBurstBlockFlag = false;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsDumpRam
 *
 * PURPOSE:    dump all the ram data based on endpoint
 *
 * PARAMETERS:  endpoint id
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsDumpRam(unsigned int ept_id)
{
    struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;
    proslicChanType *pProslic       = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;
    if( !pProslic )
    {
    	 SS_DEBUG_PRINT("Error:%s, NULL pProslic\r\n",__FUNCTION__);
    	 return;
    }
    ProSLIC_PrintDebugRAM(pProslic);

    return;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsDumpReg
 *
 * PURPOSE:    dump all the reg data based on endpoint
 *
 * PARAMETERS: endpoint id
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsDumpReg(unsigned int ept_id)
{
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;
   proslicChanType *pProslic       = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;
   if( !pProslic )
   {
    	 SS_DEBUG_PRINT("Error:%s, NULL pProslic\r\n",__FUNCTION__);
    	 return;
   }
   
   ProSLIC_PrintDebugReg(pProslic);
   
   return;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsRdWrRam
 *
 * PURPOSE:    read/write ram value start from address and length of the endpoint 
 *             length = 1 when write
 * PARAMETERS: endpoint and command
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsRdWrRam(unsigned int ept_id, char *str)
{
   int           ramAddr;
   unsigned int  ramStart;
   unsigned int  ramLen;
   unsigned int  ramVal;      
   unsigned char strCmd[DEBUG_STR_LEN];
   
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;
   proslicChanType *pProslic       = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;

   sscanf(str,"%s",&strCmd[0]);
   if( strcmp(strCmd,"dw") != 0 && strcmp(strCmd,"sw") != 0 )
   {
   	  SS_DEBUG_PRINT("unknown read/write command.\n");
   	  return;
   }
   else if( strcmp(strCmd,"dw") == 0 ) /* read */
   {
      if( sscanf(str,"%s %u %u",&strCmd[0],&ramStart,&ramLen) != 3 )
      {
         goto help;
      }
      if( ramStart >= silabsGetRamMaxNum( pProslic ))
      {
      	 SS_DEBUG_PRINT("Ram address exceeds maximum.\n");
      	 return;
      }
      ramLen= ( ramStart+ramLen ) <= silabsGetRamMaxNum( pProslic ) ? ramLen : ( silabsGetRamMaxNum( pProslic )-ramStart );
      for(ramAddr = ramStart; ramAddr < ramStart+ramLen; ramAddr++)
      {
         SS_DEBUG_PRINT("RAM[%04u] = 0x%08X\n", ramAddr, (unsigned int)(ProSLIC_ReadRAM(pProslic,ramAddr)));
      }
   }
   else /* write */
   {
   	  if( sscanf(str,"%s %u %x",&strCmd[0],&ramStart,&ramVal) != 3)
   	  {
        goto help;  
      }
      if( ramStart >= silabsGetRamMaxNum( pProslic ))
      {
      	 SS_DEBUG_PRINT("Ram address exceeds maximum.\n");
      	 return;
      }   		
      if( ProSLIC_WriteRAM ( pProslic, ramStart, ramVal ) )
      {
      	SS_DEBUG_PRINT("Error: write to ram @ 0x%04u failed\r\n",ramStart);
      }
      else
      {
        SS_DEBUG_PRINT("RAM[%04u] = 0x%08X\n", ramStart, ramVal);
      }
   }
   return;
help: 
   SS_DEBUG_PRINT("%s:Wrong number or format of parameters.\n",__FUNCTION__);
   SS_DEBUG_PRINT("use command:\necho \"dw addr length\">ram%u to read values from line%d.\n",ept_id,ept_id);
   SS_DEBUG_PRINT("use command:\necho \"sw addr 0xlength\">ram%u to write values to line%d.\n",ept_id,ept_id);
   return;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsRdWrReg
 *
 * PURPOSE:    read/write ram value start from address and length of the endpoint 
 *             length = 1 when write
 * PARAMETERS: endpoint and command
 *
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsRdWrReg(unsigned int ept_id, char *str)
{
   int           regAddr;
   unsigned int  regStart;
   unsigned int  regLen;
   unsigned int  regVal;      
   unsigned char strCmd[DEBUG_STR_LEN];
   struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;
   proslicChanType *pProslic       = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;

   sscanf(str,"%s",&strCmd[0]);
   if( strcmp(strCmd,"dw") != 0 && strcmp(strCmd,"sw") != 0 )
   {
   	  SS_DEBUG_PRINT("unknow read write command.\n");
   	  return;
   }
   else if( strcmp(strCmd,"dw") == 0 ) /* read */
   {
      if( sscanf(str,"%s %u %u",&strCmd[0],&regStart,&regLen) != 3)
      {
        goto help;
      }
      if( regStart >= SI_MAX_REG_ID )
      {
      	 SS_DEBUG_PRINT("Reg address exceeds maximum.\n");
      	 return;
      }
      regLen= regStart+regLen <= SI_MAX_REG_ID ? regLen : SI_MAX_REG_ID-regStart;
      for(regAddr = regStart; regAddr < regStart+regLen; regAddr++)
      {
        SS_DEBUG_PRINT("REG[%04u] = 0x%08X\n", regAddr, (unsigned int)(ProSLIC_ReadReg(pProslic,regAddr)));
      }
   }
   else /* write */
   {
   	  if( sscanf(str,"%s %u %x",&strCmd[0],&regStart,&regVal) != 3 )
   	  {
         goto help;
      }
      if( regStart >= SI_MAX_REG_ID )
      {
      	 SS_DEBUG_PRINT("Reg address exceeds maximum.\n");
      	 return;
      }
      if( ProSLIC_WriteReg ( pProslic, regStart, regVal ) )
      {
      	SS_DEBUG_PRINT("Error: write to reg @ 0x%04u failed\r\n",regStart);
      }
      else
      {
        SS_DEBUG_PRINT("REG[%04u] = 0x%08X\n", regStart, regVal);
      }

   }
   return;
help: 
   SS_DEBUG_PRINT("%s:Wrong number or format of parameters.\n",__FUNCTION__);
   SS_DEBUG_PRINT("use command:\necho \"dw addr length\">reg%u to read values from line%d.\n",ept_id,ept_id);
   SS_DEBUG_PRINT("use command:\necho \"sw addr 0xlength\">reg%u to write values to line%d.\n",ept_id,ept_id);
   return;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsLineRing
 *
 * PURPOSE:    ring on/off based on the endpt
 *
 * PARAMETERS: endpoint ID,  "0" or "1"
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsLineRing(unsigned int ept_id,char *str)
{
   int                        ringStart;
   struct si_slic_device_drv *pDev     = &devices[endpoints[ept_id].device].dev.si;
   proslicChanType           *pProslic = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;

   if( !pProslic )
   {
      SS_DEBUG_PRINT("Error: %s channel%d pProslic pointer NULL.\n", __FUNCTION__, ept_id);
      return;
   }

   if( sscanf(str,"%d",&ringStart) != 1)
   {
      goto help;
   }

   if( ringStart )
   {
      if( ProSLIC_RingStart(pProslic) != RC_NONE )
      {
        SS_DEBUG_PRINT("Error: start ringing on line%d\n", ept_id);
      }
   }
   else
   {
   	  if( ProSLIC_RingStop(pProslic) != RC_NONE )
   	  {
   	  	SS_DEBUG_PRINT("Error: stop ringing on line%d\n", ept_id);
   	  }
   }
   
   SS_DEBUG_PRINT("ringing %s @line%u\n",ringStart>0 ? "on":"off",ept_id);
   return;
help:
   SS_DEBUG_PRINT("%s:Wrong number or format of parameters.\n",__FUNCTION__);
   SS_DEBUG_PRINT("use command:\necho \"1\">ring%d to ring on the line %d.\n",ept_id,ept_id);
   SS_DEBUG_PRINT("echo \"0\">ring%d to ring off the line %d.\n",ept_id,ept_id);   
   return;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsSetTestLoad
 *
 * PURPOSE:    add test load the the ept
 *
 * PARAMETERS: endpoint ID,  "0" or "1"
 *
 * RETURNS:    none.
 *
 *****************************************************************************/
static void silabsSetTestLoad(unsigned int ept_id, unsigned int value)
{
    struct si_slic_device_drv *pDev = &devices[endpoints[ept_id].device].dev.si;
    proslicChanType *pProslic       = pDev->slicChannel[endpoints[ept_id].channel].pProSlicChan;

    if(ProSLIC_testLoadTest(  pProslic, value? 1: 0, 500 ))
    {
    	 SS_DEBUG_PRINT("test load failed.\n");
    }
    	
}

/*****************************************************************************
 *
 * FUNCTION:   silabsShutdownDevice
 *
 * PURPOSE:    Shut down all devices
 *
 * PARAMETERS: unused
 *             
 * RETURNS:    SS_STATUS_SUCCESS or appropriate error
 *
 *****************************************************************************/
static int silabsShutdownDevice(int unused)
{
#if defined(CONFIG_BCM_VOICE_PWRCTL)
    mutex_lock(&shutdown_mutex);

    if (device_shutdown_flag) {
        mutex_unlock(&shutdown_mutex);
        return SS_STATUS_SUCCESS;
    }

    /*pull all available reset gpio to low*/
    bcm_spi_voice_reset_all_dev((int)true);

    /*if PCM is powered on, hold for 1ms to allow at least 32 clks shift into SLIC
      if power is already off at this moment, return error, i.e. don't power off SLIC*/	
    if (!pmc_pcm_apply_poweron_delay(MSEC_PER_SEC / 1000)) {
        SSLOG_ERR("%s [%d]: SILABS SLICs shutdown failed.\n", __FUNCTION__, __LINE__);
        mutex_unlock(&shutdown_mutex);
        return -EIO;
    }
	
    device_shutdown_flag = true;

    mutex_unlock(&shutdown_mutex);
#endif	
    return SS_STATUS_SUCCESS;
}

/*****************************************************************************
 *
 * FUNCTION:   silabsGetRamMaxNum
 *
 * PURPOSE:    get the max number of ram on the slac
 *
 * PARAMETERS: proslicChanType_ptr
 *
 * RETURNS:    max number of the ram on the slac.
 *
 *****************************************************************************/
static unsigned int silabsGetRamMaxNum( proslicChanType_ptr hProslic )
{
	unsigned int maxAddr = 0;

#ifdef SI3217X
  if (hProslic->deviceId->chipType >= SI32171
      && hProslic->deviceId->chipType <= SI32179)
  {
    maxAddr = 1596;
  }
#endif
#ifdef SI3218X
  if (hProslic->deviceId->chipType >= SI32180
      && hProslic->deviceId->chipType <= SI32189)
  {
    maxAddr = 1644;
  }
#endif
#ifdef SI3226X
  if (hProslic->deviceId->chipType >= SI32260
      && hProslic->deviceId->chipType <= SI32269)
  {
    maxAddr = 1646;
  }
#endif
#ifdef SI3228X
  if (hProslic->deviceId->chipType >= SI32280
      && hProslic->deviceId->chipType <= SI32289)
  {
    maxAddr = 1646;
  }
#endif

  return maxAddr;

}
