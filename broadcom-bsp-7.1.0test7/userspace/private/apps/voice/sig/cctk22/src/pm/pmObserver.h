/**********************************************************************************
** <:copyright-BRCM:2009:proprietary:sip
** 
**    Copyright (c) 2009 Broadcom 
**    All Rights Reserved
** 
**  This program is the proprietary software of Broadcom and/or its
**  licensors, and may only be used, duplicated, modified or distributed pursuant
**  to the terms and conditions of a separate, written license agreement executed
**  between you and Broadcom (an "Authorized License").  Except as set forth in
**  an Authorized License, Broadcom grants no license (express or implied), right
**  to use, or waiver of any kind with respect to the Software, and Broadcom
**  expressly reserves all rights in and to the Software and all intellectual
**  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
**  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
**  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
** 
**  Except as expressly set forth in the Authorized License,
** 
**  1. This program, including its structure, sequence and organization,
**     constitutes the valuable trade secrets of Broadcom, and you shall use
**     all reasonable efforts to protect the confidentiality thereof, and to
**     use this information only in connection with your use of Broadcom
**     integrated circuit products.
** 
**  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
**     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
**     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
**     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
**     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
**     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
**     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
**     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
**     PERFORMANCE OF THE SOFTWARE.
** 
**  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
**     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
**     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
**     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
**     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
**     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
**     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
**     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
**     LIMITED REMEDY.
** :>
***********************************************************************************/

/***********************************************************************************
**
**    Description:
**
**      This file defines the Payload Modifier Observer main.
**
***********************************************************************************/
#ifndef __PM_OBSERVER__H__INCLUDED__
#define __PM_OBSERVER__H__INCLUDED__


/* ---- Include Files ----------------------------------------------------------- */
#include <cctkInc.h>


/* ---- Constants and Types ----------------------------------------------------- */

/* ---- Class Definition -------------------------------------------------------- */

/*
** This class defines the Call Engine main.
*/
class PmObserver : public MXD_GNS::ISceSipPacketObserver
{
   public:

      PmObserver();
      ~PmObserver();

      BOS_UINT32 lastChance( BOS_UINT8 **pNewData,
                             CCTKIPPORT *destInfo,
                             const BOS_UINT8 *pData,
                             BOS_UINT32 uSize );

   protected:

      /* ---- ISceSipPacketObserver
      */
      void    EvSendingRequest(
                 IN MXD_GNS::ISceBasicExtensionControl* pComponent,
                 INOUT MXD_GNS::CSipPacket& rPacketOut );

      void    EvSendingResponse(
                 IN MXD_GNS::ISceBasicExtensionControl* pComponent,
                 INOUT MXD_GNS::CSipPacket& rPacketOut );

      void    EvReceivedRequest(
                 IN MXD_GNS::ISceBasicExtensionControl* pComponent,
                 IN const MXD_GNS::CSipPacket& rPacketIn );

      void    EvReceivedResponse(
                 IN MXD_GNS::ISceBasicExtensionControl* pComponent,
                 IN const MXD_GNS::CSipPacket& rPacketIn );

   private:

      static  const BOS_UINT8 *puPktBuffer;

      void    insertGenHdr( BOS_UINT32 uGuid, MXD_GNS::CSipPacket &rPkt );
      void    insertFeatHdr( BOS_UINT32 uGuid, MXD_GNS::CSipPacket &rPkt );
      void    updatePktIms( BOS_UINT32 uGuid, MXD_GNS::CSipPacket &rPkt );
      void    updatePktProperty( BOS_UINT32 uGuid, MXD_GNS::CSipPacket &rPkt );
      void    insertFeatBody( BOS_UINT32 uGuid, MXD_GNS::CSipPacket &rPkt );
};

/* ---- Variable Externs -------------------------------------------------------- */
extern PmObserver *gpPmObserver;


/* ---- Inline Functions -------------------------------------------------------- */


#endif /* __PM_OBSERVER__H__INCLUDED__ */
