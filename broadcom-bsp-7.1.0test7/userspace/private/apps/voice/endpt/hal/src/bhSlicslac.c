/****************************************************************************
*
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
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include <env.h>
#include <bcm_slicslac.h>
#include <vd_voice.h>
#include <endpoint_api.h>
#include <boardhal.h>
#include <vrgLog.h>
#include <bcm_slic_pwrctl.h>

/* ---- Private Constants and Types -------------------------------------- */
#define SS_DRIVER_PATH     "/dev/" SSDEV_NAME
#define RED                "\e[31m"
#define GREEN              "\e[32m"
#define NORMAL             "\e[0m"
#define PASS               GREEN "PASS" NORMAL
#define FAIL               RED "FAIL" NORMAL

#define SHORT_RESISTANCE   150000
#define MIN_MILLIRENS      175
#define MAX_MILLIRENS      5000
#define MAX_HP_AC          50000
#define MAX_HP_DC          120000
#define MAX_FEF_AC         10000
#define MAX_FEF_DC         6000

/* ---- External Variables ----------------------------------------------- */
extern VOICE_CARD_PARMS vp;

/* ---- Private Variables ------------------------------------------------ */
static int ss_fp = -1;

/* ---- Private Function Prototypes -------------------------------------- */
static void bhHandleSSEvent(struct epoll_event *event);
static void bhSSLTResults(struct ss_lt_result *res);
static int bhSetSlicPower(uint32_t state);

extern void BoardHalSsEventCallback(struct BOARD_HAL_LT_EVENT *event);

/* ---- Functions -------------------------------------------------------- */
/****************************************************************************
** FUNCTION:   bhSetSlicPower
**
** PURPOSE:    turn on/off SLIC/SLAC power
**
** PARAMETERS: power state
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
static int bhSetSlicPower(uint32_t state)
{
   int ret,fd;
   char buff[50];

   snprintf(buff,sizeof(buff),"/dev/%s",DEV_SLIC_PWR_FILE);
   fd = open(buff, O_WRONLY);
   if (fd != -1) {
      snprintf(buff,sizeof(buff),"%d", state ? 1:0);
      ret = write(fd,buff,1);
      if (ret == -1) {
         bhLogErr("%s: error, write to device wrong (error=%s). Slic init failed.\n", __func__,strerror(errno));
         close(fd);
         return ret;
      }
      close(fd);
   }
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalSsInit
**
** PURPOSE:    Initialize the SLIC/SLAC driver
**
** PARAMETERS: country - configured country profile
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSsInit(VRG_COUNTRY country)
{
   if (bhSetSlicPower(SLIC_POWER_ON))
      return -1;
  
   /* Open the driver */
   if(ss_fp > 0)
   {
      bhLogErr("%s: driver already opened\n", __func__);
      return -1;
   }

   ss_fp = open(SS_DRIVER_PATH, O_RDWR);
   if(ss_fp <= 0)
   {
      bhLogErr("%s: unable to open driver - %d\n", __func__, ss_fp);
      return -1;
   }
   if(ioctl(ss_fp, SS_CMD_SET_VDC, &vp) < 0)
   {
      bhLogErr("%s: error during setting voice daughter card parameter - %s\n", __func__, strerror(errno));
      return -1;
   }

   /* Register our event handler */
   bhEventPoll(ss_fp, EPOLLIN, bhHandleSSEvent);

   return ioctl(ss_fp, SS_CMD_INIT, country);
}


/****************************************************************************
** FUNCTION:   boardHalSsDeinit
**
** PURPOSE:    Shutdown the SLIC/SLAC driver
**
** PARAMETERS: none
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSsDeinit(void)
{
   int ret;

   if(ss_fp > 0)
   {
      bhEventPollUnReg(ss_fp);
      ret = ioctl(ss_fp, SS_CMD_DEINIT);
      close(ss_fp);
      ss_fp = -1;
      if (ret) {
        bhLogErr("%s: Slic deinit failed.Error=%s.\n", __func__,strerror(errno));
        return ret;
      } 

      if (bhSetSlicPower(SLIC_POWER_OFF))
         return -1;
   }

   return 0;
}


/****************************************************************************
** FUNCTION:   boardHalSsSetLogLevel
**
** PURPOSE:    Set the log level for the SLICSLAC driver
**
** PARAMETERS: level - new log level (0-7)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSsSetLogLevel(int level)
{
   int fp = open(SS_DRIVER_PATH, O_RDWR);
   if(fp < 0)
   {
      bhLogErr("%s: error unable to open driver (%d) - %d\n", __func__, fp, errno);
   }
   else
   {
      if(ioctl(fp, SS_CMD_SETLOGLEVEL, level) < 0)
         bhLogErr("%s: error during ioctl - %d\n", __func__, errno);
      close(fp);
   }
}

/****************************************************************************
** FUNCTION:   boardHalSlicEnable
**
** PURPOSE:    Enable/disable the SLIC interface on the line
**
** PARAMETERS: ept    - endpoint id of physical interface to control
**             enable - 0 to disable, 1 to enable
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSlicEnable(int ept, BOOL enable)
{
   SSARG_SETSLICENABLE arg;

   arg.ept_id = ept;
   arg.value  = enable;
   return ioctl(ss_fp, SS_CMD_SETSLICENABLE, &arg);
}

/****************************************************************************
** FUNCTION:   boardHalGetDlp
**
** PURPOSE:    Get the Decode Level Point for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    DLP value
**
****************************************************************************/
int boardHalGetDlp(int ept)
{
   if(boardHalIsType(ept, DSPHAL_TYPE_FXS) ||
      boardHalIsType(ept, DSPHAL_TYPE_FXO))
   {
      SSARG_SLICSLACGAINS arg = { 0 };
      arg.ept_id = ept;
      if(ioctl(ss_fp, SS_CMD_GETDLP, &arg) < 0)
      {
         bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
         return 0;
      }
      return arg.dlp;
   }
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalGetElp
**
** PURPOSE:    Get the Encode Level Point for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    ELP value
**
****************************************************************************/
int boardHalGetElp(int ept)
{
   if(boardHalIsType(ept, DSPHAL_TYPE_FXS) ||
      boardHalIsType(ept, DSPHAL_TYPE_FXO))
   {
      SSARG_SLICSLACGAINS arg = { 0 };
      arg.ept_id = ept;
      if(ioctl(ss_fp, SS_CMD_GETELP, &arg) < 0)
      {
         bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
         return 0;
      }
      return arg.elp;
   }
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalSetRingParms
**
** PURPOSE:    Set the ring parameters for the given endpoint
**
** PARAMETERS: ept        - endpoint id of SLIC channel
**             freq       - ringing frequency
**             wave       - ringing waveshape
**             vol        - ringing voltage
**             offset     - ringing DC offset
**             offsetCal  - ringing DC offset calibration
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetRingParms(int ept, int freq, int wave, int vol, int offset, int offsetCal)
{
   SSARG_RINGPARMS arg;

   arg.ept_id      = ept;
   arg.frequency   = freq;
   arg.waveshape   = wave;
   arg.voltage     = vol;
   arg.offset      = offset;
   arg.offset_cal  = offsetCal;

   if(ioctl(ss_fp, SS_CMD_SETRINGPARMS, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalIsOffhook
**
** PURPOSE:    Get the offhook status for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    Offhook status
**
****************************************************************************/
int boardHalIsOffhook(int ept)
{
   return (ioctl(ss_fp, SS_CMD_ISOFFHOOK, ept) > 0);
}

/****************************************************************************
** FUNCTION:   boardHalSetSlicMode
**
** PURPOSE:    Set the SLIC/DAA mode for the given endpoint
**
** PARAMETERS: ept  - endpoint id of SLIC/DAA channel
**             mode - mode
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicMode(int ept, enum ss_slic_mode mode)
{
   SSARG_MODECONTROL arg;

   arg.ept_id = ept;
   arg.mode   = mode;

   if(ioctl(ss_fp, SS_CMD_MODECONTROL, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalSetSlicPhaseRev
**
** PURPOSE:    Set the SLIC phase reversal for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC/DAA channel
**             phrev - phase reversal (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicPhaseRev(int ept, int phrev)
{
   SSARG_PHREVCONTROL arg;

   arg.ept_id = ept;
   arg.value  = phrev;

   if(ioctl(ss_fp, SS_CMD_PHREVCONTROL, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalGetLoopCurrent
**
** PURPOSE:    Get the loop current mode for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    ss_daa_loop
**
****************************************************************************/
enum ss_daa_loop boardHalGetLoopCurrent(int ept)
{
   return ioctl(ss_fp, SS_CMD_GETLOOPCURRENT, ept);
}

/****************************************************************************
** FUNCTION:   boardHalIsRingActive
**
** PURPOSE:    Get the ringing status for the given endpoint
**
** PARAMETERS: ept - endpoint id of SLIC channel
**
** RETURNS:    Ringing status
**
****************************************************************************/
int boardHalIsRingActive(int ept)
{
   return ioctl(ss_fp, SS_CMD_ISRINGACTIVE, ept);
}

/****************************************************************************
** FUNCTION:   boardHalGetSlicParms
**
** PURPOSE:    Get the SLIC parameters for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             phrev - phase reversal status
**             lc    - loop current status
**             ps    - slic power source
**             mode  - mode of slic
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalGetSlicParms(int ept, int *phrev, int *lc, int *ps, int *mode)
{
   SSARG_SLICPARMS arg = { 0 };

   arg.ept_id = ept;
   if(ioctl(ss_fp, SS_CMD_PHREVCONTROL, &arg) < 0)
   {
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
      return;
   }

   *phrev = arg.phase_reversal;
   *lc    = arg.loop_current;
   *ps    = arg.power_source;
   *mode  = arg.slic_mode;
}

/****************************************************************************
** FUNCTION:   boardHalProcessSlicEvents
**
** PURPOSE:    Process the SLIC events for the given endpoint
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalProcessSlicEvents(int ept)
{
   if(ioctl(ss_fp, SS_CMD_PROCESSEVENTS, ept) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalSendPulseSignal
**
** PURPOSE:    Generate Pulse Metering Signal
**
** PARAMETERS: ept  - endpoint to control
**             dur  - duration of signal
**             per  - period of signal
**             rep  - number of repetitions of signal
**             amp  - amplitude of signal
**             freq - frequency of signal
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSendPulseSignal(int ept, int dur, int per, int rep, int amp, int freq)
{
   SSARG_APM_PULSEMETERING arg;

   arg.ept_id    = ept;
   arg.duration  = dur;
   arg.period    = per;
   arg.reps      = rep;
   arg.amplitude = amp;
   arg.frequency = freq;

   if(ioctl(ss_fp, SS_CMD_APM_PULSEMETERING, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalSetSlicBoostedLoopCurrent
**
** PURPOSE:    Enable/disable boosted loop current for the given SLIC
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicBoostedLoopCurrent(int ept, int value)
{
   SSARG_SETBOOSTEDLOOPCURRENT arg;

   arg.ept_id = ept;
   arg.value  = value;

   if(ioctl(ss_fp, SS_CMD_SETBOOSTEDLOOPCURRENT, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalSetSlicPowerSource
**
** PURPOSE:    Set the power source for the SLIC
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set
**
** RETURNS:    Nothing.
**
****************************************************************************/
void boardHalSetSlicPowerSource(int ept, int value)
{
   SSARG_SETPOWERSOURCE arg;

   arg.ept_id = ept;
   arg.source = value;

   if(ioctl(ss_fp, SS_CMD_SETPOWERSOURCE, &arg) < 0)
      bhLogErr("%s: error during ioctl - %s\n", __func__, strerror(errno));
}

/****************************************************************************
** FUNCTION:   boardHalSetFastSlicMode
**
** PURPOSE:    Enable/disable fast slic mode
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
int boardHalSetFastSlicMode(int ept, int value)
{
   SSARG_SETFASTSLICMODE arg;

   arg.ept_id = ept;
   arg.value  = value;

   return ioctl(ss_fp, SS_CMD_SETFASTSLICMODE, &arg);
}

/****************************************************************************
** FUNCTION:   boardHalLedControl
**
** PURPOSE:    Enable/disable LED for channel
**
** PARAMETERS: ept   - endpoint id of SLIC channel
**             value - value to set (1 == on; 0 == off)
**
** RETURNS:    Nothing.
**
****************************************************************************/
int boardHalLedControl(int ept, int value)
{
   /* Not currently supported */
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalSetAnalogLoopback
**
** PURPOSE:    Set GPIO offhook pin to enable/disable analog loopback.
**
** PARAMETERS: ept     - lineID to enable/disable analog loopback
**             enabled - 0 to disable, 1 to enable
**
** RETURNS:    none
**
****************************************************************************/
void boardHalSetAnalogLoopback( int ept, BOOL enabled )
{
   SSARG_TEST_LOAD arg;

   arg.ept_id  = ept;
   arg.enable  = enabled;

   ioctl(ss_fp, SS_CMD_TEST_LOAD, &arg);
   return;
}


/****************************************************************************
** FUNCTION:   boardHalSlicHistoryRate
**
** PURPOSE:    Return the SLIC history rate (in msec)
**
** PARAMETERS: ept - endpoint id
**
** RETURNS:    rate value if enabled, 0 if disabled, error code otherwise
**
****************************************************************************/
int boardHalSlicHistoryRate(int ept)
{
   /* history is currently unimplemented */
   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalSlicHistorySize
**
** PURPOSE:    Return the number of available hook samples waiting for
**             processing. If history is disabled, this will always return 1
**
** PARAMETERS: ept - endpoint id
**
** RETURNS:    history size on success, error code otherwise
**
****************************************************************************/
int boardHalSlicHistorySize(int ept)
{
   /* history is currently unimplemented */
   return 1;
}

/****************************************************************************
** FUNCTION:   boardHalSlicLineTest
**
** PURPOSE:    Start a line diagnostic test for a given slic channel
**
** PARAMETERS: ept      - endpoint id
**             test_id  - line test id (enum ss_line_test_id)
**
** RETURNS:    0 on success, error code otherwise
**
****************************************************************************/
int boardHalSlicLineTest(int ept, unsigned int test_id)
{
   SSARG_LINE_TEST arg;

   arg.ept_id  = ept;
   arg.test_id = test_id;

   return ioctl(ss_fp, SS_CMD_LINE_TEST, &arg);
}


/* Handle events when polling */
static void bhHandleSSEvent(struct epoll_event *event)
{
   int ret;
   struct ssevt *evt;
   if(!(event->events & EPOLLIN))
      return;

   /* Try to read the message */
   evt = malloc(2048);
   ret = read(ss_fp, evt, 2048);
   if(ret <= 0)
   {
      bhLogWarning("%s: Unable to read data\n", __func__);
      goto out;
   }

   /* Parse the event */
   switch(evt->id)
   {
      case SS_EVT_LINE_TEST_RESULTS:
         bhSSLTResults((struct ss_lt_result*) &evt->data);
         break;

      default:
         bhLogWarning("%s: Unknown event %d\n", __func__, evt->id);
         break;
   }

out:
   free(evt);
}


static void bhSSLTResults(struct ss_lt_result *res)
{
   if(res->ret)
   {
      bhLogErr("%s: ept %d, line test %d returned %d\n", __func__, res->ept_id, res->test_id, res->ret);
      return;
   }

   bhLog("Line Test Results for endpoint %d:\n", res->ept_id);
   bhLog("=====================================\n");
   switch(res->test_id)
   {
      case TEST_VOLTAGE:
         bhLog("   Tip-ground voltage AC (mVrms) : %d\n", res->data.volt.tac);
         bhLog("   Tip-ground voltage DC (mV)    : %d\n", res->data.volt.tdc);
         bhLog("   Ring-ground voltage AC (mVrms): %d\n", res->data.volt.rac);
         bhLog("   Ring-ground voltage DC (mV)   : %d\n\n", res->data.volt.rdc);
         break;

      case TEST_IMPEDANCE:
         bhLog("   Tip-ground impedance (ohms) : %d\n", res->data.imp.tg);
         bhLog("   Ring-ground impedance (ohms): %d\n", res->data.imp.rg);
         bhLog("   Tip-Ring impedance (ohms)   : %d\n\n", res->data.imp.tr);
         break;

      case TEST_OFFHOOK:
         bhLog("   Offhook: %s\n\n", res->data.u32 ? "Yes" : "No");
         break;

      case TEST_REN:
         bhLog("   REN (mren): %d\n\n", res->data.u32);
         break;

      case TEST_SELF:
         /* Not yet implemented */
      default:
         bhLog("Invalid or unimplemented test. No results.\n\n");
         break;
   }
   bhLog("=====================================\n");
   
   BoardHalSsEventCallback((struct BOARD_HAL_LT_EVENT *) res);
}
