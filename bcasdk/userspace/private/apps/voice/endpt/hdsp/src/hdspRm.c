/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Filename: hdspRm.c
*
****************************************************************************
*    Description:
*
*     This file implements resource manager helper functions; as well as
*     user-defined commands.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <env.h>
#include <vrgLog.h>
#include <hdspCfg.h>
#include <hapi.h>
#include "hdspRm.h"
#include "hdspCmd.h"
#include "hdspHal.h"

#include <istw.h>

/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */
/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */
/* ---- Functions -------------------------------------------------------- */


/*
*****************************************************************************
** FUNCTION:   hdspRmGetTotalMips
**
** PURPOSE:    Gets the current DSP mips usage
**
** PARAMETERS: none
**
** RETURNS:    MIPS usage
**
** NOTE:
**
*****************************************************************************
*/
SINT32 hdspRmGetTotalMips( void )
{
   UINT32 mipsCount = 0;

   return (SINT32) mipsCount;
}


/*****************************************************************************
*  FUNCTION:   hdspRmQueryDspBuffers
*
*  PURPOSE:    To display DSP buffer pool stats
*
*  PARAMETERS: dsp     - the DSP number.
*
*  RETURNS:    none
*
*  NOTE:
*****************************************************************************/
void hdspRmQueryDspBuffers( int dsp )
{
   SINT16 result;
   HAPI_RM_DSPBUFSTATS bufStats;

   /*
   ** The dspNumber field must be filled in as an input.
   ** This should come from the endpt level as an input parameter,
   ** but we'll hack it to 0 for now.
   */
   bufStats.dspNumber = dsp;

   /*
   ** Query DSP stats.
   */
   result = hdspSendCmdData( ((dsp << 8) | HAPIRESMAN),
                             HAPI_RM_DSP_BUFFER_QUERY_CMD,
                             HSCMDRESP,
                             sizeof( HAPI_RM_DSPBUFSTATS ),
                             &bufStats );

   if ( result != HAPISUCCESS )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_HDSP,  "Error : Query buffer failed."));
   }
   else
   {

      VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "DSP - Buffer Manager Information:"));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t Free/Low Buffers in Message Buffer Pool",
                  bufStats.hapiMsgBufPoolnumFree,
                  bufStats.hapiMsgBufPoollowWater));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t Free/Low Buffers in Extended Data Buffer Pool",
                  bufStats.hapiExtDataBufPoolnumFree,
                  bufStats.hapiExtDataBufPoollowWater));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t\t Free/Low Buffers in Big Extended Data Buffer Pool",
                  bufStats.hapiBigExtDataBufPoolnumFree,
                  bufStats.hapiBigExtDataBufPoollowWater));
   }

#if LDX_CFG_DISTRIBUTED_HOST
   /*
   ** Query host stats.
   */
   result = hdspSendCmdData( ((dsp << 8) | HAPIRESMAN),
                             HAPI_RM_HOST_BUFFER_QUERY_CMD,
                             HSCMDRESP,
                             sizeof( HAPI_RM_DSPBUFSTATS ),
                             &bufStats );


   if ( result != HAPISUCCESS )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_HDSP,  "Error : Query buffer failed."));
   }
   else
   {

      VRG_LOG_DBG((VRG_LOG_MOD_HDSP,  "Host - Buffer Manager Information:"));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t Free/Low Buffers in Message Buffer Pool",
                  bufStats.hapiMsgBufPoolnumFree,
                  bufStats.hapiMsgBufPoollowWater));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t Free/Low Buffers in Extended Data Buffer Pool",
                  bufStats.hapiExtDataBufPoolnumFree,
                  bufStats.hapiExtDataBufPoollowWater));
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "%u %u:\t\t Free/Low Buffers in Big Extended Data Buffer Pool",
                  bufStats.hapiBigExtDataBufPoolnumFree,
                  bufStats.hapiBigExtDataBufPoollowWater));
   }
#endif 
}


/*****************************************************************************
*  FUNCTION:   hdspRmSwitchBoardConnect
*
*  PURPOSE:    Connect and/or disconnect switchboard connections.
*
*  PARAMETERS: srcHandle      (in)  Source VHD handle for SB connection.
*              srcInterface   (in)  Source interface (top-of-stack or bottom-of-stack).
*              dstHandle      (in)  Destination handle for SB connection.
*              dstInterface   (in)  Destination interface (top-of-stack or bottom-of-stack).
*              type           (in)  Connection type: simple/duplex.
*              bConnect       (in)  Connect/disconnect flag.
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
SINT16 hdspRmSwitchBoardConnect
(
   UINT16               srcHandle,
   HAPI_SWB_INTERFACE   srcInterface,
   UINT16               dstHandle,
   HAPI_SWB_INTERFACE   dstInterface,
   HAPI_SWB_TYPE        type,
   BOOL                 bConnect
)
{
   SINT16            status;
   HAPI_SWB_PARAMS   swbParms;
   UINT16            cmd;

   /*
   ** Setup parameters for switchboard interaction
   */
   swbParms.srcHandle    = srcHandle;
   swbParms.srcInterface = srcInterface;
   swbParms.dstHandle    = dstHandle;
   swbParms.dstInterface = dstInterface;
   swbParms.type         = type;

   cmd = ( bConnect == TRUE ) ? HAPI_SWB_CONNECT_CMD : HAPI_SWB_DISCONNECT_CMD;

   /* Since events from HAPIRESMAN are normally ignored by the idle state
    * watchdog, use a special handle to register the activity. */
   istwEvent(HDSP_RM_HANDLE, ISTW_GENERIC_EVT, 0);
   status = hdspSendCmdData( ((hdspHalGetDspIndex(srcHandle) << 8) | HAPIRESMAN),
                             cmd,
                             HSCMDEXTDATA,
                             sizeof(swbParms),
                             &swbParms );

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "ERROR setting switchboard connection for src 0x%x and dst 0x%x",
                srcHandle, dstHandle ));

   }
   else
   {
      VRG_LOG_DBG(( VRG_LOG_MOD_HDSP, "Switchboard %s (type %s): VHD 0x%x/%d with VHD 0x%x/%d", 
                (bConnect ? "ON" : "OFF"), 
                ((type == HAPI_SWB_SIMPLEX) ? "Simplex" : "Duplex"),
                srcHandle, srcInterface, 
                dstHandle, dstInterface));
      
   }

   return ( status );
}

/*****************************************************************************
*  FUNCTION:   hdspRmSetFramesizeAndMode
*
*  PURPOSE:    Set the frame size and mode of a VHD.
*
*  PARAMETERS: vhdHandle      (in)  VHD handle.
*              frameSize       (in)  Frame size to set for the VHD.
*              mode      (in)  Mode to set for the VHD (narrow band wideband).
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
SINT16 hdspRmSetFramesizeAndMode
(
   UINT16               vhdHandle,
   UINT16               frameSize,
   HAPI_RM_VHD_MODE     mode
)
{
   SINT16        status;

   /* Mode validity check */
   if ( mode >= HAPI_RM_VHD_MAX_MODES )
   {
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "Invalid mode %d", mode ));
      return HAPIFAILURE;
   }

   status = hdspSendCmd( ((hdspHalGetDspIndex(vhdHandle) << 8) | HAPIRESMAN),
                         HAPI_RM_SET_FRAME_SIZE_CMD,
                         HSCMDDATA,
                         vhdHandle,
                         (mode << HAPI_RM_MEDQ_CMD_MODE_SHIFT) | frameSize );

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "ERROR setting frame size and mode for vhd 0x%x", vhdHandle ));

   }
   else
   {
      VRG_LOG_DBG(( VRG_LOG_MOD_HDSP, "VHD 0x%x: Frame size = %d, Mode = %s", 
                 vhdHandle, frameSize, (mode == HAPI_RM_VHD_NARROWBAND_MODE) ? "Narrowband" : "Wideband"));
   }

   return ( status );
}

/*****************************************************************************
*  FUNCTION:   hdspRmSetVhdProcessing
*
*  PURPOSE:    Enable or disable ingress and/or egress VHD processing.
*
*  PARAMETERS: vhdHandle (in)  VHD handle.
*              direction (in)  Processing direction to control.
*              state     (in)  Enable or disable processing.
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
SINT16 hdspRmSetVhdProcessing
(
   UINT16               vhdHandle,
   HAPI_RM_DIRECTION    direction,
   UINT16               state
)
{
   SINT16        status;

   /* Mode validity check */
   if ( state != 0 && state != 1 )
   {
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "Invalid state %d", state ));
      return HAPIFAILURE;
   }

   /* Direction validity check */   
   if ( direction != HAPI_RM_DIRECTION_UNSPECIFIED                          && 
        direction != HAPI_RM_DIRECTION_INGRESS                              &&
        direction != HAPI_RM_DIRECTION_EGRESS                               &&
        direction != (HAPI_RM_DIRECTION_INGRESS | HAPI_RM_DIRECTION_EGRESS)
      )
   {
      VRG_LOG_DBG((VRG_LOG_MOD_HDSP, "Invalid direction %d", direction ));
      return HAPIFAILURE;
   }

   status = hdspSendCmd( ((hdspHalGetDspIndex(vhdHandle) << 8) | HAPIRESMAN),
                         (HAPI_RM_VHD_ENABLE_CMD | HDSP_SYNCCMD_ERR_IGN),
                         HSCMDDATA,
                         vhdHandle,
                         (direction << HAPI_RM_DIRECTION_SHIFT) | state );

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "ERROR setting processing state for vhd 0x%x", vhdHandle ));
   }
   else
   {
      VRG_LOG_DBG(( VRG_LOG_MOD_HDSP, "VHD 0x%x: Direction = %d, State = %d", vhdHandle, direction, state));     
   }
   
   /* Needed to flush switchboard connections */
   hdspSendCmdAsync( ((hdspHalGetDspIndex(vhdHandle) << 8) | HAPIRESMAN),
                      HAPI_SWB_CALL_END_CMD,
                      HSCMDDATA,
                      vhdHandle,
                      0 );

   return ( status );
}

#ifdef BRCM_VOICE_DPR_ENABLED

/*****************************************************************************
*  FUNCTION:   ResetDprCounters
*
*  PURPOSE:    reset DSP profiler counter
*
*  PARAMETERS: nothing
*
*  RETURNS:    nothing
*
*  NOTE:
*
*****************************************************************************/
void hdspRmResetDprCounters( UINT16 vhd )
{
   SINT16            status;

   VRG_LOG_DBG(( VRG_LOG_MOD_HDSP, "Reset DSP profiler counter" ));

   status = hdspSendCmd((hdspHalGetDspIndex(vhd) << 8) | HAPIRESMAN,
                         HAPI_DPR_RESET_STATS_CMD,
                         HSCMDDATA,
                         0, 0);

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "ERROR reset DSP profiler"));
   }
}

/*****************************************************************************
*  FUNCTION:   hdspRmStartDprProfiler
*
*  PURPOSE:    start DSP profiler
*
*  PARAMETERS: start - 1 start / 0 stop
*
*  RETURNS:    nothing
*
*  NOTE:
*
*****************************************************************************/
void hdspRmStartDprProfiler( UINT16 enable)
{
   SINT16            status;

   VRG_LOG_DBG(( VRG_LOG_MOD_HDSP, "%s DSP profiler", enable?"Starting":"Stop" ));

   status = hdspSendCmd( HAPIRESMAN,
                         HAPI_DPR_ENABLE_CMD,
                         HSCMDDATA,
                         enable,
                         0);

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "ERROR starting DSP profiler"));
   }
}

/*****************************************************************************
*  FUNCTION:   hdspRmGetDprRegs
*
*  PURPOSE:    get DSP profiler configuration registers
*
*  PARAMETERS: regs - pointer to the appropriate HAPI_DPR_REG structure array
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*
*****************************************************************************/
SINT16 hdspRmGetDprRegs( UINT16 vhd, HAPI_DPR_REGS *regs)
{
   HAPI_DPR_REGS     dprRegs;
   SINT16            status;

   status = hdspSendCmdData( (hdspHalGetDspIndex(vhd) << 8) | HAPIRESMAN,
                             HAPI_DPR_GETREGS_CMD,
                             HSCMDRESP,
                             sizeof(HAPI_DPR_REGS),
                             &dprRegs );
   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "failed getting profiler registers" ));
      return status;
   }

   *regs = dprRegs;
   return status;
}

/*****************************************************************************
*  FUNCTION:   hdspRmGetDprStats
*
*  PURPOSE:    get DSP profiler statistics results
*
*  PARAMETERS: stats - pointer to the appropriate HAPI_DPR_STATS structure
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*
*****************************************************************************/
SINT16 hdspRmGetDprStats( UINT16 vhd, HAPI_DPR_STATS *stats)
{
   SINT16            status;

   status = hdspSendCmdData( (hdspHalGetDspIndex(vhd) << 8) | HAPIRESMAN,
                             HAPI_DPR_GETSTATS_CMD,
                             HSCMDEXTDATA,
                             sizeof(HAPI_DPR_STATS)*HAPI_DPR_MAX_N_COUNTERS,
                             stats );
   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "failed getting dsp profiler stats" ));
   }

   return status;
}

/*****************************************************************************
*  FUNCTION:   hdspRmSetDprRegs
*
*  PURPOSE:    program DSP profiler configuration registers
*
*  PARAMETERS: cnx - pointer to the appropriate connection structure
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*
*****************************************************************************/
SINT16 hdspRmSetDprRegs( UINT16 vhd, HAPI_DPR_REG *regs, UINT16 size )
{
   SINT16       status;

   /* Set DPR registers */
   status = hdspSendCmdDataAsync( (hdspHalGetDspIndex(vhd) << 8) | HAPIRESMAN,
                             HAPI_DPR_SETREGS_CMD,
                             HSCMDEXTDATA,
                             size,
                             (void *)regs);
   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_HDSP, "failed setting dsp profiler registers for vhd 0x%x", vhd ));
   }

   return status;
}
#endif /* BRCM_VOICE_DPR_ENABLED */
