/***************************************************************************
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

#define _GNU_SOURCE
#include <errno.h>
#include <bosTask.h>
#include <sched.h>
#include <string.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/prctl.h>
#include <unistd.h>

#include <env.h>
#include <endpoint_api.h>
#include <lhapiExtension.h>
#include <voiceCfg.h>
#include <vrgLog.h>
#include <boardhal.h>

/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */
#define HTSK_SLEEP_DELAY    100
#define COLUMN_WIDTH        15

/* Task properities */
#define DSP_TASK_NAME            "HTSK"
#define DSP_TASK_STACKSIZE       ( 1024 * 8 )

#ifndef DSP_TASK_PRIORITY
#define DSP_TASK_PRIORITY        BOS_TASK_CLASS_HIGH
#endif

#define PRINT_CAP(x,y)      bhLogInfo("\t%-*s %d\n", COLUMN_WIDTH, (x), ((y) ? 1 : 0) )
#define SET_CODEC(x,y)      dspCfg->codecCapabilities[x] = ((y) ? CODEC_SUPPORTED : CODEC_UNSUPPORTED)

#define RET_ON_ERR(status, arg)     do {                               \
      status = arg;                                                    \
      if(status) {                                                     \
         bhLogInfo("%s [%d]: Error - %s\n", __func__, __LINE__,        \
               strerror(errno));                                       \
         return -1;                                                    \
      }                                                                \
   } while (0)

/* ---- Private Variables ------------------------------------------------ */
static BOS_TASK_ID   dspTaskId=0;
static BOOL        haltDsp;
static void        (*dspTaskFunc)(void) = NULL;


/* ---- Private Function Prototypes -------------------------------------- */
static void dspTaskMain( BOS_TASK_ARG taskArg);
static void dsp_task_fixups(void);


/* ---- Functions -------------------------------------------------------- */

/****************************************************************************
** FUNCTION:      boardHalDspInit
**
** PURPOSE:       Initialization of the DSP timer processing task.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, -1 on failure.
**
** NOTE:
****************************************************************************/
int boardHalDspInit( void )
{
   int status;
   if ( dspTaskId != 0 )
   {
      bhLogErr("%s: DSP task is already initialized.\n", __func__);
      return (-1);
   }

   /* Make sure the DSP callback function is wiped until the DSP is configured */
   dspTaskFunc = NULL;

   status = bosTaskCreateEx( DSP_TASK_NAME,
                             DSP_TASK_STACKSIZE,
                             sched_get_priority_max(SCHED_FIFO), /*   DSP_TASK_PRIORITY,*/
                             NULL,
                             dspTaskMain,
                             NULL,
                             0,
                             &dspTaskId );

  if ( status == BOS_STATUS_OK )
  {
      haltDsp = FALSE;
      return ( 0 );
   }
 else
   {
      return ( -1 );
   }
}


/****************************************************************************
** FUNCTION:   boardHalDspDeinit
**
** PURPOSE:    DSP task deinit - call once during system shutdown.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:       It is assumed that this function is only called after the
**             task has been notified of a pending application reset, and it
**             has acknowledged the notification. This implies that the
**             task is currently blocked, waiting to be resumed so that they may
**             complete the shutdown procedure.
**
**             It is also assumed that no task is currently blocked on any OS
**             resource that was created in the module initialization functions.
**
****************************************************************************/
void boardHalDspDeinit( void )
{
   /* Shutdown task */
   if ( dspTaskId != 0 ) 
   {   
      /* Currently, the task should be blocked in the reset-acknowledgement state.
       * Advance the task to the reset-active state. This will cause the task to
       * resume operation. In this state, the task should perform any operations
       * required for proper shutdown before exiting from its main task function. */
      bosTaskProceedToShutdown( &dspTaskId );

      /* Wait for the task to complete de-initialization */
      bosTaskWaitForDone( &dspTaskId );

      /* Cleanup task */
      bosTaskDestroy( &dspTaskId );

      dspTaskId = 0;
   }   
   else
   {
      bhLogErr("%s: DSP task is not initialized.\n", __func__);
   }
}


/****************************************************************************
** FUNCTION:   boardHalDspTaskHalt
**
** PURPOSE:    Halt the DSP task
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
****************************************************************************/
void boardHalDspTaskHalt( void )
{
   haltDsp = TRUE;
}


/****************************************************************************
** FUNCTION:   boardHalDspTaskResume
**
** PURPOSE:    Resume the DSP task
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
****************************************************************************/
void boardHalDspTaskResume( void )
{
   haltDsp = FALSE;
}

/****************************************************************************
** FUNCTION:   boardHalDspRegisterCallback
**
** PURPOSE:    Registers callback of DSP task to invoke when triggered by the
**             tick from the DSPHAL driver.
**
** PARAMETERS: func - dsp callback function
**
** RETURNS:    void
**
** NOTE:
****************************************************************************/
void boardHalDspRegisterCallback( void (*func)(void) )
{
   dspTaskFunc = func;
}


/****************************************************************************
** FUNCTION:   boardHalDspDisplayCfg
**
** PURPOSE:    Displays DSP configuration and capabilities.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:
**
****************************************************************************/
void boardHalDspDisplayCfg( void )
{
   bhLogInfo("DSP BUILD DATE:         %s\n", XCFG_LDX_BUILD_DATE);
   bhLogInfo("Capabilities:\n");
   PRINT_CAP("G.711:",      XCFG_G711_SUPPORT);
   PRINT_CAP("G.722:",      XCFG_G722_SUPPORT);
   PRINT_CAP("G.723.1a:",   XCFG_G7231_ANNEX_A);
   PRINT_CAP("G.723.1:",    XCFG_G7231_SUPPORT);
   PRINT_CAP("G.726:",      XCFG_G726_SUPPORT);
   PRINT_CAP("G.728:",      XCFG_G728_SUPPORT);
   PRINT_CAP("G.729:",      XCFG_G729_SUPPORT);
   PRINT_CAP("G.729A:",     XCFG_G729_ANNEX_A);
   PRINT_CAP("G.729B:",     XCFG_G729_ANNEX_B);
   PRINT_CAP("G.729E:",     XCFG_G729_ANNEX_E);
   PRINT_CAP("BV32:",       XCFG_BV32_SUPPORT);
   PRINT_CAP("LINPCM64:",   XCFG_LINPCM64_SUPPORT);
   PRINT_CAP("LINPCM128:",  XCFG_LPCMNB_SUPPORT);
   PRINT_CAP("LINPCM256:",  XCFG_LPCMWB_SUPPORT);
   PRINT_CAP("iLBC:",       XCFG_ILBC_SUPPORT);
   PRINT_CAP("AMR:",        XCFG_GSMAMR_SUPPORT);
   PRINT_CAP("EFR:",        XCFG_GSMEFR_SUPPORT);
   PRINT_CAP("FR:",         XCFG_GSMFR_SUPPORT);
   PRINT_CAP("HR:",         XCFG_GSMHR_SUPPORT);
   PRINT_CAP("AMRWB:",      XCFG_AMRWB_SUPPORT);
   PRINT_CAP("EVS:",        XCFG_EVS_SUPPORT);
   PRINT_CAP("T.38:",       XCFG_FAX_SUPPORT);
   PRINT_CAP("Wideband:",   XCFG_HSF_WIDEBAND_SUPPORT);
   PRINT_CAP("GPLC:",       XCFG_GPLC_SUPPORT);
   PRINT_CAP("BVC:",        XCFG_BVC_SUPPORT);
   PRINT_CAP("G711APX1:",   XCFG_G711_APPENDIX_I);

   bhLogInfo("\n");
   bhLogInfo("\tFrame rate:           %d ms\n", XCFG_CFG_FRAME_SYNC_SAMPLES >> 3);

   bhLogInfo("\n");
   bhLogInfo("\tMax line vhds:        %d\n", XCFG_VHD_NUM_LINE_VHDS);
   bhLogInfo("\tMax full connections: %d\n", XCFG_VHD_NUM_GATEWAY_VHDS);
   bhLogInfo("\tMax lite connections: %d\n", XCFG_VHD_NUM_CONF_VHDS);
}


/****************************************************************************
** FUNCTION:   boardHalDspPrintCfg
**
** PURPOSE:    Retrieves DSP configuration and capabilities.
**
** PARAMETERS: dspCfg   (out) DSP config info.
**
** RETURNS:    none.
**
** NOTE:
**
****************************************************************************/
void boardHalDspGetCfg( BOARD_HAL_DSP_CFG *dspCfg )
{
   SET_CODEC(CODEC_PCMU,          XCFG_G711_SUPPORT);
   SET_CODEC(CODEC_PCMA,          XCFG_G711_SUPPORT);
   SET_CODEC(CODEC_G722_MODE_1,   XCFG_G722_SUPPORT);
   SET_CODEC(CODEC_G729,          XCFG_G729_SUPPORT);
   SET_CODEC(CODEC_G729A,         XCFG_G729_ANNEX_A);
   SET_CODEC(CODEC_G729B,         XCFG_G729_ANNEX_B);
   SET_CODEC(CODEC_G729E,         XCFG_G729_ANNEX_E);
   SET_CODEC(CODEC_G7231_53,      XCFG_G7231_SUPPORT);
   SET_CODEC(CODEC_G7231_63,      XCFG_G7231_SUPPORT);
   SET_CODEC(CODEC_G7231_VAR,     XCFG_G7231_SUPPORT);
   SET_CODEC(CODEC_G7231_53_VAR,  XCFG_G7231_SUPPORT);
   SET_CODEC(CODEC_G7231_63_VAR,  XCFG_G7231_SUPPORT);
   SET_CODEC(CODEC_G728,          XCFG_G728_SUPPORT);
   SET_CODEC(CODEC_G726_16,       XCFG_G726_SUPPORT);
   SET_CODEC(CODEC_G726_24,       XCFG_G726_SUPPORT);
   SET_CODEC(CODEC_G726_32,       XCFG_G726_SUPPORT);
   SET_CODEC(CODEC_G726_40,       XCFG_G726_SUPPORT);
   SET_CODEC(CODEC_BV32,          XCFG_BV32_SUPPORT);
   SET_CODEC(CODEC_LINPCM64,      XCFG_LINPCM64_SUPPORT);
   SET_CODEC(CODEC_CLEARCHANNEL,  XCFG_LINPCM64_SUPPORT);
   SET_CODEC(CODEC_LINPCM128,     XCFG_LPCMNB_SUPPORT);
   SET_CODEC(CODEC_LINPCM256,     XCFG_LPCMWB_SUPPORT);
   SET_CODEC(CODEC_ILBC_20,       XCFG_ILBC_SUPPORT);
   SET_CODEC(CODEC_ILBC_30,       XCFG_ILBC_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_12K,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_10K,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_795,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_740,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_670,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_590,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_515,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_475,    XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_12K, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_10K, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_795, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_740, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_670, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_590, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_515, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMAMR_OA_475, XCFG_GSMAMR_SUPPORT);
   SET_CODEC(CODEC_GSMEFR,        XCFG_GSMEFR_SUPPORT);
   SET_CODEC(CODEC_GSMFR,         XCFG_GSMFR_SUPPORT);
   SET_CODEC(CODEC_GSMHR,         XCFG_GSMHR_SUPPORT);
   SET_CODEC(CODEC_AMRWB_66,      XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_885,     XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_1265,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_1425,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_1585,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_1825,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_1985,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_2305,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_2385,    XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_66,   XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_885,  XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_1265, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_1425, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_1585, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_1825, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_1985, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_2305, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_AMRWB_OA_2385, XCFG_AMRWB_SUPPORT);
   SET_CODEC(CODEC_EVS_2800_NB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_7200_NB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_8000_NB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_9600_NB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_13200_NB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_16400_NB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_24400_NB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_2800_WB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_7200_WB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_8000_WB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_9600_WB,   XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_13200_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_16400_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_24400_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_32000_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_48000_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_64000_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_96000_WB,  XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_EVS_128000_WB, XCFG_EVS_SUPPORT);
   SET_CODEC(CODEC_T38,           XCFG_FAX_SUPPORT);
   SET_CODEC(CODEC_T38_MUTE,      XCFG_FAX_SUPPORT);

   /* Always support NTE 'codec' */
   SET_CODEC(CODEC_NTE, 1);

   dspCfg->isWidebandEnabled = XCFG_HSF_WIDEBAND_SUPPORT;
   dspCfg->frameSyncSamples  = XCFG_CFG_FRAME_SYNC_SAMPLES;
   dspCfg->maxEndPts         = XCFG_VHD_NUM_LINE_VHDS;
   dspCfg->maxFullCnxs       = XCFG_VHD_NUM_GATEWAY_VHDS;
   dspCfg->maxLiteCnxs       = XCFG_VHD_NUM_CONF_VHDS;
   dspCfg->gplcSupport       = XCFG_GPLC_SUPPORT;
   dspCfg->bvcSupport        = XCFG_BVC_SUPPORT;
   dspCfg->g711Apx1Support   = XCFG_G711_APPENDIX_I;
   dspCfg->isEquEnabled      = XCFG_APP_EQU_SUPPORT;

   /* Redundancy support. RFC 2198, used for VBD V.152 mode. */
   SET_CODEC(CODEC_RED, 1);
   dspCfg->maxRfc2198Level = 2;

   /* Always support legacy voice band data and VBD V.152 */
   dspCfg->vbdCapability     = EPVBDMODE_NONE | EPVBDMODE_LEGACY | EPVBDMODE_V152;
}


/*****************************************************************************
** FUNCTION:   dspTaskMain
**
** PURPOSE:    Main task function for DSP processing timer task. This task
**             simply calls the callback registered by the client.
**
** PARAMETERS: taskArg - not used
**
** RETURNS:    none
**
** NOTE:
*****************************************************************************/
static void dspTaskMain( BOS_TASK_ARG taskArg)
{
   int ret;

   dsp_task_fixups();

   bhLogNotice("%s: Enter\n", __func__);

   while(1)
   {
      /* Wait for tick from the driver to run the DSP. If there is some error
       * while waiting for the tick, sleep and try again */
      ret = boardHalDspHalWaitTick();

      /* added cancel point for pthread_cancel() call to quit this
       * thread.
       */
      pthread_testcancel();

      /* if the WaitTick interrupt by signal, continue */
      if( errno == EINTR )
      {
         continue;
      }
      /* other failure, like invalid file descriptor, delay 100 ms */
      else if( ret )
      {
          usleep( 100*1000 );
          continue;
      }

#ifdef BRCM_VOICE_DPR_ENABLED
      boardhalProfilerEnter( 0 );
#endif
      /* Invoke the DSP */
      if(!haltDsp && dspTaskFunc)
         dspTaskFunc();

#ifdef BRCM_VOICE_DPR_ENABLED
      boardhalProfilerExit( 0 );
#endif
   }

   bhLogNotice("Exiting HTSK\n");
   return;
}


static void dsp_task_fixups(void)
{
#if defined(CHIP_6846)
   cpu_set_t cpuset;
   CPU_ZERO(&cpuset);
   /* NEON only on the first TP. Thus, we have to pin the DSP
    * task to that TP */
   CPU_SET(0, &cpuset);
   if(sched_setaffinity(0, sizeof(cpu_set_t), &cpuset))
      bhLogErr("%s: Unable to set affinity - %s\n", __func__, strerror(errno));
#endif
}
