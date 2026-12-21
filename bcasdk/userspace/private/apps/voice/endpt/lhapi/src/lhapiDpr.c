/***************************************************************************
*    <:copyright-BRCM:2022:proprietary:voice
*    
*       Copyright (c) 2022 Broadcom 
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
*    Filename: lhapiIcp.c
*
****************************************************************************
*    Description:
*
*     Implements hausware idle CPU profiler interface.
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <lhapi.h>

#ifdef BRCM_VOICE_DPR_ENABLED

#include <inttypes.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/perf_event.h>

/* ---- Public Variables ------------------------------------------------- */
extern int profiler_fd;
extern int profiler_enabled;
/* ---- Private Constants and Types -------------------------------------- */

/* for linux perf counter, the API return arbitrary data stream which
 * every 3 uint64 in a group as full set of parameter, this can be
 * change depends on the API option setting */
struct perf_event_count {
    union {
        struct {
            uint64_t    val;
            uint64_t    enable;
            uint64_t    run;
        };
        uint64_t    values[3];
    };
};
#endif /* BRCM_VOICE_DPR_ENABLED */
/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */
/* ---- Functions -------------------------------------------------------- */

void lhapiDprStatsInit( void )
{
}

void lhapiDprStatsGet( STATS_SET *statsp )
{
#ifdef BRCM_VOICE_DPR_ENABLED
    if( profiler_fd>0 && profiler_enabled != 0 )
    {
        struct perf_event_count count;

        if( read(profiler_fd, (void *)&count, sizeof(count)) < sizeof(count) )
        {
            printf("read cycle counter error!\n");
            statsp->cycles = 0;
        }
        else
        {
            statsp->cycles = (HAPI_UINT32) count.val & 0xFFFFFFFF;
        }
    }
#endif  /* BRCM_VOICE_DPR_ENABLED */
}

void lhapiDprStatsDiff( STATS_SET *seta, STATS_SET *setb )
{
#ifdef BRCM_VOICE_DPR_ENABLED
    if( setb->cycles >= seta->cycles )
    {
        setb->cycles = setb->cycles - seta->cycles;
    }
    else
    {
        setb->cycles = 0xFFFFFFFF - seta->cycles + setb->cycles + 1;
    }

    return;
#endif  /* BRCM_VOICE_DPR_ENABLED */
}

void lhapiDprStatsPause( void )
{
}

void lhapiDprStatsUnpause( void )
{
}

void lhapiDprStatsSetPrescaler( HAPI_UINT16 prescale )
{
}

int  lhapiDprExclusiveExecStart( void )
{
   return( 0 );
}

void lhapiDprExclusiveExecEnd( int dummy )
{
}

