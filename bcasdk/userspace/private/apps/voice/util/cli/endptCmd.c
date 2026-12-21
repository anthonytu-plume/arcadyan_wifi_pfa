/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:voice
* 
*    Copyright (c) 2000 Broadcom 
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

/* Standard Include */
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/* CMS Include */
#include <dal_voice.h>
#include <cmslock.h>
#endif /* defined BRCM_CMS_BUILD || defined(BRCM_BDK_BUILD) */

/* Userspace Endpoint API */
#include <endpoint_api.h>

/* Voice App Includes */
#include <voiceLog.h>

#define STRTOK_R_MACRO( retVal, arg1, arg2, arg3 ) \
{                                                  \
   retVal = strtok_r( arg1, arg2, arg3 );          \
   if ( retVal == NULL )                           \
   {                                               \
      printf("Wrong number of arguments \n");      \
      return( -1 );                                \
   }                                               \
}

#define MAX_EPTCMD_STRING_LEN       20
typedef struct EPTCMDTABLE
{
   EPCONSOLECMD   eptCmd;
   char*          eptCmdString;
   char*          eptCmdHelpString;
   int            nrArguments; /* exludes the line number */
} EPTCMDTABLE;

static EPTCMDTABLE endpointCommandTable[] =
{
   {EPCMD_PRINT_VHDS,            "vhd_info",          "vhd_info   <line> ..................................display info for all VHDs", 0},
   {EPCMD_VHD_STATS,             "vhd_stats",         "vhd_stats  <line> <handle(dec)>.....................display VHD stats", 1},
   {EPCMD_VHD_JBREGS,            "vhd_jbregs",        "vhd_jbregs <line> <handle(dec)> ....................display cnx VHD JB parms", 1},
   {EPCMD_RTP_STATS,             "rtp_stats",         "rtp_stats  <line> <cnxId> <reset:0|1>...............display rtp stats", 2},
   {EPCMD_FAXR_STATS,            "faxr_stats",        "faxr_stats <line> <handle(dec)> ....................display fax relay stats", 1},
   {EPCMD_IPC_STATS,             "ipc_stats",         "ipc_stats <handle(dec)> <mode:0|1>..................display IPC stats", 2},
   {EPCMD_DSP_BUFFERS,           "buf",               "buf <line> .........................................display DSP buffer pool stats", 0},
   {EPCMD_DSP_GETCNT,            "getcnt",            "getcnt <line>.......................................display DSP debug counters", 0},
   {EPCMD_DSP_FORCEASSERT,       "fassert",           "fassert <line>......................................force DSP assert (DSP crasj)", 0},
   {EPCMD_DSP_CHECKASSERT,       "checkassert",       "checkassert <line>..................................check DSP assert stack pointer", 0},
   {EPCMD_DSP_GETREGS,           "getregs",           "getregs <line>......................................get a snapshot of DSP registers", 0},
   {EPCMD_DSP_READDMEM,          "readmem",           "readmem <line> <addr(dec)> <len>....................read internal DSP data memory", 2},
   {EPCMD_PRINT_DSP_CAPABILITIES,"caps",              "caps <line>.........................................display DSP capabilities", 0},
   {EPCMD_DSP_STACK_SHOW,        "stackshow",         "stackshow <line>....................................display DSP stack usage stats.", 0},
   {EPCMD_HAPINET_CONFIG_SETREG, "configreg",         "configreg <line> <VHD num (dec)> <elem> <value>.....set cfg registers of the NET Srv", 3},
   {EPCMD_DSP_ICP_CALIBRATE,     "icpcalibrate",      "icpcalibrate <line>.................................calibrate DSP idle profiler", 0},
   {EPCMD_DSP_ICP_START,         "icpstart",          "icpstart <line> <verbose 0|1> <stat interval>.......start DSP idle profiler", 2},
   {EPCMD_DSP_ICP_STOP,          "icpstop",           "icpstop <line>......................................stop DSP idle profiler", 0},
   {EPCMD_HEC_BURST_ENABLE,      "hec_burstenable",   "hec_burstenable <line>..............................ECAN debugging: enable burst", 0},
   {EPCMD_HEC_NOISE_ENABLE,      "hec_noiseenable",   "hec_noiseenable <line>..............................ECAN debugging: enable noise", 0},
   {EPCMD_HEC_DEFAULT,           "hec_default",       "hec_default <line>..................................ECAN debugging: set default", 0},
   {EPCMD_HEC_GET_STATE,         "hec_getstate",      "hec_getstate <line>.................................ECAN debugging: get ECAN state", 0},
   {EPCMD_HEC_DBG_SET,           "hec_dbg",           "hec_dbg <line> <eventmask>..........................ECAN debugging: set the event mask (0xffff enables all)", 1},
   {EPCMD_HEC_RESET,             "hec_reset",         "hec_reset <line> <reset_type>.......................ECAN debugging: reset ECAN state where type is one of:\n"
                                                      "    0 - resets everything to powerup state\n"
                                                      "    1 - state cleared, cancellers cleared\n"
                                                      "    2 - state cleared, cancellers intact\n"
                                                      "    3 - history cleared", 1},
   {EPCMD_HEC_RESET_COEF,        "hec_reset_coef",    "hec_reset_coef <line> <reset_type>..................ECAN debugging: reset ECAN coefficients where type is one of:\n"
                                                      "    0 - reset foreground and background coefficients\n"
                                                      "    1 - reset foreground coefficients\n"
                                                      "    2 - reset background coefficients", 1},
   {EPCMD_CASEVT_GENERATE,       "casevtgen",         "casevtgen <line> <CAS event>........................generate CAS event", 1},
   {EPCMD_TONEEVT_GENERATE,      "toneevtgen",        "toneevtgen <line> <tone on/off> <tone ID>...........generate tone event", 2},
   {EPCMD_INDTMF_GENERATE,       "ingressDTMF",       "ingressDTMF <line> <digit>..........................generate ingress DTMF", 1},
   {EPCMD_EGRESSGAIN_SET,        "setgain_egress",    "setgain_egress <line> <gaindB>......................set egress gain (dB)", 1},
   {EPCMD_INGRESSGAIN_SET,       "setgain_ingress",   "setgain_ingress <line> <gaindB>.....................set ingress gain (dB)", 1},
   {EPCMD_SET_AMR_CONFIG,        "setamrcfg",         "setamrcfg <line> <cnxId> <ptime> <red> <modeset>\n  <mode change neighbor> <mode change period>.......set amr parameters for a connection", 6},
#ifdef BRCM_VOICE_G168_SUPPORT
   {EPCMD_G168_TEST,             "g168",              "g168 <line1> <test #> <hybrid #> <ERL>..............start a G.168 test with the given parameters, where hybrid is:\n"
                                                      "   0   - actual hybrid on SLIC\n"
                                                      "   1-8 - G.168 hybrid model\n", 3},
#endif
   {EPCMD_CONNECTSB,             "sbconnect",         "sbconnect <line1> <line2>...........................switchboard connect line1 to line2", 1},
   {EPCMD_SET_ECAN_STATE,        "setecan",           "setecan <line> <1 - on/ 0 -off>.....................set new ecan state", 1},
   {EPCMD_PBDT_START,            "pbdtstart",         "pbdtstart <line>....................................start Analog Loopback", 0},
   {EPCMD_PBDT_STOP,             "pbdtstop",          "pbdtstop <line>.....................................stop Analog Loopback", 0},
   {EPCMD_PBDT_POWER,            "pbdtpower",         "pbdtpower <line>....................................sample tone power level", 0},
   {EPCMD_LINE_TEST,             "linetest",          "linetest <line> <test_id>...........................start line diagnostic where test id is one of:\n"
                                                      "    0 - foreign/hazardous voltage test\n"
                                                      "    1 - resistive fault test\n"
                                                      "    2 - phone offhook test\n"
                                                      "    3 - ringer equivalence (REN) test\n"
                                                      "    4 - self tests", 1},
   {EPCMD_READ_HOOK_STATE,       "readhookstate",     "readhookstate <line>................................reads hook state", 0},
   {EPCMD_SET_SLIC_STATE,        "setslicstate",      "setslicstate <line>....<mode>.........................set SLIC state", 1},
   {EPCMD_PROVTABLE_SHOW,        "provtable",         "provtable ..........................................print dynamic provisioning table", -1},
   {EPCMD_RESET_PROVTABLE,       "resetProvTable",    "resetProvTable .....................................reset dynamic provisioning table to defaults",-1},
   {EPCMD_HOSTASSERT,            "hostassert",        "hostassert .........................................forces a host TP assert", -1},
   {EPCMD_ISTW_STATE,            "istwstate",         "istwstate ..........................................print the idle state watchdog status", -1},
   {EPCMD_PCM4TEST,              "pcm4test",          "pcm4test  <line0> <line1> <mode> ...................mode: 0 OFF; 1 ON", 2},
   {EPCMD_PRINT_CNX_STATS,       "printcnxstats",     "printcnxstats <enable> .............................enable: 0 OFF; 1 ON", 0},
#ifdef BRCM_VOICE_DPR_ENABLED
   {EPCMD_HTSK_PROF,             "dsp_profiler",      "dsp_profiler <line> <period> <gw/conf vhd> .........Start HTSK profiling.", 2},
   {EPCMD_GET_DPR_REGS,          "dpr_getreg",        "dpr_getreg  <line> .................................get DSP profiler registers.", 0 },
   {EPCMD_GET_DPR_STATS,         "dpr_stat",          "dpr_stat <line> ....................................get DSP profiler stats.", 0 },
#endif /*BRCM_VOICE_DPR_ENABLED */
   {EPCMD_SET_EVS_CONFIG,        "setevscfg",         "setevscfg <line> <cnxId> <ptime> <mode> <vbr>.......set evs parameters for a connection", 4},
   {EPCMD_MAX,                   "",                  "", -1}
};

void endptcmd_help()
{
   EPTCMDTABLE*   pEptCmdTable = endpointCommandTable;

   printf("syntax(CLI) : voice eptcmd endpointCmd lineId [param1] [param2]\n");
   printf(" \n");
   printf("Available endpoint commands:\n");

   while ( pEptCmdTable->eptCmd != EPCMD_MAX )
   {
      printf(" %s\n", pEptCmdTable->eptCmdHelpString);
      pEptCmdTable++;
   }
}

int endptcmd( char * cmdLine )
{
   ENDPT_STATE    endptState;
   char           endptCmd[MAX_EPTCMD_STRING_LEN];
   EPCMD_PARMS    consoleCmdParams;
   EPTCMDTABLE*   pEptCmdTable = endpointCommandTable;
   int executeCommand = 0;
   int i;
   char buffer[256];
   char *pToken = NULL, *pLast = NULL;
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   int fxsEpts = 0;
   int fxoEpts = 0;
#endif

   memset( &consoleCmdParams, 0, sizeof(consoleCmdParams) );

   snprintf( buffer, sizeof(buffer), "%s", cmdLine );

   STRTOK_R_MACRO( pToken, buffer, " ", &pLast );

   snprintf( endptCmd, sizeof(endptCmd), "%s", pToken );

   if ( strncmp(endptCmd, "help", sizeof(endptCmd)) == 0 )
   {
      endptcmd_help();
      return( -1 );
   }

   while ( (strncmp(pEptCmdTable->eptCmdString, endptCmd, sizeof(endptCmd)) != 0) && (pEptCmdTable->eptCmd < EPCMD_MAX) )
   {
      pEptCmdTable++;
   }

   if ( pEptCmdTable->eptCmd >= EPCMD_MAX )
   {
      /* eptcmd name not matched */
      VOICE_LOGERROR(("Invalid endptcmd name"));
      return( -1 );
   }

   if ( pLast == NULL || *pLast == '\0')
   {
      VOICE_LOGERROR(("Missing line number"));
      return( -1 );
   }

   if ( pEptCmdTable->nrArguments >= 0) 
   {
      STRTOK_R_MACRO( pToken, NULL, " ", &pLast );
   }

   endptState.lineId = atoi(pToken);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#ifdef DMP_VOICE_SERVICE_2
   voiceCmsAcquireLock();
#endif   

   dalVoice_GetNumPhysFxsEndpt(&fxsEpts);

   dalVoice_GetNumPhysFxoEndpt(&fxoEpts);

#ifdef DMP_VOICE_SERVICE_2
   voiceCmsReleaseLock();
#endif 

   if ( endptState.lineId >= (fxsEpts + fxoEpts) &&
        pEptCmdTable->nrArguments > 0)
   {
      VOICE_LOGERROR(("Line id %d out of bounds (larger than %d), %d, %d\n", 
                      endptState.lineId, (fxsEpts + fxoEpts - 1), fxsEpts, fxoEpts ));
      return( -1 );
   }
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

   if ( strncmp(pEptCmdTable->eptCmdString, endptCmd, sizeof(endptCmd)) == 0 )
   {
      for ( i = 0; i < pEptCmdTable->nrArguments; i++)
      {
         if ( pLast == NULL || *pLast == '\0')
         {
            VOICE_LOGERROR(("Invalid number of arguments"));
            endptcmd_help();
            return( -1 );
         }

         long int lCmdParam = 0;

         STRTOK_R_MACRO( pToken, NULL, " ", &pLast );
         char hexcheck[3];
         hexcheck[0] = *(pToken + 0);
         hexcheck[1] = tolower(*(pToken + 1));
         hexcheck[2] = '\0';
         if(strcmp("0x",hexcheck)== 0)
         {
            /* Convert base 16, hex */
            lCmdParam = strtol(pToken, (char **)NULL, 16);
         }
         else
         {
            /* Convert base 10 */
            lCmdParam = strtol(pToken, (char **)NULL, 10);
         }
         if ( lCmdParam == LONG_MIN || lCmdParam == LONG_MAX )
         {
            VOICE_LOGERROR(( "Overflow during number conversion for string %s \n", pToken ));
            return( -1 );
         }
         consoleCmdParams.arg[i] = (unsigned int) lCmdParam;
      }
      executeCommand = 1;
   }

   VOICE_LOGINFO(("Sending endpt console command: %s %d",endptCmd,endptState.lineId));
   for( i = 0; i<pEptCmdTable->nrArguments; i++)
   {
      VOICE_LOGINFO((" %u",consoleCmdParams.arg[i]));
   }

   VOICE_LOGINFO(("\n"));

   if ( executeCommand == 1 )
   {
      vrgEndptConsoleCmd( &endptState, pEptCmdTable->eptCmd, &consoleCmdParams );
   }
   else
   {
      VOICE_LOGERROR(("Endpoint command not executed"));
   }

   return( 0 );
}
