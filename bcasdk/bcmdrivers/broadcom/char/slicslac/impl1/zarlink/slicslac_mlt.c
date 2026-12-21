/****************************************************************************
 *
 * <:copyright-BRCM:2016:proprietary:voice
 * 
 *    Copyright (c) 2016 Broadcom 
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

#include <linux/kernel.h>
#include <linux/mutex.h>

#include <bcm_slicslac.h>
#include <slicslac_zarlink.h>
#include <slicslac_private.h>

#include <lt_api.h>


/* ----- Local constants and macros -------------------------------------- */
#define MLT_TEST_TIME_MS   10000
#define MLT_POLL_TIME_MS   10

/* ----- Local variables ------------------------------------------------- */
DEFINE_MUTEX(zar_mlt_lock);
static LtTestCtxType    test_ctx;
static LtTestStatusType status;

/* ----- Local functions ------------------------------------------------- */
static int zarMltVoltageTest(struct slic_channel_info *pDev,
                             struct ss_lt_volt *res);
static int zarMltImpedanceTest(struct slic_channel_info *pDev,
                               struct ss_lt_imp *res);
static int zarMltOffhookTest(struct slic_channel_info *pDev,
                             unsigned int *res);
static int zarMltRenTest(struct slic_channel_info *pDev, unsigned int *res);
static int zarMltSelfTest(struct slic_channel_info *pDev,
                          struct ss_lt_self *res);
static int zarMltRunTest(struct slic_channel_info *pDev, LtTestIdType test,
                         LtTestAttributesType *attr, LtTestResultType *res);


/*****************************************************************************
 *
 * FUNCTION:   zarLineTestCommon
 *
 * PURPOSE:    Implementation of line test functionality using Verivoice
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             test_id - id of test
 *             data    - pointer to results data
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
int zarlinkLineTestCommon(unsigned int ept_id, unsigned int test_id, void *data)
{
   struct slic_channel_info *pDev = &devices[endpoints[ept_id].device].
      dev.zar.slicChannel[endpoints[ept_id].channel];
   int ret = -EINVAL;

   if(mutex_lock_interruptible(&zar_mlt_lock))
   {
      SSLOG_DEBUG("%s: interrupted while waiting for lock\n", __FUNCTION__);
      return -EINTR;
   }

   switch(test_id)
   {
      case TEST_VOLTAGE:   ret = zarMltVoltageTest(pDev, data); break;
      case TEST_IMPEDANCE: ret = zarMltImpedanceTest(pDev, data); break;
      case TEST_OFFHOOK:   ret = zarMltOffhookTest(pDev, data); break;
      case TEST_REN:       ret = zarMltRenTest(pDev, data); break;
      case TEST_SELF:      ret = zarMltSelfTest(pDev, data); break;
      default:
         SSLOG_ERR("%s: Invalid test case %d\n", __FUNCTION__, test_id);
         break;
   }

   mutex_unlock(&zar_mlt_lock);
   return ret;
}

/*****************************************************************************
 *
 * FUNCTION:   zarlinkHandleTestEvent
 *
 * PURPOSE:    Handle a test event from the driver, if required.
 *
 * PARAMETERS: pEvent - pointer to event data from driver
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
void zarlinkHandleTestEvent(VpEventType *pEvent)
{
   VpTestResultType results;
   LtEventType      event;

   event.pResult  = NULL;
   event.pVpEvent = pEvent;

   if(pEvent->hasResults == TRUE) {
      VpGetResults(pEvent, &results);
      event.pResult = &results;
   }

   /* Update the event status */
   status = LtEventHandler(&test_ctx, &event);
}


static int zarMltVoltageTest(struct slic_channel_info *pDev,
                             struct ss_lt_volt *res)
{
   LtTestAttributesType attr;
   LtTestResultType     result;
   int                  ret;

   /* Setup test attributes */
   attr.inputs.pLineVInp        = NULL;
   attr.topology.pVp886Topology = NULL;
   attr.calFactors.dummyPtr     = NULL;
   attr.criteria.pLintVCrt      = NULL;
   attr.ltDbgFlag               = LT_DBG_ERRR | LT_DBG_WARN;

   ret = zarMltRunTest(pDev, LT_TID_LINE_V, &attr, &result);

   res->tac = abs(result.result.lineV.vAcTip);
   res->tdc = abs(result.result.lineV.vDcTip);
   res->rac = abs(result.result.lineV.vAcRing);
   res->rdc = abs(result.result.lineV.vDcRing);

   SSLOG_INFO("%s: tAC %d, tDC %d, rAC %d, rDC %d\n", __FUNCTION__,
              res->tac, res->tdc, res->rac, res->rdc);

   return ret;
}

static int zarMltImpedanceTest(struct slic_channel_info *pDev,
                               struct ss_lt_imp *res)
{
   LtTestAttributesType attr;
   LtTestResultType     result;
   int                  ret;

   /* Setup test attributes */
   attr.inputs.pResFltInp       = NULL;
   attr.topology.pVp886Topology = NULL;
   attr.calFactors.dummyPtr     = NULL;
   attr.criteria.pResFltCrt     = NULL;
   attr.ltDbgFlag               = LT_DBG_ERRR | LT_DBG_WARN;

   ret = zarMltRunTest(pDev, LT_TID_RES_FLT, &attr, &result);

   res->tg = result.result.resFlt.rtg / 10;
   res->tr = result.result.resFlt.rtr / 10;
   res->rg = result.result.resFlt.rrg / 10;

   SSLOG_INFO("%s: tg %d, tr %d, rg %d\n", __FUNCTION__,
              res->tg, res->tr, res->rg);

   return ret;
}

static int zarMltOffhookTest(struct slic_channel_info *pDev, unsigned int *res)
{
   LtTestAttributesType attr;
   LtTestResultType     result;
   int                  ret;

   /* Setup test attributes */
   attr.inputs.pRohInp          = NULL;
   attr.topology.pVp886Topology = NULL;
   attr.calFactors.dummyPtr     = NULL;
   attr.criteria.pRohCrt        = NULL;
   attr.ltDbgFlag               = LT_DBG_ERRR | LT_DBG_WARN;

   ret = zarMltRunTest(pDev, LT_TID_ROH, &attr, &result);

   *res = (result.result.roh.fltMask == LT_ROHM_TEST_PASSED) ? 0 : 1;
   if(result.result.roh.fltMask == LT_ROHM_RES_LOOP)
      SSLOG_INFO("%s: a differential resistive loop was detected\n",
                 __FUNCTION__);
   if(result.result.roh.fltMask == LT_ROHM_OUT_OF_RANGE_LOOP)
      SSLOG_INFO("%s: the differential loop is beyond the measurement "
                 "capabilities of this device\n", __FUNCTION__);
   if(result.result.roh.fltMask == LT_ROHM_MSRMNT_STATUS)
      SSLOG_WARNING("%s: measurement error! measStatus 0x%.8X\n", __FUNCTION__,
                    result.result.roh.measStatus);

   SSLOG_INFO("%s: offhook: %d\n", __FUNCTION__, *res);

   return ret;
}

static int zarMltRenTest(struct slic_channel_info *pDev, unsigned int *res)
{
   LtTestAttributesType attr;
   LtTestResultType     result;
   int                  ret;

   /* Setup test attributes */
   attr.inputs.pRingersInp      = NULL;
   attr.topology.pVp886Topology = NULL;
   attr.calFactors.dummyPtr     = NULL;
   attr.criteria.pRingersCrt    = NULL;
   attr.ltDbgFlag               = LT_DBG_ERRR | LT_DBG_WARN;

   ret = zarMltRunTest(pDev, LT_TID_RINGERS, &attr, &result);

   *res = result.result.ringers.ren;

   SSLOG_INFO("%s: mREN: %d\n", __FUNCTION__, *res);

   return ret;
}

static int zarMltSelfTest(struct slic_channel_info *pDev, struct ss_lt_self *res)
{
   /* Self tests are unimplemented */
   SSLOG_NOTICE("%s: self tests unavailable\n", __FUNCTION__);
   return -EPERM;
}


static int zarMltRunTest(struct slic_channel_info *pDev, LtTestIdType test,
                         LtTestAttributesType *attr, LtTestResultType *res)
{
   LtTestTempType temp;
   int i;

   /* Start the test */
   status = LT_STATUS_RUNNING;
   LtStartTest(&pDev->lineCtx, test, pDev->chan, attr, &temp, res, &test_ctx);

   /* Poll until the test is finished */
   for(i = 0; i < (MLT_TEST_TIME_MS / MLT_POLL_TIME_MS); i++) {
      if(status != LT_STATUS_RUNNING)
         break;
      msleep(MLT_POLL_TIME_MS);
   }

   /* Abort the test if we ran out of time */
   if(status != LT_STATUS_DONE) {
      SSLOG_ERR("%s: MLT test '%d' taking too long. Aborting...\n",
                 __FUNCTION__, test);
      status = LtAbortTest(&test_ctx);
      for(i = 0; i < (MLT_TEST_TIME_MS / MLT_POLL_TIME_MS); i++) {
         if(status != LT_STATUS_RUNNING)
            break;
         msleep(MLT_POLL_TIME_MS);
      }
      if(status == LT_STATUS_RUNNING)
         SSLOG_ERR("%s: MLT test '%d' could not abort!\n", __FUNCTION__, test);
      return -EINVAL;
   }

   return 0;
}
