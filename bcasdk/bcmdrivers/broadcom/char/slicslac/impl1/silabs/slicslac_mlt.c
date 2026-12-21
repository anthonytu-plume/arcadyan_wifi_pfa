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
#include <slicslac_silabs.h>
#include <slicslac_private.h>

#include <proslic_mlt.h>

/* ----- Local constants and macros -------------------------------------- */
#define MLT_VOLT_SAMPLES      30
#define MLT_POLL_PERIOD_MS    10

#define SI_INIT_TEST(fun, state, ...)    do {                      \
      status = ProSLIC_mlt_init_ ##fun (state, ##__VA_ARGS__);     \
      if(status != RC_MLT_NO_ERROR) {                              \
         SSLOG_ERR("%s: error initializing test\n", __FUNCTION__); \
         goto out;                                                 \
      }                                                            \
   } while (0)

#define SI_RUN_TEST(fun, state, ...)     do {                          \
      status = RC_MLT_TEST_RUNNING;                                    \
      while(status == RC_MLT_TEST_RUNNING) {                           \
         status = ProSLIC_mlt_ ##fun (&test, state, ##__VA_ARGS__);    \
         msleep(MLT_POLL_PERIOD_MS);                                   \
      }                                                                \
      if(status != RC_MLT_TEST_COMPLETE) {                             \
         SSLOG_ERR("%s: test failed, ret %d\n", __FUNCTION__, status); \
         goto out;                                                     \
      }                                                                \
   } while(0)


/* ----- Local variables ------------------------------------------------- */
DEFINE_MUTEX(si_mlt_lock);
ProSLICMLTType test;

/* ----- Local functions ------------------------------------------------- */
static int siMltVoltageTest(struct si_channel_info *pDev, struct ss_lt_volt *res);
static int siMltImpedanceTest(struct si_channel_info *pDev, struct ss_lt_imp *res);
static int siMltOffhookTest(struct si_channel_info *pDev, unsigned int *res);
static int siMltRenTest(struct si_channel_info *pDev, unsigned int *res);
static int siMltSelfTest(struct si_channel_info *pDev, struct ss_lt_self *res);


/*****************************************************************************
 *
 * FUNCTION:   siCommonLineTest
 *
 * PURPOSE:    Implementation of line test functionality for common ProSlic
 *             slics
 *
 * PARAMETERS: ept_id  - id of endpoint
 *             test_id - id of test
 *             data    - pointer to results data
 *
 * RETURNS:    Nothing.
 *
 *****************************************************************************/
int siCommonLineTest(unsigned int ept_id, unsigned int test_id, void *data)
{
   struct si_channel_info *pDev = &devices[endpoints[ept_id].device].dev.si.slicChannel[endpoints[ept_id].channel];
   int ret = -EINVAL;

   if(mutex_lock_interruptible(&si_mlt_lock))
   {
      SSLOG_DEBUG("%s: interrupted while waiting for lock\n", __FUNCTION__);
      return -EINTR;
   }

   /* Initialize the results */
   memset(&test, 0, sizeof(test));
   test.pProslic = pDev->pProSlicChan;

   switch(test_id)
   {
      case TEST_VOLTAGE:    ret = siMltVoltageTest(pDev, data); break;
      case TEST_IMPEDANCE:  ret = siMltImpedanceTest(pDev, data); break;
      case TEST_OFFHOOK:    ret = siMltOffhookTest(pDev, data); break;
      case TEST_REN:        ret = siMltRenTest(pDev, data); break;
      case TEST_SELF:       ret = siMltSelfTest(pDev, data); break;
      default:
         SSLOG_ERR("%s: Invalid test case %d\n", __FUNCTION__, test_id);
         break;
   }

   mutex_unlock(&si_mlt_lock);
   return ret;
}


static int siMltVoltageTest(struct si_channel_info *pDev, struct ss_lt_volt *res)
{
   ProSLIC_mlt_foreign_voltages_state *state;
   int status, ret = -EINVAL;

   state = kmalloc(sizeof(*state), GFP_KERNEL);
   if(!state) {
      ret = -ENOMEM;
      goto out;
   }

   SI_INIT_TEST(foreign_voltages, state, MLT_VOLT_SAMPLES);
   SI_RUN_TEST(foreign_voltages, state);

   res->tac = abs(test.hazVAC.measTG);
   res->tdc = abs(test.hazVDC.measTG);
   res->rac = abs(test.hazVAC.measRG);
   res->rdc = abs(test.hazVDC.measRG);
   ret = 0;

   SSLOG_INFO("%s: tAC %d, tDC %d, rAC %d, rDC %d\n", __FUNCTION__,
              res->tac, res->tdc, res->rac, res->rdc);

out:
   if(state)
      kfree(state);
   return ret;
}

static int siMltImpedanceTest(struct si_channel_info *pDev, struct ss_lt_imp *res)
{
   ProSLIC_mlt_rmeas_state state;
   int status, ret = -EINVAL;

   SI_INIT_TEST(resistive_faults, &state);
   SI_RUN_TEST(resistive_faults, &state);

   res->tr = test.resFaults.measTR / 10;
   res->tg = test.resFaults.measTG / 10;
   res->rg = test.resFaults.measRG / 10;
   ret = 0;

   SSLOG_INFO("%s: tg %d, tr %d, rg %d\n", __FUNCTION__,
              res->tg, res->tr, res->rg);

out:
   return ret;
}

static int siMltOffhookTest(struct si_channel_info *pDev, unsigned int *res)
{
   ProSLIC_mlt_roh_state state;
   int status, ret = -EINVAL;

   SI_INIT_TEST(receiver_offhook, &state);
   SI_RUN_TEST(receiver_offhook, &state);

   *res = (test.roh.rohTrue == RC_NONE) ? 0 : 1;
   if(test.roh.rohTrue == RC_MLT_ROH_FAIL_ROH)
      SSLOG_INFO("%s: offhook receiver detected\n", __FUNCTION__);
   if(test.roh.rohTrue == RC_MLT_ROH_FAIL_RESFAULT)
      SSLOG_INFO("%s: resistive fault detected\n", __FUNCTION__);
   ret = 0;

   SSLOG_INFO("%s: offhook: %d\n", __FUNCTION__, *res);

out:
   return ret;
}

static int siMltRenTest(struct si_channel_info *pDev, unsigned int *res)
{
   ProSLIC_mlt_ren_state state;
   int status, ret = -EINVAL;

   /* Special calibration for REN test */
   ProSLIC_mlt_init_ren_cal(&test);

   SI_INIT_TEST(ren, &state);
   SI_RUN_TEST(ren, &state);

   *res = test.ren.renValue;
   ret = 0;

   SSLOG_INFO("%s: mREN: %d\n", __FUNCTION__, *res);

out:
   return ret;
}

static int siMltSelfTest(struct si_channel_info *pDev, struct ss_lt_self *res)
{
   /* Self tests are unimplemented */
   SSLOG_NOTICE("%s: self tests unavailable\n", __FUNCTION__);
   return -EPERM;
}
