/***********************************************************************
 *
 *  Copyright (c) 2025  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#include "bcmWrapper.h"
#include "genutil_bcmstdlib_s.h"


#define GWSTATE_MEMCPY_S(a,b)    (void)memcpy_s((a), sizeof((a)), (b), sizeof((b)))


void gwstate_convert_v1_32_to_v2(GWStateData_v1_32 *source, uGWStateData *target)
{
    GWStateData_v2 *dataV2 = &(target->v2);

    GWSTATE_MEMCPY_S(dataV2->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(dataV2->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(dataV2->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    dataV2->contactedState = source->contactedState;
    dataV2->dlFaultStatus  = source->dlFaultStatus;
    dataV2->retryCount     = source->retryCount;
    dataV2->startDLTime    = source->startDLTime;
    dataV2->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(dataV2->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(dataV2->informEvList, source->informEvList);

    dataV2->informEvCount  = source->informEvCount;
    dataV2->dataModel    = source->dataModel;
    dataV2->cwmpVersion  = source->cwmpVersion;
    dataV2->doSendAutonTransferComplete = source->doSendAutonTransferComplete;
}

void gwstate_convert_v1_64_to_v2(GWStateData_v1_64 *source, uGWStateData *target)
{
    GWStateData_v2 *dataV2 = &(target->v2);

    GWSTATE_MEMCPY_S(dataV2->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(dataV2->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(dataV2->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    dataV2->contactedState = source->contactedState;
    dataV2->dlFaultStatus  = source->dlFaultStatus;
    dataV2->retryCount     = source->retryCount;
    dataV2->startDLTime    = source->startDLTime;
    dataV2->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(dataV2->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(dataV2->informEvList, source->informEvList);

    dataV2->informEvCount  = source->informEvCount;
    dataV2->dataModel    = source->dataModel;
    dataV2->cwmpVersion  = source->cwmpVersion;
    dataV2->doSendAutonTransferComplete = source->doSendAutonTransferComplete;
}

void gwstate_convert_v1p_32_to_v2(GWStateData_v1p_32 *source, uGWStateData *target)
{
    GWStateData_v2 *dataV2 = &(target->v2);

    GWSTATE_MEMCPY_S(dataV2->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(dataV2->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(dataV2->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    dataV2->contactedState = source->contactedState;
    dataV2->dlFaultStatus  = source->dlFaultStatus;
    dataV2->retryCount     = source->retryCount;
    dataV2->startDLTime    = source->startDLTime;
    dataV2->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(dataV2->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(dataV2->informEvList, source->informEvList);

    dataV2->informEvCount  = source->informEvCount;
    dataV2->dataModel    = source->dataModel;
    dataV2->cwmpVersion  = source->cwmpVersion;
    dataV2->doSendAutonTransferComplete = source->doSendAutonTransferComplete;

    dataV2->scheduledInformDelaySeconds = source->scheduledInformDelaySeconds;
    GWSTATE_MEMCPY_S(dataV2->scheduleInformCommandKey, source->scheduleInformCommandKey);
}

void gwstate_convert_v1p_64_to_v2(GWStateData_v1p_64 *source, uGWStateData *target)
{
    GWStateData_v2 *dataV2 = &(target->v2);

    GWSTATE_MEMCPY_S(dataV2->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(dataV2->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(dataV2->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    dataV2->contactedState = source->contactedState;
    dataV2->dlFaultStatus  = source->dlFaultStatus;
    dataV2->retryCount     = source->retryCount;
    dataV2->startDLTime    = source->startDLTime;
    dataV2->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(dataV2->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(dataV2->informEvList, source->informEvList);

    dataV2->informEvCount  = source->informEvCount;
    dataV2->dataModel    = source->dataModel;
    dataV2->cwmpVersion  = source->cwmpVersion;
    dataV2->doSendAutonTransferComplete = source->doSendAutonTransferComplete;

    dataV2->scheduledInformDelaySeconds = source->scheduledInformDelaySeconds;
    GWSTATE_MEMCPY_S(dataV2->scheduleInformCommandKey, source->scheduleInformCommandKey);
}


void gwstate_convert_v2_to_v1_32(GWStateData_v2 *source, GWStateData_v1_32 *target)
{
    GWSTATE_MEMCPY_S(target->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(target->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(target->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    target->contactedState = source->contactedState;
    target->dlFaultStatus  = source->dlFaultStatus;
    target->retryCount     = source->retryCount;
    target->startDLTime    = source->startDLTime;
    target->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(target->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(target->informEvList, source->informEvList);

    target->informEvCount  = source->informEvCount;
    target->dataModel    = source->dataModel;
    target->cwmpVersion  = source->cwmpVersion;
    target->doSendAutonTransferComplete = source->doSendAutonTransferComplete;
}

void gwstate_convert_v2_to_v1_64(GWStateData_v2 *source, GWStateData_v1_64 *target)
{
    GWSTATE_MEMCPY_S(target->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(target->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(target->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    target->contactedState = source->contactedState;
    target->dlFaultStatus  = source->dlFaultStatus;
    target->retryCount     = source->retryCount;
    target->startDLTime    = source->startDLTime;
    target->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(target->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(target->informEvList, source->informEvList);

    target->informEvCount  = source->informEvCount;
    target->dataModel    = source->dataModel;
    target->cwmpVersion  = source->cwmpVersion;
    target->doSendAutonTransferComplete = source->doSendAutonTransferComplete;
}

void gwstate_convert_v2_to_v1p_32(GWStateData_v2 *source, GWStateData_v1p_32 *target)
{
    GWSTATE_MEMCPY_S(target->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(target->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(target->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    target->contactedState = source->contactedState;
    target->dlFaultStatus  = source->dlFaultStatus;
    target->retryCount     = source->retryCount;
    target->startDLTime    = source->startDLTime;
    target->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(target->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(target->informEvList, source->informEvList);

    target->informEvCount  = source->informEvCount;
    target->dataModel    = source->dataModel;
    target->cwmpVersion  = source->cwmpVersion;
    target->doSendAutonTransferComplete = source->doSendAutonTransferComplete;

    target->scheduledInformDelaySeconds = source->scheduledInformDelaySeconds;
    GWSTATE_MEMCPY_S(target->scheduleInformCommandKey, source->scheduleInformCommandKey);
}

void gwstate_convert_v2_to_v1p_64(GWStateData_v2 *source, GWStateData_v1p_64 *target)
{
    GWSTATE_MEMCPY_S(target->rebootCommandKey, source->rebootCommandKey);
    GWSTATE_MEMCPY_S(target->downloadCommandKey, source->downloadCommandKey);
    GWSTATE_MEMCPY_S(target->newParameterKey_OBSOLETE, source->newParameterKey_OBSOLETE);
    
    target->contactedState = source->contactedState;
    target->dlFaultStatus  = source->dlFaultStatus;
    target->retryCount     = source->retryCount;
    target->startDLTime    = source->startDLTime;
    target->endDLTime      = source->endDLTime;

    GWSTATE_MEMCPY_S(target->dlFaultMsg, source->dlFaultMsg);
    GWSTATE_MEMCPY_S(target->informEvList, source->informEvList);

    target->informEvCount  = source->informEvCount;
    target->dataModel    = source->dataModel;
    target->cwmpVersion  = source->cwmpVersion;
    target->doSendAutonTransferComplete = source->doSendAutonTransferComplete;

    target->scheduledInformDelaySeconds = source->scheduledInformDelaySeconds;
    GWSTATE_MEMCPY_S(target->scheduleInformCommandKey, source->scheduleInformCommandKey);
}
