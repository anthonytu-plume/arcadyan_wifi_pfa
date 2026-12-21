/*
* <:copyright-BRCM:2015:proprietary:gpon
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
*/

#include <bcmtypes.h>
#include <bcm_omci_api.h>

#include "bcm_omci.h"
#include "bcm_omciUsr.h"
#include "bcm_ploamUsr.h" /* is_xgpon() */

#include <linux/bcm_log.h>
#include <rdpa_cpu.h>
#include <rdpa_ag_cpu.h>
#include <bdmf_dev.h>
#include <rdpa_gpon_misc.h>

extern bdmf_object_handle *rdpa_port_obj;
static int OmciCpuRxIsrWrapper(int irq, void *priv);


/* Sniffing the last alarm message and keep the sequence number. */
#define update_omci_alarm_seqnum(omciPacketP) \
{ \
    if (omciPacketP[2] == 0x10) \
    { \
        uint8_t offset = (_OMCI_CHECK_DEV_ID_A(omciPacketP)) ? 39 : 38; \
        omciDyingGaspMsg[39] = omciPacketP[offset] + 1;\
    } \
}

#define mirrorPacket(omciBuf, len) \
{ \
    unsigned char ifName[8] = {0}; \
    BCM_Omci_PortMirror mirrInfo; \
 \
    bcm_omciGetMirrorInfo(&mirrInfo); \
 \
    if (mirrInfo.enable > 0) \
    { \
        snprintf(ifName, sizeof(ifName), "eth%d", mirrInfo.portIndex); \
        bcm_omciMirrorPacket(ifName, omciBuf, len); \
    } \
}


/**
 * Local Types
 **/

typedef struct OmciDevCtrl {
    int created;
    int initialized;
   int      discardTxCount;             /* debug feature: discard next TxCount outgoing messages*/
    uint8_t reassemblyBuf[BCM_OMCI_RX_MSG_MAX_SIZE_BYTES];
    uint8_t *reassemblyBufp;
    int rxDataAvl;

   struct tasklet_struct rxTasklet;

    uint32_t dataDumpQid;

    BCM_OmciCounters counters;

} OmciDevCtrl;

/**
 * Local variables
 **/
static OmciDevCtrl omciDevCtrl = {
  .created = 0,
  .initialized = 0
};

static OmciDevCtrl *pOmciDevCtrl = &omciDevCtrl;

/* Dying Gasp uses (last alarm sequence number + 1). */
static uint8_t omciDyingGaspMsg[] =
  {0x00, 0x00, 0x10, 0x0A, 0x01, 0x00, 0x00, 0x00,  /* 5 -8 : ME class & id. */
   0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* 9 - 36: alarm bitmap. */
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  /* 40: alarm seq number. */
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00   /* Trailer. */
};

/* OMCI packet mirroring configuration. */
static BCM_Omci_PortMirror gOmciMirr;


void bcm_omciSetMirrorInfo(BCM_Omci_PortMirror *pInfo)
{
   gOmciMirr.enable = pInfo->enable;
   gOmciMirr.portIndex = pInfo->portIndex;
}


static void bcm_omciGetMirrorInfo(BCM_Omci_PortMirror *pInfo)
{
   pInfo->enable = gOmciMirr.enable;
   pInfo->portIndex = gOmciMirr.portIndex;
}


static void bcm_omciMirrorInit(void)
{
   gOmciMirr.enable = 0;
   gOmciMirr.portIndex = 0;
}


static void bcm_omciMirrorPacket(char *mirrorIfName, const char *buf, unsigned long length)
{
   struct net_device *netDev;
   struct sk_buff *skb2;   /* mirror skb */
   unsigned int bufLen;
   unsigned long flags;
   unsigned char *data;
   struct ethhdr *ehdr;
   unsigned char dst[ETH_ALEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x02};
   unsigned char src[ETH_ALEN] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x01};

   /* OK to use __dev_get_by_name() as eth device is never destroyed. */
   if ((netDev = __dev_get_by_name(&init_net, mirrorIfName)) == NULL)
      return;

   /* Adjust based on header and device MTU. */
   bufLen = (unsigned int)length;
   bufLen = ETH_HLEN + ((bufLen > netDev->mtu) ? netDev->mtu : bufLen);
   skb2 = alloc_skb(bufLen, GFP_ATOMIC);
   if (skb2 == (struct sk_buff *)NULL)
   {
       printk("GPON: alloc_skb %u failure\n", bufLen);
       return;
   }

   ehdr = (struct ethhdr *)skb_put(skb2, ETH_HLEN);
   memcpy(ehdr->h_dest, dst, ETH_ALEN);
   memcpy(ehdr->h_source, src, ETH_ALEN);
   ehdr->h_proto = htons(ETH_P_802_EX1);

   data = skb_put(skb2, bufLen - ETH_HLEN);
   memcpy(data, buf, bufLen - ETH_HLEN);

   skb2->dev      = netDev;
   skb2->protocol = htons(ETH_P_802_EX1);
   skb2->pkt_type = PACKET_OTHERHOST;
   local_irq_save(flags);
   local_irq_enable();
   dev_queue_xmit(skb2);
   local_irq_restore(flags);
}

static int last_omci_packet_encrypted = -1;

void bcm_omciLastOmciPacketEncryptedSet(int state)
{
    last_omci_packet_encrypted = state;
}

static int bcm_omciLastOmciPacketEncryptedGet(void)
{
    return last_omci_packet_encrypted;
}

static int set_omci_gem_encryption(int encrypted)
{
    bdmf_object_handle gem = NULL;
    rdpa_gem_flow_ds_cfg_t ds_cfg;
    rdpa_gem_flow_us_cfg_t us_cfg;
    int rc;

    while((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
    {
        rdpa_gem_ds_cfg_get(gem, &ds_cfg);
        if (ds_cfg.destination == rdpa_flow_dest_omci)
            break;
    }

    if (!gem)
        return -ENOENT;

    rdpa_gem_us_cfg_get(gem, &us_cfg);
    us_cfg.enc = encrypted;
    rc = rdpa_gem_us_cfg_set(gem, &us_cfg);
    bdmf_put(gem);

    return rc;
}

/**
 * Local Functions:
 **/

/*
 *  omciRxTasklet: this tasklet processes received packets. called by
 *  the interrupt handler
 */
static void omciRxTasklet(unsigned long data)
{
    uint32_t packetSize=0;
    bdmf_error_t rc = BDMF_ERR_OK;
    rdpa_cpu_rx_info_t info = {};
    uint32_t crcCalc, crcRx;
    uint8_t *pBufEnd = pOmciDevCtrl->reassemblyBuf + sizeof(pOmciDevCtrl->reassemblyBuf);
    uint8_t *real_data;
    int is_encrypted;
    BCM_ASSERT(pOmciDevCtrl->initialized);
    /* clear the interrupt here */
    rdpa_cpu_int_clear(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);


    while (1)
    {
        rc = rdpa_cpu_packet_get(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID, &info);
        if (rc != BDMF_ERR_OK)
        {
            /* Usually there are no more packets to read so rc=BDMF_ERR_NO_MORE */
          if (rc != BDMF_ERR_NO_MORE)
          {
              BCM_LOG_ERROR(BCM_LOG_ID_OMCI,"Error %d while trying to get packet from CPU queue %d (OMCI queue)",
               rc,RDPA_OMCI_CPU_RX_QUEUE_ID);
          }
          rdpa_cpu_int_enable(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);
          break;
        }

        if (is_xgpon())
        {
            is_encrypted = info.omci_encrypted_key_index > 0;
            if (bcm_omciLastOmciPacketEncryptedGet() != is_encrypted)
            {
                if ((rc = set_omci_gem_encryption(is_encrypted)) < 0)
                    BCM_LOG_ERROR(BCM_LOG_ID_OMCI,"Error %d while trying to set OMCI gem encryption", rc);
            }
            bcm_omciLastOmciPacketEncryptedSet(is_encrypted);
        }

        packetSize = info.size;
        real_data = (uint8_t *)info.data + info.data_offset;
        if (packetSize > BCM_OMCI_RX_MSG_MAX_SIZE_BYTES)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_OMCI,"packetSize: %u",packetSize);
          #define BCM_OMCI_RX_TASKLET_FRAG_DDID 1
            BCM_DATADUMP_IMPORTANT(BCM_LOG_ID_OMCI, pOmciDevCtrl->dataDumpQid, BCM_OMCI_RX_TASKLET_FRAG_DDID,
                                real_data, packetSize);

            bdmf_sysb_databuf_free((void*)info.data, 0);
            ++pOmciDevCtrl->counters.rxDiscarded;
            continue;
        }/*read packet is too long*/

        #define BCM_OMCI_RX_TASKLET_FRAG_DDID 1
        BCM_DATADUMP_DETAIL(BCM_LOG_ID_OMCI, pOmciDevCtrl->dataDumpQid, BCM_OMCI_RX_TASKLET_FRAG_DDID,
                        real_data, packetSize);
        BCM_LOG_INFO(BCM_LOG_ID_OMCI,"OMCI fragment dumped");

        /*Check for overflow*/
        if (pBufEnd - pOmciDevCtrl->reassemblyBufp < packetSize)
        {
          BCM_LOG_INFO(BCM_LOG_ID_OMCI,"OMCI reassembly buffer overflow");

          /*Reset the reassembly buffer pointer*/
          pOmciDevCtrl->reassemblyBufp = pOmciDevCtrl->reassemblyBuf;
        }/*overflow*/

        /* copy packet to reassembly buffer */
        memcpy(pOmciDevCtrl->reassemblyBufp,  (void*)real_data, packetSize);
        bdmf_sysb_databuf_free((void*)info.data, 0); /*The original pointer should be used by free*/

        pOmciDevCtrl->reassemblyBufp += packetSize;
        pOmciDevCtrl->counters.rxBytes += packetSize;
        ++pOmciDevCtrl->counters.rxFragments;

        if (packetSize > 0)
        {
            BCM_LOG_DEBUG(BCM_LOG_ID_OMCI, "OMCI message reassembled. msgLen=%d", packetSize);

#define BCM_OMCI_RX_TASKLET_MSG_DDID 2
            BCM_DATADUMP_INFO(BCM_LOG_ID_OMCI, pOmciDevCtrl->dataDumpQid, BCM_OMCI_RX_TASKLET_MSG_DDID,
                                pOmciDevCtrl->reassemblyBuf, packetSize);

            mirrorPacket(pOmciDevCtrl->reassemblyBuf, packetSize);

            if (packetSize < 4) {
                BCM_LOG_DEBUG(BCM_LOG_ID_OMCI, "OMCI message < 4 bytes.");
               ++pOmciDevCtrl->counters.rxDiscarded;
                /*Reset the reassembly buffer pointer*/
                pOmciDevCtrl->reassemblyBufp = pOmciDevCtrl->reassemblyBuf;
                continue;
            }

            crcCalc = rdpa_calc_ds_omci_crc_or_mic (pOmciDevCtrl->reassemblyBuf, packetSize - 4);

            crcRx = (pOmciDevCtrl->reassemblyBuf[packetSize-4]<<24) |
                (pOmciDevCtrl->reassemblyBuf[packetSize-3]<<16) |
                (pOmciDevCtrl->reassemblyBuf[packetSize-2]<<8) |
                (pOmciDevCtrl->reassemblyBuf[packetSize-1]);

            if (crcCalc != crcRx) {
                    BCM_LOG_NOTICE(BCM_LOG_ID_OMCI, "OMCI message CRC error. Calculated: 0x%x, Received: 0x%x", crcCalc, crcRx);
                ++pOmciDevCtrl->counters.rxDiscarded;
                ++pOmciDevCtrl->counters.rxMicCrcErrCnt;
                /*Reset the reassembly buffer pointer*/
                pOmciDevCtrl->reassemblyBufp = pOmciDevCtrl->reassemblyBuf;
                    continue;
            }

            ++pOmciDevCtrl->counters.rxPackets;

            if (_OMCI_CHECK_DEV_ID_A(pOmciDevCtrl->reassemblyBuf))
            {
                  pOmciDevCtrl->counters.rxBaseLinePackets ++;
            }
            else if (_OMCI_CHECK_DEV_ID_B(pOmciDevCtrl->reassemblyBuf))
            {
                  pOmciDevCtrl->counters.rxExtendedPackets ++;
            }

            pOmciDevCtrl->rxDataAvl=1;

            /* wake up readers */
            /* currently only one device is supported, so set minor to 0 */
            bcm_omciUsrWakeupReaders(0);
            /* Tasklet can't be disabled from tasklet excecution function itself.
             * To take care of the concurrency - we keep the OMCI_RX interrupt
             * disabled until the reassembly buffer is free again. The interrupt
             * is enabled by OMCID (OMCI receive application during bcm_omciRelease) */
            break;
        }/*if  (packetSize > 0)*/
    }
}


void bcm_omciGetSwCounters(OUT BCM_OmciCounters* counters, uint32_t reset) {
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");
  BCM_ASSERT(pOmciDevCtrl->initialized);
  BCM_ASSERT(counters);
  *counters = pOmciDevCtrl->counters;

  if (reset)
    memset(&pOmciDevCtrl->counters, 0, sizeof(BCM_OmciCounters));
}

void* bcm_omciDevCtrlPtr(void) {
  return pOmciDevCtrl;
}

int bcm_omciRxDataAvl(void) {
  BCM_ASSERT(pOmciDevCtrl->initialized);
  return pOmciDevCtrl->rxDataAvl;
}

/*Release the Reassembly Buffer*/
void bcm_omciRelease(void) {
  static int read_cycle=0;
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");
  BCM_ASSERT(pOmciDevCtrl->initialized);

  pOmciDevCtrl->rxDataAvl=0;
  pOmciDevCtrl->reassemblyBufp = pOmciDevCtrl->reassemblyBuf;
  /* OMCI_RX interrupt is enabled by tasklet */
  /* No need to enable tasklet because we not did not disable them */

  /* Also reschedule the rx tasklet. There might be more
   * data pending.*/

  /* In order to speed up reading packets from the OMCI RX Qeueu, we call
     the taskelt function directly. We limit this operation to BL_OMCI_QUEUE_SIZE
     in order to prevent starvation from other tasks.  */
  if (read_cycle < RDPA_OMCI_QUEUE_SIZE)
  {
      read_cycle ++;
      omciRxTasklet(0);
  }
  else
  {
      read_cycle = 0;
      tasklet_schedule(&pOmciDevCtrl->rxTasklet);
  }
}

/*
 *  bcm_omciReceive: this function receives an omci packet
 */
uint8_t* bcm_omciReceive(size_t *length) {
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");
  BCM_ASSERT(pOmciDevCtrl->initialized);

  *length = pOmciDevCtrl->reassemblyBufp - pOmciDevCtrl->reassemblyBuf;
  return pOmciDevCtrl->reassemblyBuf;
}


int bcm_omciGetTransmitSpace(void) {
    return 1;
}


void bcm_omciSetDiscardTxCount(int discardTxCount) {
  BCM_ASSERT(pOmciDevCtrl->initialized);

  pOmciDevCtrl->discardTxCount = discardTxCount;
}

static int bcm_omciDiscardTx(void) {
  int res = 0;
  BCM_ASSERT(pOmciDevCtrl->initialized);

  if (pOmciDevCtrl->discardTxCount > 0) {
    res = 1;
    --pOmciDevCtrl->discardTxCount;
  }

  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"OMCI Tx Discard = %d", res);

  return res;
}

static int OmciPacketTrailerSet(uint8_t *buf, unsigned int length)
{
    uint32 crc;
    int new_len = length + SVC_UINT32_BYTE_COUNT;

    if (_OMCI_CHECK_DEV_ID_A(buf))
    {
        SvcHtonl(buf + OMCI_MESSAGE_SET_A_SDU_OFFSET, OMCI_PACKET_CPCS_SDU_LEN);
    }
    crc = rdpa_calc_us_omci_crc_or_mic (buf, length);
    SvcHtonl(buf + length, crc);

    return new_len;
}

static int bcm_omciTransmitUtil(uint8_t *pBuf, unsigned long length, uint8_t noLock)
{
    int length_with_mic, rv = 0;
    rdpa_cpu_tx_info_t info =
    {
        .method = rdpa_cpu_tx_port,
        .port_obj = *rdpa_port_obj,
        .cpu_port = rdpa_cpu_host,
        .bits.no_lock = 0,
        .bits.is_omci = 1,
        .x.wan.queue_id = RDPA_OMCI_TCONT_QUEUE_ID,
        .x.wan.flow = RDPA_OMCI_FLOW_ID,
    };

    BCM_ASSERT(pOmciDevCtrl->initialized);
    BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"Length %lu", length);

#define BCM_OMCI_TRANSMIT_PACKET_DDID 3
    BCM_DATADUMP_DETAIL(BCM_LOG_ID_OMCI, pOmciDevCtrl->dataDumpQid,
      BCM_OMCI_TRANSMIT_PACKET_DDID, pBuf, length);

    if (_OMCI_CHECK_DEV_ID_A(pBuf) &&
      (length < (OMCI_MESSAGE_SET_A_SDU_OFFSET + SVC_UINT32_BYTE_COUNT)))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI,
          "baseline OMCI len=%lu too short (min %u)",
          length, OMCI_MESSAGE_SET_A_SDU_OFFSET + SVC_UINT32_BYTE_COUNT);
        rv = -1;
        goto exit;
    }

    length_with_mic = OmciPacketTrailerSet(pBuf, length);
    if (noLock != 0)
    {
        info.bits.no_lock = 1;
    }

    rv = rdpa_cpu_send_raw(pBuf, length_with_mic, &info);
    if (rv)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI,
          "len=%lu, rv=%d",
          length, rv);

        goto exit;
    }

    mirrorPacket(pBuf, length_with_mic);

    /* update counters */
    pOmciDevCtrl->counters.txPackets++;
    pOmciDevCtrl->counters.txBytes += length;

exit:
    return rv;
}


/************************************************************************/
/*
 *  bcm_omciTransmit: this function transmits a omci packet
 */
/************************************************************************/
int bcm_omciTransmit(const char __user *pBuf, unsigned long length)
{
    char *omcibuff = NULL;
    int rv = 0;

    /* Error checking */
    if (!pBuf || !length || (length > BCM_OMCI_TX_MSG_MAX_SIZE_BYTES -
      SVC_UINT32_BYTE_COUNT))
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI,
          "Invalid input parameter(s): pBuf %px length %lu",
          pBuf, length);

        return -EINVAL;
    }

    /* Debug feature check if outgoing message should be discarded,
       to simulate msg loss */
    if (bcm_omciDiscardTx())
        return  0;

    /* Allocate extra space for MIC, which will be added later */
    omcibuff = kmalloc(length + SVC_UINT32_BYTE_COUNT, GFP_KERNEL);
    if (!omcibuff)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI, "Failed to allocate buffer for OMCI message\n");
        return -EFAULT;
    }

    rv = bcm_omciUsrGetPacket(omcibuff, pBuf, length);
    if (rv)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI, "Error copying packet from user: from=%px to=%px n=%lu",
                pBuf, omcibuff, length);
        rv = -EFAULT;
        goto exit;
    }

    update_omci_alarm_seqnum(omcibuff);

    rv = bcm_omciTransmitUtil(omcibuff, length, 0);

exit:
    if (omcibuff)
        kfree(omcibuff);

    return rv;
}

static int bcm_omciSetQueue(int enable)
{
    bdmf_object_handle cpu = NULL;
    rdpa_cpu_rxq_cfg_t rxq_cfg;
    bdmf_error_t rc = BDMF_ERR_OK;
    rc = rc ? rc : rdpa_cpu_get(RDPA_CPU_PON, &cpu);
    rc = rc ? rc : rdpa_cpu_rxq_cfg_get(cpu, RDPA_OMCI_CPU_RX_QUEUE_ID, &rxq_cfg);
    if (rc)
        goto exit;

    rxq_cfg.size = enable ? RDPA_OMCI_QUEUE_SIZE : 0;
    rxq_cfg.ring_prio = RING_HIGH_PRIO;

    rc = rdpa_cpu_cfg_rxq(cpu, RDPA_OMCI_CPU_RX_QUEUE_ID, &rxq_cfg, OmciCpuRxIsrWrapper, NULL, "omci_rxq", TRUE, NULL);

exit:
    if (cpu)
        bdmf_put(cpu);

    return rc;
}

static int OmciCpuRxIsrWrapper(int irq, void *priv)
{
    rdpa_cpu_int_disable(RDPA_CPU_PON, RDPA_OMCI_CPU_RX_QUEUE_ID);
    tasklet_schedule(&pOmciDevCtrl->rxTasklet);
    return BDMF_IRQ_HANDLED;
}

int __devinit bcm_omciCreate()
{
    int rv=0;
    bdmf_object_handle cpu = NULL;
    bdmf_object_handle system_obj = NULL;
    bdmf_error_t rc = BDMF_ERR_OK;

    rc = rdpa_system_get(&system_obj);
    rc = rc ? rc : rdpa_cpu_get(RDPA_CPU_PON, &cpu);

    rc = rc ? rc : bcm_omciSetQueue(1);

    /* Map reason OMCI to special TC, and TC to RDPA_OMCI_CPU_RX_QUEUE_ID.
       use allocated TC_ID */
    rc = rdpa_system_cpu_reason_to_tc_set(system_obj, rdpa_cpu_rx_reason_omci, RDPA_OMCI_CPU_RX_TC_ID);
    rc = rc ? rc : rdpa_cpu_tc_to_rxq_set(cpu, RDPA_OMCI_CPU_RX_TC_ID, RDPA_OMCI_CPU_RX_QUEUE_ID);

    if (cpu)
        bdmf_put(cpu);
    if (system_obj)
        bdmf_put(system_obj);

    if (rc)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_OMCI, "Failed to configure OMCI Rx CPU queue: rc=%d", rc);
        return rc;
    }

    memset(pOmciDevCtrl, 0, sizeof(OmciDevCtrl));

    pOmciDevCtrl->dataDumpQid = BCM_DATADUMP_CREATE_Q("omci");


    /* initialize the omci tasklet */
    tasklet_init(&pOmciDevCtrl->rxTasklet, omciRxTasklet, 0);

/* initialize the user interface */
    rv = bcm_omciUsrCreate();
    if (rv)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_OMCI,"omciUsrCreate failed: %d", rv);
        bcm_omciDelete();
        return rv;
    }

    pOmciDevCtrl->created = 1;

    BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"omci driver created.");
    return 0;
}


void bcm_omciInit(void) {
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");
  BCM_ASSERT(pOmciDevCtrl->created);

  BCM_LOG_INFO(BCM_LOG_ID_OMCI,"(Re)Initializing omci driver.");

  memset(&pOmciDevCtrl->counters, 0, sizeof(BCM_OmciCounters));

  pOmciDevCtrl->initialized = 1;

  bcm_omciMirrorInit();

  bcm_omciReset();

  BCM_LOG_INFO(BCM_LOG_ID_OMCI,"omci driver initialized.");
}

void bcm_omciReset(void) {
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");
  BCM_ASSERT(pOmciDevCtrl->initialized);

  BCM_LOG_INFO(BCM_LOG_ID_OMCI,"Reseting omci driver.");

  /* disable tasklets before updating the shared resources
   * NOTE : There is a possibilty that OMCI task is reading/writing the data
   * while we are resetting the BDs pointers;
   * At this time I am not spending time to completely change the driver design */
  tasklet_disable_nosync(&pOmciDevCtrl->rxTasklet);
  pOmciDevCtrl->reassemblyBufp = pOmciDevCtrl->reassemblyBuf;
  pOmciDevCtrl->rxDataAvl=0;

  /* enable tasklets */
  tasklet_enable(&pOmciDevCtrl->rxTasklet);
  bcm_omciUsrWakeupWriters(0);
}


void bcm_omciDelete(void) {
  BCM_LOG_DEBUG(BCM_LOG_ID_OMCI,"");

  BCM_LOG_NOTICE(BCM_LOG_ID_OMCI,"deleting omci driver");

  if (pOmciDevCtrl->created)
  {
       bcm_omciUsrDelete();
       bcm_omciSetQueue(0);

       tasklet_disable_nosync(&pOmciDevCtrl->rxTasklet);
  }

  BCM_DATADUMP_DELETE_Q(pOmciDevCtrl->dataDumpQid);

  pOmciDevCtrl->created=0;

  BCM_LOG_NOTICE(BCM_LOG_ID_OMCI,"omci driver deleted.");
}


void bcm_omciSendDyingGasp(void)
{
    if (isOmciPortUp())
    {
        bcm_omciTransmitUtil(omciDyingGaspMsg, 44, 1);
    }
}
