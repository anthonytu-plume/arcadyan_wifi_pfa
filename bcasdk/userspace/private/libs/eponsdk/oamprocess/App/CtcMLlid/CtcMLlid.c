/*
* <:copyright-BRCM:2012:proprietary:epon
* 
*    Copyright (c) 2012 Broadcom 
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

////////////////////////////////////////////////////////////////////////////////
/// \file CtcMLlid.c
/// \brief China Telecom extended Multi-Llid module
/// \author Shaobin Wang
/// \date February 1, 2010
///
////////////////////////////////////////////////////////////////////////////////

#include <string.h>
#include "Teknovus.h"
#include "CtcMLlid.h"
#include "OntConfigDb.h"
#include "PonManager.h"
#include "CtcOnuOam.h"
#include "CtcClassification.h"
#include "CtcEthControl.h"
#include "Stream.h"

CtcLlidQueueCfgLocal BULK ctcLlidQueueCfgRec[CtcMLlidSupport];
CtcLlidQueueCfgMap BULK ctcLlidQueueCfgReMap[CtcMLlidSupport];

////////////////////////////////////////////////////////////////////////////////
/// \brief  Create the queue configuration for Single-LLID mode
///
/// \param  None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CtcSLlidQueueCfgCreate(void)
{
}

////////////////////////////////////////////////////////////////////////////////
/// \brief  Create the new queue configuration according to the old queue
///         configuration infomation for upstream queue
///
/// \param  linkCount   The new number of multi LLID
/// \param  buf         Pointer to the configuration
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CtcMLlidQueueCfgCreate(U8 linkCount)
{
}

////////////////////////////////////////////////////////////////////////////////
/// LinkQueuePriRemap:  rearrang the CTC queue ID by priority (high to low)
///
/// This function rearrang the CTC queue ID by the bubble sort.
/// For the priority of the CTC queue is high if the CTC queue ID
/// is large number. So we need to sort first before we allocate the queue.
///
/// Parameters:
/// \param
///             llid         The llid to reconfiguration
///             QueueCfg     CTC queue configuration
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void LinkQueuePriRemap(LinkIndex link, const CtcLlidQueueCfg BULK *queueCfg)
{
    U8 FAST i;
    U8 FAST j;
    BOOL FAST exchange;

    memset((U8 *)&ctcLlidQueueCfgReMap[link], 0, sizeof(CtcLlidQueueCfgMap));

    // copy the queue config to the remap memory
    ctcLlidQueueCfgReMap[link].queues = queueCfg->queues;
    for (i = 0; i < queueCfg->queues; i++)
    {
        ctcLlidQueueCfgReMap[link].qCfg[i].queueID = queueCfg->qCfg[i].queueID;
        ctcLlidQueueCfgReMap[link].qCfg[i].wrrOfQueue = queueCfg->qCfg[i].wrrOfQueue;
    }

    // bubble sort the CTC queue
    exchange = TRUE;
    i = 0;
    while ((i < (ctcLlidQueueCfgReMap[link].queues - 1)) && exchange)
    {
        exchange = FALSE;
        for (j = ctcLlidQueueCfgReMap[link].queues - 1; j > i; j--)
        {
            if (ctcLlidQueueCfgReMap[link].qCfg[j].queueID >
                ctcLlidQueueCfgReMap[link].qCfg[j - 1].queueID)
            {
                U16 FAST tmp;
                exchange = TRUE;
                // exchange QId
                tmp = ctcLlidQueueCfgReMap[link].qCfg[j].queueID;
                ctcLlidQueueCfgReMap[link].qCfg[j].queueID =
                    ctcLlidQueueCfgReMap[link].qCfg[j - 1].queueID;
                ctcLlidQueueCfgReMap[link].qCfg[j - 1].queueID = tmp;

                //exchange WRR
                tmp = ctcLlidQueueCfgReMap[link].qCfg[j].wrrOfQueue;
                ctcLlidQueueCfgReMap[link].qCfg[j].wrrOfQueue =
                    ctcLlidQueueCfgReMap[link].qCfg[j - 1].wrrOfQueue;
                ctcLlidQueueCfgReMap[link].qCfg[j - 1].wrrOfQueue = tmp;
            }
        }
        i++;
    }
} // LinkQueuePriRemap

////////////////////////////////////////////////////////////////////////////////
/// BaseLinkCfgSet:  Set the base link cfg info for CTC
///
///
/// Parameters:
/// \param  None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void BaseLinkCfgSet(void)
{
    // create the base link CtcLlidQueueCfg
    ctcLlidQueueCfgRec[0].queues = 1;             // One queue
    ctcLlidQueueCfgRec[0].qCfg[0].queueID = 0;    // Ctc QId = 0
    ctcLlidQueueCfgRec[0].qCfg[0].wrrOfQueue = 0; // Ctc QWrr = 0

    //queue mapping
    LinkQueuePriRemap(0, (const CtcLlidQueueCfg BULK *)&ctcLlidQueueCfgRec[0]);
} // BaseLinkCfgSet

////////////////////////////////////////////////////////////////////////////////
/// CtcMLlidSetReportMode:   Adjust the report mode for CTC multi LLID mode
///
// Parameters:
/// \param  linkNum  The number of LLIDs
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void CtcMLlidSetReportMode(U8 linkNum)
{
    if (linkNum <= 3)
    {
        PonMgrSetReporting(RptModeMultiPri8, FALSE);
    }
    else if (linkNum <= 6)
    {
        PonMgrSetReporting(RptModeMultiPri4, FALSE);
    }
    else
    {
        PonMgrSetReporting(RptModeMultiPri3, FALSE);
    }
} // CtcMLlidSetReportMode

////////////////////////////////////////////////////////////////////////////////
/// ChangeCtcLlidMode:  Change ONU Ctc LLID mode and enable the LLIDs
///
///
/// Parameters:
/// \param  num     The number of LLIDs
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void ChangeCtcLlidMode(U8 linkNum)
{
    memset((U8 *)ctcLlidQueueCfgRec, 0, sizeof(ctcLlidQueueCfgRec));
    memset((U8 *)ctcLlidQueueCfgReMap, 0, sizeof(ctcLlidQueueCfgReMap));

    CtcMLlidSetReportMode(linkNum);
    //upstream
    if (linkNum == 0)
    {
        CtcSLlidQueueCfgCreate();
    }
    else
    {
        BaseLinkCfgSet();
        CtcInitQueueSizes();
        CtcMLlidQueueCfgCreate(linkNum);
    }

    CtcClassificationClrAllRules();
} // ChangeCtcLlidMode

////////////////////////////////////////////////////////////////////////////////
/// ChangeCtcLlidNum:  Change the number of CTC LLIDs in multi mode
///
///
/// Parameters:
/// \param  newLinkNum     The number of LLIDs
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
static void ChangeCtcLlidNum(U8 newLinkNum)
{
    U8 FAST link;
    LinkIndex FAST oldLinkNum;

    oldLinkNum = OntCfgDbGetNumUserLinks();
    if (newLinkNum < oldLinkNum)
    {
        for (link = newLinkNum; link < oldLinkNum; link++)
        {
            CtcClassificationLinkRuleClr(link);
            CtcMLlidInitLink(link);
        }
    }

    CtcMLlidSetReportMode(newLinkNum);
    //make upstream queue configuration
    CtcMLlidQueueCfgCreate(newLinkNum);
} // ChangeCtcLlidNum

////////////////////////////////////////////////////////////////////////////////
/// CtcMLlidInit:  Initialize the contol variables of Ctc M-LLID module
///
///
/// Parameters:
/// \param  None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcMLlidInit(void)
{
    ctcLlidMode = CtcLlidModeNone;
    memset(ctcLlidQueueCfgRec, 0, sizeof(ctcLlidQueueCfgRec));
    memset(ctcLlidQueueCfgReMap, 0, sizeof(ctcLlidQueueCfgReMap));

    BaseLinkCfgSet();
} // CtcMLlidInit

////////////////////////////////////////////////////////////////////////////////
/// CtcMLlidInitLink:  Initialize the configuration variables for the link
///
///
/// Parameters:
/// \param  link        the link to init
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcMLlidInitLink(LinkIndex link)
{
    memset((U8 *)&ctcLlidQueueCfgRec[link], 0, sizeof(CtcLlidQueueCfgLocal));
    memset((U8 *)&ctcLlidQueueCfgReMap[link], 0, sizeof(CtcLlidQueueCfgMap));
} // CtcMLlidInitLink

////////////////////////////////////////////////////////////////////////////////
/// CtcMLlidAdminControl - Act for the CTC MultiLlidAdminControl
///
/// This function performs the bi-transition between CTC single-Llid
/// and CTC multi-Llid
///
/// Parameters:
/// \param numOfLlid Number of LLIDs to set
///
/// \return
/// TRUE successful, or FALSE
////////////////////////////////////////////////////////////////////////////////
//extern
BOOL CtcMLlidAdminControl(U8 numLlid)
{
    if (numLlid > CtcMLlidSupport)
    {
        return FALSE;
    }

    if (numLlid == 0) // Single LLID mode
    {
        if (ctcLlidMode != CtcLlidModeSllid) // Change from M-LLID mode
        {
            ChangeCtcLlidMode(numLlid);
        }
        ctcLlidMode = CtcLlidModeSllid;
    }
    else // Multi LLID mode
    {
        if (ctcLlidMode != CtcLlidModeMllid) // Change from single LLID mode
        {
            ChangeCtcLlidMode(numLlid);
        }
        else // change the num of LLIDs in MLLID mode
        {
            if ((numLlid != OntCfgDbGetNumUserLinks()))
            {
                ChangeCtcLlidNum(numLlid);
                // adjust all the remaining rules
                CtcClassificationAdjust();
            }
        }
        ctcLlidMode = CtcLlidModeMllid;
    }
    return TRUE;
} // CtcMLlidAdminControl

// End of File CtcMLlid.c
