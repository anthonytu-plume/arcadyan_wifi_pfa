/*
    <:copyright-BRCM:2011:proprietary:standard
    
       Copyright (c) 2011 Broadcom 
       All Rights Reserved
    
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

*/
/***************************************************************************
 * File Name  : xtmoamhandler.cpp (impl2)
 *
 * Description: This file contains the implementation for the XTM OAM handler
 *              class.  This class handles sending an ATM OAM F4 or OAM F5
 *              loopback request and waiting for the loopback response.
 *              It also handles responding to a received ATM OAM F4 or OAM F5
 *              loopback request.
 ***************************************************************************/

#include "xtmcfgimpl.h"

#define VCI_OAM_F4_SEGMENT                  3
#define VCI_OAM_F4_END_TO_END               4
#define OAM_TYPE_FUNCTION_BYTE_OFS          0
#define OAM_LB_INDICATION_BYTE_OFS          1
#define OAM_LB_CORRELATION_TAG_BYTE_OFS     2
#define OAM_LB_LOCATION_ID_BYTE_OFS         6
#define OAM_LB_SRC_ID_BYTE_OFS              22
#define OAM_LB_UNUSED_BYTE_OFS              38
#define OAM_LB_CRC_BYTE_OFS                 46
#define OAM_LB_CORRELATION_TAG_LEN          4
#define OAM_LB_LOCATION_ID_LEN              16
#define OAM_LB_SRC_ID_LEN                   16
#define OAM_LB_UNUSED_BYTE_LEN              8
#define OAM_LB_CRC_BYTE_LEN                 2
#define OAM_FAULT_MGMT_AIS                  0x10
#define OAM_FAULT_MGMT_RDI                  0x11
#define OAM_FAULT_MGMT_LB                   0x18
#define OAM_FAULT_MGMT_LB_REQUEST           1
#define OAM_FAULT_MGMT_LB_RESPONSE          0
#define OAM_LB_UNUSED_BYTE_DEFAULT          0x6a
#define OAM_RSP_RECEIVED                    0x80000000


/* Define static members */
XTM_PROCESSOR   *XTM_OAM_HANDLER::m_pXtmProcessor;  /* Pointer to parent XTM_PROCESSOR object */

/***************************************************************************
 * Function Name: XTM_OAM_HANDLER
 * Description  : Constructor for the XTM processor class.
 * Returns      : None.
 ***************************************************************************/
XTM_OAM_HANDLER::XTM_OAM_HANDLER( void )
{
   XtmOsPrintf(XTM_LOG_DBG,"%s Enter",__FUNCTION__);
    m_pfnXtmrtReq = NULL;
    m_ulRegistered = 0;
    XtmOsMemSet(m_PendingOamReqs, 0x00, sizeof(m_PendingOamReqs));
    XtmOsMemSet(m_ulRspTimes, 0x00, sizeof(m_ulRspTimes));
} /* XTM_OAM_HANDLER */


/***************************************************************************
 * Function Name: ~XTM_OAM_HANDLER
 * Description  : Destructor for the XTM processor class.
 * Returns      : None.
 ***************************************************************************/
XTM_OAM_HANDLER::~XTM_OAM_HANDLER( void )
{
   XtmOsPrintf(XTM_LOG_DBG,"%s Enter",__FUNCTION__);
    Uninitialize();
} /* ~XTM_OAM_HANDLER */


/***************************************************************************
 * Function Name: Initialize
 * Description  : Initializes the object.
 * Returns      : XTMSTS_SUCCESS if successful or error status.
 ***************************************************************************/
BCMXTM_STATUS XTM_OAM_HANDLER::Initialize( FN_XTMRT_REQ pfnXtmrtReq, XTM_PROCESSOR *pXtmProcessor )
{
    BCMXTM_STATUS bxStatus = XTMSTS_SUCCESS;
    XTMRT_CELL_HDLR CellHdlr;
    XtmOsPrintf(XTM_LOG_DBG,"%s Enter",__FUNCTION__);
    //Following Initialization is required as XTM_PROCESSOR object is not
    //created by new instead alloc
    m_pfnXtmrtReq = NULL;
    m_ulRegistered = 0;
    XtmOsMemSet(m_PendingOamReqs, 0x00, sizeof(m_PendingOamReqs));
    XtmOsMemSet(m_ulRspTimes, 0x00, sizeof(m_ulRspTimes));
    m_pfnXtmrtReq = pfnXtmrtReq;
    m_pXtmProcessor = pXtmProcessor; /* Parent XTM_PROCESSOR object */

    if( m_ulRegistered == 0)
    {
        /* Register an OAM cell handler with the bcmxtmrt network driver. */
        CellHdlr.ulCellHandlerType = CELL_HDLR_OAM;
        CellHdlr.pfnCellHandler = XTM_OAM_HANDLER::ReceiveOamCb;
        CellHdlr.pContext = this;
        if( (*m_pfnXtmrtReq) (NULL, XTMRT_CMD_REGISTER_CELL_HANDLER,
            &CellHdlr) == 0 )
        {
            m_ulRegistered = 1;
        }
        else
            XtmOsPrintf(XTM_LOG_ERR,"bcmxtmcfg: Error registering OAM handler");
    }
    else
        bxStatus = XTMSTS_STATE_ERROR;

    return( bxStatus );
} /* Initialize */


/***************************************************************************
 * Function Name: Uninitialize
 * Description  : Uninitializes the object.
 * Returns      : XTMSTS_SUCCESS if successful or error status.
 ***************************************************************************/
BCMXTM_STATUS XTM_OAM_HANDLER::Uninitialize( void )
{
   XtmOsPrintf(XTM_LOG_NOT,"%s Enter",__FUNCTION__);
    if( m_ulRegistered )
    {
        XTMRT_CELL_HDLR CellHdlr;

        /* Unregister the OAM cell handler with the bcmxtmrt network driver. */
        CellHdlr.ulCellHandlerType = CELL_HDLR_OAM;
        CellHdlr.pfnCellHandler = XTM_OAM_HANDLER::ReceiveOamCb;
        CellHdlr.pContext = this;
        (*m_pfnXtmrtReq)(NULL, XTMRT_CMD_UNREGISTER_CELL_HANDLER, &CellHdlr);
        m_ulRegistered = 0;
    }

    return( XTMSTS_SUCCESS );
} /* Uninitialize */


/***************************************************************************
 * Function Name: SendCell
 * Description  : Sends an OAM cell.
 * Returns      : XTMSTS_SUCCESS if successful or error status.
 ***************************************************************************/
BCMXTM_STATUS XTM_OAM_HANDLER::SendCell( PXTM_ADDR pConnAddr, PXTM_ADDR pInternalConnAddr,
    PXTM_OAM_CELL_INFO pOamCellInfo, XTM_CONNECTION_TABLE *pConnTable )
{
    BCMXTM_STATUS bxStatus = XTMSTS_PARAMETER_ERROR;
    XTM_CONNECTION *pConn = NULL;
    XTMRT_HANDLE hDev = INVALID_HANDLE;
    PXTM_ADDR pReqAddr = NULL;
#if defined(CONFIG_ARM64)
    UINT32 *pulRspTime = NULL;
#else
    unsigned long *pulRspTime = NULL;
#endif
    UINT32 i;
    UINT8 ucCircuitType = pOamCellInfo->ucCircuitType;
   XtmOsPrintf(XTM_LOG_DBG,"%s Enter",__FUNCTION__);

    /* Validate the OAM parameters and find the bcmxtmrt driver instance to
     * send the OAM cell to.
     */

    if( ((pInternalConnAddr->ulTrafficType & TRAFFIC_TYPE_ATM_MASK) ==
            TRAFFIC_TYPE_ATM) &&
        (ucCircuitType == CTYPE_OAM_F5_SEGMENT ||
         ucCircuitType == CTYPE_OAM_F5_END_TO_END) )
    {
        /* OAM F5 cell to send. Get the bcmxtmrt driver instance handle. */
        if( (pConn = pConnTable->GetForPortId( pInternalConnAddr )) != NULL )
        {
            if( (hDev = pConn->GetHandle()) != INVALID_HANDLE )
                bxStatus = XTMSTS_SUCCESS;
        }
    }
    else
    {
        if( ((pInternalConnAddr->ulTrafficType & TRAFFIC_TYPE_ATM_MASK) ==
                TRAFFIC_TYPE_ATM) &&
            ((ucCircuitType == CTYPE_OAM_F4_SEGMENT &&
              pInternalConnAddr->u.Vcc.usVci == VCI_OAM_F4_SEGMENT) ||
             (ucCircuitType == CTYPE_OAM_F4_END_TO_END &&
              pInternalConnAddr->u.Vcc.usVci == VCI_OAM_F4_END_TO_END)) )
        {
            /* OAM F4 cell.  Send it on the first connection that has a valid
             * bcmxtmrt driver instance handle and the port matches.
             */
            XTM_ADDR Addr;
            i = 0;

            XP_REGS->ulTxOamCfg &=
                ~(TXOAM_F4_SEG_VPI_MASK | TXOAM_F4_E2E_VPI_MASK);
            XP_REGS->ulRxOamCfg &=
                ~(RXOAM_F4_SEG_VPI_MASK | RXOAM_F4_E2E_VPI_MASK);
            XP_REGS->ulTxOamCfg |=
                (pInternalConnAddr->u.Vcc.usVpi << 8) | pInternalConnAddr->u.Vcc.usVpi;
            XP_REGS->ulRxOamCfg |=
                (pInternalConnAddr->u.Vcc.usVpi << 8) | pInternalConnAddr->u.Vcc.usVpi;

            while( (pConn = pConnTable->Enum( &i )) != NULL )
            {
                pConn->GetAddr( &Addr );
                Addr.u.Vcc.ulPortMask &= pInternalConnAddr->u.Vcc.ulPortMask;
                if( pInternalConnAddr->u.Vcc.ulPortMask == Addr.u.Vcc.ulPortMask &&
                    (hDev = pConn->GetHandle()) != INVALID_HANDLE )
                {
                    bxStatus = XTMSTS_SUCCESS;
                    break;
                }
            }
        }
    }

    if( bxStatus == XTMSTS_SUCCESS )
    {
        XTMRT_CELL Cell;
        UINT8 *pData = Cell.ucData;

        XtmOsMemCpy(&Cell.ConnAddr, pConnAddr, sizeof(XTM_ADDR));
        Cell.ucCircuitType = ucCircuitType;

        pData[OAM_TYPE_FUNCTION_BYTE_OFS] = OAM_FAULT_MGMT_LB;
        pData[OAM_LB_INDICATION_BYTE_OFS] = OAM_FAULT_MGMT_LB_REQUEST;
        XtmOsMemSet( &pData[OAM_LB_CORRELATION_TAG_BYTE_OFS], 0xbc, sizeof(int) );
        if( ucCircuitType == CTYPE_OAM_F5_END_TO_END ||
            ucCircuitType == CTYPE_OAM_F4_END_TO_END )
        {
            /* 16 bytes location ID and 16 bytes source ID */
            XtmOsMemSet( &pData[OAM_LB_LOCATION_ID_BYTE_OFS], 0xff,
                OAM_LB_LOCATION_ID_LEN + OAM_LB_SRC_ID_LEN ); 
        }
        else
        {
            /* for segment one, we need to have NODE ID  agreement between
             * our modem and the network nodes; for now, I just assume
             * we are node src_id_3-0 now and the other end of the segment is
             * locationId_3-0
             */
            XtmOsMemSet(&pData[OAM_LB_LOCATION_ID_BYTE_OFS], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_LOCATION_ID_BYTE_OFS+4], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_LOCATION_ID_BYTE_OFS+8], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_LOCATION_ID_BYTE_OFS+12],0xff, sizeof(int));

            XtmOsMemSet(&pData[OAM_LB_SRC_ID_BYTE_OFS], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_SRC_ID_BYTE_OFS+4], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_SRC_ID_BYTE_OFS+8], 0xff, sizeof(int));
            XtmOsMemSet(&pData[OAM_LB_SRC_ID_BYTE_OFS+12], 0xff, sizeof(int));
        }

        XtmOsMemSet( &pData[OAM_LB_UNUSED_BYTE_OFS], OAM_LB_UNUSED_BYTE_DEFAULT,
            OAM_LB_UNUSED_BYTE_LEN );
        XtmOsMemSet( &pData[OAM_LB_CRC_BYTE_OFS], 0, OAM_LB_CRC_BYTE_LEN );

        /* Save OAM circuit type and VCC address to match with response.
         * Save the OAM circuit type in the "ulTrafficType" field.
         */
        for( i = 0; i < sizeof(m_PendingOamReqs) / sizeof(XTM_ADDR); i++ )
        {
            if( m_PendingOamReqs[i].ulTrafficType == 0 )
            {
                pReqAddr = &m_PendingOamReqs[i];
                pulRspTime = &m_ulRspTimes[i];
                break;
            }
        }

        if( pReqAddr )
        {
            UINT32 ulTotalTime = 0;
            UINT32 ulIterations = 0;
            UINT32 ulTimeout = (pOamCellInfo->ulTimeout) ?
                pOamCellInfo->ulTimeout : 1;

            pOamCellInfo->ulSent = pOamCellInfo->ulReceived = 0;
            pOamCellInfo->ulMinRspTime = ulTimeout;
            for( i = 0; i < pOamCellInfo->ulRepetition; i++ )
            {
                XtmOsMemCpy(pReqAddr, pInternalConnAddr, sizeof(XTM_ADDR));
                pReqAddr->ulTrafficType = ucCircuitType;
                *pulRspTime = XtmOsTickGet();

                /* Send to OAM cell to the bcmxtmrt driver to send. */
                if( (*m_pfnXtmrtReq) (hDev, XTMRT_CMD_SEND_CELL, &Cell) == 0 )
                {
                    /* Wait for the corresponding OAM response. */
                    const UINT32 ulOamIntervalMs = 100;

                    pOamCellInfo->ulSent++;
                    bxStatus = XTMSTS_TIMEOUT;
                    ulIterations = ulTimeout / ulOamIntervalMs;
                    while( ulIterations-- )
                    {
                        if( (pReqAddr->ulTrafficType & OAM_RSP_RECEIVED) != 0 )
                        {
                            pOamCellInfo->ulReceived++;
                            ulTotalTime += *pulRspTime;
                            if( *pulRspTime < pOamCellInfo->ulMinRspTime )
                                pOamCellInfo->ulMinRspTime = *pulRspTime;
                            if( *pulRspTime > pOamCellInfo->ulMaxRspTime )
                                pOamCellInfo->ulMaxRspTime = *pulRspTime;
                            bxStatus = XTMSTS_SUCCESS;
                            break;
                        }

                        XtmOsDelay( ulOamIntervalMs );
                    }
                    pReqAddr->ulTrafficType = 0;

                    if( bxStatus == XTMSTS_TIMEOUT )
                    {
                        XtmOsPrintf(XTM_LOG_ERR,"bcmxtmcfg: OAM loopback response not "
                            "received on VCC %d.%d.%d",
                            pConnAddr->u.Vcc.ulPortMask,
                            pConnAddr->u.Vcc.usVpi, pConnAddr->u.Vcc.usVci);
                    }
                }
                else
                {
                    if( pReqAddr )
                        pReqAddr->ulTrafficType = 0;
                    bxStatus = XTMSTS_ERROR;
                    XtmOsPrintf(XTM_LOG_ERR,"bcmxtmcfg: OAM Send Cell Failed ") ;
                }
            }

            if( pOamCellInfo->ulReceived )
            {
                bxStatus = XTMSTS_SUCCESS;
                pOamCellInfo->ulAvgRspTime =
                    ulTotalTime / pOamCellInfo->ulReceived;
            }
            else
            {
                bxStatus = XTMSTS_TIMEOUT;
                pOamCellInfo->ulAvgRspTime = 0;
                pOamCellInfo->ulMinRspTime = 0;
            }
        }
        else
            bxStatus = XTMSTS_RESOURCE_ERROR;
    }

    return( bxStatus );
} /* SendCell */


/***************************************************************************
 * Function Name: ReceiveOamCb
 * Description  : Processes a received OAM cell.
 * Returns      : 0 if successful, non-0 if not
 ***************************************************************************/
int XTM_OAM_HANDLER::ReceiveOamCb( XTMRT_HANDLE hDev, UINT32 ulCommand,
    void *pParam, void *pContext )
{
    const UINT32 ulAtmHdrSize = 4; /* no HEC. 5 bytes of cell header - HEC byte */
    XTM_OAM_HANDLER *pThis = (XTM_OAM_HANDLER *) pContext;
    PXTMRT_CELL pCell = (PXTMRT_CELL) pParam;
    UINT8 *pData = pCell->ucData;
    PXTM_ADDR pCellConnAddr = &pCell->ConnAddr;
    UINT32 i;
    bool bValidOamRxd = true;  /* Flag when a valid OAM was received */
    XtmOsPrintf(XTM_LOG_DBG,"%s Enter",__FUNCTION__);

    /* Remove ATM header. */
    for( i = 0; i < CELL_PAYLOAD_SIZE; i++ )
        pCell->ucData[i] = pCell->ucData[i + ulAtmHdrSize];

    pCellConnAddr->ulTrafficType = pCell->ucCircuitType;
    switch( pData[OAM_TYPE_FUNCTION_BYTE_OFS] )
    {
    case OAM_FAULT_MGMT_LB:
        if( pData[OAM_LB_INDICATION_BYTE_OFS] == OAM_FAULT_MGMT_LB_RESPONSE )
        {
            /* An OAM loopback response has been received.  Try to find the
             * associated request.
             */
            UINT32 ulSize = sizeof(pThis->m_PendingOamReqs) / sizeof(XTM_ADDR);
            for( i = 0; i < ulSize; i++ )
            {
                XtmOsPrintf(XTM_LOG_DBG,"traffic type = A : B = %d : %d\n", pThis->m_PendingOamReqs->ulTrafficType,
                            pCellConnAddr->ulTrafficType) ;
                XtmOsPrintf(XTM_LOG_DBG,"port mask = A : B = %d : %d\n", pThis->m_PendingOamReqs->u.Vcc.ulPortMask,
                            pCellConnAddr->u.Vcc.ulPortMask) ;
                XtmOsPrintf(XTM_LOG_DBG,"vpi = A : B = %d : %d\n", pThis->m_PendingOamReqs->u.Vcc.usVpi,
                            pCellConnAddr->u.Vcc.usVpi) ;
                XtmOsPrintf(XTM_LOG_DBG,"vci = A : B = %d : %d\n", pThis->m_PendingOamReqs->u.Vcc.usVci,
                            pCellConnAddr->u.Vcc.usVci) ;

                if(XTM_ADDR_MASK_CMP(&pThis->m_PendingOamReqs[i], pCellConnAddr))
                {
                    /* Found. */
                    XtmOsPrintf(XTM_LOG_NOT,"bcmxtmcfg : OAM LB Response Received vpi %d vci %d ",
                                  pCellConnAddr->u.Vcc.usVpi, pCellConnAddr->u.Vcc.usVci) ;
                    pThis->m_ulRspTimes[i] =
                        XtmOsTickGet() - pThis->m_ulRspTimes[i];
                    pThis->m_PendingOamReqs[i].ulTrafficType|=OAM_RSP_RECEIVED;
                    break;
                }
            }
        }
        else
        {
            /* Send an OAM loopback response. */
            pData[OAM_LB_INDICATION_BYTE_OFS] = OAM_FAULT_MGMT_LB_RESPONSE;
            XtmOsMemSet( &pData[OAM_LB_CRC_BYTE_OFS], 0, OAM_LB_CRC_BYTE_LEN );

            if( pCell->ucCircuitType == CTYPE_OAM_F4_SEGMENT ||
                pCell->ucCircuitType == CTYPE_OAM_F4_END_TO_END )
            {
                XP_REGS->ulTxOamCfg &=
                    ~(TXOAM_F4_SEG_VPI_MASK | TXOAM_F4_E2E_VPI_MASK);
                XP_REGS->ulRxOamCfg &=
                    ~(RXOAM_F4_SEG_VPI_MASK | RXOAM_F4_E2E_VPI_MASK);
                XP_REGS->ulTxOamCfg |=
                    (pCellConnAddr->u.Vcc.usVpi << 8) | pCellConnAddr->u.Vcc.usVpi;
                XP_REGS->ulRxOamCfg |=
                    (pCellConnAddr->u.Vcc.usVpi << 8) | pCellConnAddr->u.Vcc.usVpi;
            }

            XtmOsPrintf(XTM_LOG_NOT,"bcmxtmcfg : OAM LB Response Sent vpi %d vci %d ",
                                  pCellConnAddr->u.Vcc.usVpi, pCellConnAddr->u.Vcc.usVci) ;
            (*pThis->m_pfnXtmrtReq) (hDev, XTMRT_CMD_SEND_CELL, pCell);
        }
        break;

    case OAM_FAULT_MGMT_AIS:
        /* Send an OAM RDI. */
        pData[OAM_TYPE_FUNCTION_BYTE_OFS] = OAM_FAULT_MGMT_RDI;
        XtmOsMemSet( &pData[OAM_LB_CRC_BYTE_OFS], 0, OAM_LB_CRC_BYTE_LEN );

        if( pCell->ucCircuitType == CTYPE_OAM_F4_SEGMENT ||
            pCell->ucCircuitType == CTYPE_OAM_F4_END_TO_END )
        {
            XP_REGS->ulTxOamCfg &=
                ~(TXOAM_F4_SEG_VPI_MASK | TXOAM_F4_E2E_VPI_MASK);
            XP_REGS->ulRxOamCfg &=
                ~(RXOAM_F4_SEG_VPI_MASK | RXOAM_F4_E2E_VPI_MASK);
            XP_REGS->ulTxOamCfg |=
                (pCellConnAddr->u.Vcc.usVpi << 8) | pCellConnAddr->u.Vcc.usVpi;
            XP_REGS->ulRxOamCfg |=
                (pCellConnAddr->u.Vcc.usVpi << 8) | pCellConnAddr->u.Vcc.usVpi;
        }

        (*pThis->m_pfnXtmrtReq) (hDev, XTMRT_CMD_SEND_CELL, pCell);
        break;

    default:
        bValidOamRxd = false;  /* invalid OAM was received */
        break;

    }

    return( 0 );
} /* ReceiveOamCb */


/***************************************************************************
 * Function Name: TimerUpdate
 * Description  : Perform periodic tasks for OAM handler.
 * Returns      : 0 if successful, non-0 if not
 ***************************************************************************/
int XTM_OAM_HANDLER::TimerUpdate( void )
{
    return(0);
}

