/*
* <:copyright-BRCM:2013:proprietary:epon
* 
*    Copyright (c) 2013 Broadcom 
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
*/

#include <stdio.h>
#include <sys/time.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include "TkOsAlThread.h"
#include "TkOs.h"

////////////////////////////////////////////////////////////////////////////////
/// TkOsGetCurrentTime: get the current system time in milliseconds
///
/// This gets the current system time.  For convenience, this value should be
/// returned in milliseconds, rather than in system ticks.  This value is used
/// to determine the amount of time that has passed since a message was sent,
/// so the system can retry the transmission.
///
/// \return The current system time in milliseconds
////////////////////////////////////////////////////////////////////////////////
U64 TkOsGetCurrentTimeMs(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    // overflow is OK here
    return ((U64)tv.tv_sec * 1000) + (U64)(tv.tv_usec / 1000);
}

TkOsThread TkOsThreadCreate(TkThreadPriority priority,
                            TkThreadBody body, 
                            void *stack,
                            unsigned short stackSize,
                            const unsigned char *threadName,
                            unsigned int p1,
                            unsigned short P2,
                            unsigned short P3,
                            unsigned short P4,
                            unsigned short P5)
{
    TkOsThread threadId;

    (void)stack;
    (void)stackSize;
    (void)threadName;
    (void)priority;

    if (pthread_create(&threadId, NULL, (threadStartRoutine)body, (void *)(uintptr_t)p1) != 0)
    {
        EponSdkPrint("Thread %s create failed!", threadName);
    }
    return threadId;
}

int TkOsThreadWaitExit(TkOsThread threadId)
{
    pthread_join(threadId, NULL);
    return 0;
}

////////////////////////////////////////////////////////////////////////////////
/// TkOsThreadExit:  terminate a thread
///
///
///
/// \param id   thread id. b
////////////////////////////////////////////////////////////////////////////////
void TkOsThreadExit(TkOsThread id)
{
    if (pthread_self() == id)
        pthread_exit(0);
    else
        pthread_kill(id, SIGKILL);
}
