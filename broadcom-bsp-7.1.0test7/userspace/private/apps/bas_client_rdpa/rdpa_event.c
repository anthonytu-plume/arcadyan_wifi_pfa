/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include "bas_rdpa.h"
#include "cms_mem.h"

/**
 *  Bquick Status events
 **/
#define BQUICK_STAT_TIMER          "bquickStatisticTimer"
#define BQUICK_DDOS_ATTACK_ALM     "bquickDdosAttack"
#define BQUICK_HIGH_LATENCY_ALM    "bquickHighLatency"
#define BQUICK_HIGH_DROP_RATE_ALM  "bquickHighDropRate"
#define BQUICK_HIGH_FRAG_RATE_ALM  "bquickHighFragRate"
#define BQUICK_SANITY_EVENT_ALM    "bquickSanityEvent"


rdpa_egress_port_stat_t  portDataStruct = {};
rdpa_egress_port_stat_t  prevPortDataStruct = {};
rdpa_egress_port_stat_t * portDataBins = &portDataStruct;
rdpa_egress_port_stat_t * prevPortDataBins = &prevPortDataStruct;

uint32_t latency_event_sent[BAS_RDPA_MAX_NUM_PORTS][BAS_RDPA_MAX_NUM_QUEUES] = {};
uint32_t drop_rate_event_sent[BAS_RDPA_MAX_NUM_PORTS][BAS_RDPA_MAX_NUM_QUEUES] = {};
uint32_t frag_rate_event_sent = 0;

RdpaDdosCounters_t  ddosCounters = {};

uint64_t queue_passed_bytes[BAS_RDPA_MAX_NUM_PORTS][BAS_RDPA_MAX_NUM_QUEUES];
uint64_t queue_discarded_bytes[BAS_RDPA_MAX_NUM_PORTS][BAS_RDPA_MAX_NUM_QUEUES];


/* rates in bps */
uint64_t rate_hist_bins[BAS_RDPA_HISTOGRAM_LENGTH - 1] = { 1*KBPS, 10*KBPS, 100*KBPS, 1*MBPS, 10*MBPS, 100*MBPS, 1*GBPS};

/* rates in bps */
uint64_t discard_hist_bins[BAS_RDPA_HISTOGRAM_LENGTH - 1] = { 1*KBPS, 10*KBPS, 100*KBPS, 1*MBPS, 10*MBPS, 100*MBPS, 1*GBPS};

/* in ms */
uint64_t latency_hist_bins[BAS_RDPA_HISTOGRAM_LENGTH - 1] = { 1, 2, 5, 10, 25, 50, 100};


uint64_t bas_rdpa_reset_counter = 0;
uint64_t bas_rdpa_stat_period = TIMER_PERIOD;

/* timestamp in us */
uint64_t prev_ts_usec = 0, cur_ts_usec = 0, meas_period_usec = 0;



static BAS_Timer _timer = NULL, _timer_latency = NULL, _timer_drop_rate = NULL, _timer_frag_rate = NULL;
extern BAS_ClientHandle g_rdpaClient;
extern BAS_ServiceHandle g_rdpaService;

#if defined(XRDP) || defined(BCM_XRDP)
static BAS_Timer _timer_ddos = NULL;
#endif
static BAS_Timer _timer_sanity = NULL;


static inline uint64_t time_since_epoch_usec(void)
{
   struct timeval tv;
   gettimeofday(&tv, NULL);
   return tv.tv_sec * SECONDS_TO_USEC + tv.tv_usec;
}


static uint32_t histogramBin(uint64_t value, uint64_t * arr, uint32_t size)
{
   int i;

   for (i = 0; i < size - 1; i++)
   {
      if (value < arr[i])
      {
         return i;
      }
   }

   return size - 1;
}


static int updateBquickPortQueuesStats(bdmf_object_handle *egress_tm_obj)
{
   rdpa_tm_queue_cfg_t queue_cfg = {};
   rdpa_stat_1way_t queue_stat = {};
   rdpa_stat_t queue_occupancy = {};
   uint8_t num_queues = 0;
   int queue_id, idx;
   uint64_t cur_transmit_rate = 0;
   uint64_t cur_discard_rate = 0;
   uint64_t cur_latency = 0;
   uint64_t cur_passed_bytes = 0;
   uint64_t cur_discarded_bytes = 0;
   uint64_t cur_occupancy_bytes = 0;
   uint64_t cur_passed_bytes_usec = 0;
   uint32_t bin;
   int rc = 0;
   bdmf_object_handle subsidiary_egress_tm = 0;
   rdpa_subsidiary_type subsidiary_type;

   rdpa_egress_tm_subsidiary_type_get(*egress_tm_obj, &subsidiary_type);

   num_queues = 0;
   rc = rdpa_egress_tm_num_queues_get(*egress_tm_obj, &num_queues);

   num_queues = (num_queues > BAS_RDPA_MAX_NUM_QUEUES) ? BAS_RDPA_MAX_NUM_QUEUES : num_queues;

   for (queue_id = 0; queue_id < num_queues; queue_id++)
   {
      rc = rdpa_egress_tm_queue_cfg_get(*egress_tm_obj, queue_id, &queue_cfg);
      rc = rc ? rc: rdpa_egress_tm_queue_stat_get(*egress_tm_obj, queue_id, &queue_stat);
      rc = rc ? rc: rdpa_egress_tm_queue_occupancy_get(*egress_tm_obj, queue_id, &queue_occupancy);

      idx = portDataBins->egress_port[portDataBins->total_ports].num_of_queues;

      if (rc || (idx >= BAS_RDPA_MAX_NUM_QUEUES))
         continue;

      cur_passed_bytes = 0;
      cur_discarded_bytes = 0;
      cur_occupancy_bytes = 0;
      cur_transmit_rate = 0;
      cur_discard_rate = 0;
      cur_latency = 0;

      portDataBins->egress_port[portDataBins->total_ports].num_of_queues++;
      portDataBins->egress_port[portDataBins->total_ports].hw_queue[idx].id = queue_cfg.queue_id;

      if (bas_rdpa_reset_counter > 0)
      {
         if (queue_stat.passed.bytes > queue_passed_bytes[portDataBins->total_ports][idx])
         {
            cur_passed_bytes = queue_stat.passed.bytes - queue_passed_bytes[portDataBins->total_ports][idx];
         }
         if (queue_stat.discarded.bytes > queue_discarded_bytes[portDataBins->total_ports][idx])
         {
            cur_discarded_bytes = queue_stat.discarded.bytes - queue_discarded_bytes[portDataBins->total_ports][idx];
         }

         cur_occupancy_bytes = queue_occupancy.bytes;
      }

      queue_passed_bytes[portDataBins->total_ports][idx] = queue_stat.passed.bytes;
      queue_discarded_bytes[portDataBins->total_ports][idx] = queue_stat.discarded.bytes;

      /*
      - transmit_rate = bytes_transmitted / poll_duration
      - discard_rate = bytes_discarded / poll_duration
      - queue_latency = queue_occupancy / queue_rate
      */
      if (cur_passed_bytes || cur_discarded_bytes || cur_occupancy_bytes)
      {
          if (meas_period_usec)
          {
             cur_transmit_rate =  (cur_passed_bytes * MSEC_IN_SEC * USEC_IN_MSEC * 8) / meas_period_usec;
             cur_discard_rate = (cur_discarded_bytes * MSEC_IN_SEC * USEC_IN_MSEC * 8) / meas_period_usec;
          }

          if (cur_passed_bytes > 0)
          {
              /* passed bytes counter stats does not include bytes pulled from queue, but dropped by pi2 */
              if (subsidiary_type == rdpa_subsidiary_l4s)
              {
                  cur_passed_bytes += cur_discarded_bytes;
              }

              cur_passed_bytes_usec = cur_passed_bytes * USEC_IN_MSEC;
              if (cur_passed_bytes_usec)
              {
                  cur_latency = (cur_occupancy_bytes * meas_period_usec) / (cur_passed_bytes_usec);
              }
              bin = histogramBin(cur_transmit_rate, rate_hist_bins, BAS_RDPA_HISTOGRAM_LENGTH);
              portDataBins->egress_port[portDataBins->total_ports].hw_queue[idx].transmit_rate_hist[bin]++;
          }

          if (cur_discard_rate > 0)
          {
              bin = histogramBin(cur_discard_rate, discard_hist_bins, BAS_RDPA_HISTOGRAM_LENGTH);
              portDataBins->egress_port[portDataBins->total_ports].hw_queue[idx].discard_rate_hist[bin]++;
          }

          if (cur_passed_bytes > 0)
          {
              /* latency 0 is added if there was a traffic */
              bin = histogramBin(cur_latency, latency_hist_bins, BAS_RDPA_HISTOGRAM_LENGTH);
              portDataBins->egress_port[portDataBins->total_ports].hw_queue[idx].latency_hist[bin]++;

             BAS_LOG_MSG(("updateBquickPortQueuesStats: meas_period_usec = %llu, queue_id = %d, cur_occupancy_bytes = %llu, cur_passed_bytes = %llu, cur_latency = %llu\n",
                     meas_period_usec, queue_cfg.queue_id, cur_occupancy_bytes, cur_passed_bytes, cur_latency));
          }
      }
   }

   for (queue_id = 0; queue_id < num_queues; queue_id++)
   {
      rc = rdpa_egress_tm_subsidiary_get(*egress_tm_obj, queue_id, &subsidiary_egress_tm);
      rc = rc ? rc : updateBquickPortQueuesStats(&subsidiary_egress_tm);
   }

   if (portDataBins->egress_port[portDataBins->total_ports].num_of_queues > 0)
      return 0;

   return -1;
}

static void updateBquickStatistics(void)
{
   bdmf_object_handle rdpa_port_obj = 0;
   rdpa_port_tm_cfg_t port_tm_cfg = {};
   bdmf_object_handle  egress_tm_obj = 0;
   bdmf_object_handle rdpa_tcont_obj = 0;
   bdmf_object_handle rdpa_llid_obj = 0;
   char port_name[IFNAMESIZE];
   int i = 0;
   int queue_id;
   int rc = 0;
   bdmf_number index = 0;

   portDataBins->total_ports = 0;

   cur_ts_usec = time_since_epoch_usec();
   if (prev_ts_usec == 0)
   {
      meas_period_usec = TIMER_PERIOD * USEC_IN_MSEC;
   }
   else
   {
      meas_period_usec = cur_ts_usec - prev_ts_usec;
   }

   prev_ts_usec = cur_ts_usec;

   while ((rdpa_port_obj = bdmf_get_next(rdpa_port_drv(), rdpa_port_obj, NULL)))
   {

      /* just for protection on memory corruption */
      if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
         continue;

      rdpa_port_name_get(rdpa_port_obj, port_name, IFNAMESIZE-1);

      strncpy( &portDataBins->egress_port[portDataBins->total_ports].name[0],
                 port_name, IFNAMESIZE-1);

      memset(&port_tm_cfg, 0, sizeof(port_tm_cfg));
      rdpa_port_tm_cfg_get(rdpa_port_obj, &port_tm_cfg);

      if (port_tm_cfg.sched)
      {
         portDataBins->egress_port[portDataBins->total_ports].num_of_queues = 0;
         rc = updateBquickPortQueuesStats(&port_tm_cfg.sched);

         if (!rc)
         {
             portDataBins->total_ports++;
         }
      }
   }

   while ((rdpa_tcont_obj = bdmf_get_next(rdpa_tcont_drv(), rdpa_tcont_obj, NULL)))
   {
      /* just for protection on memory corruption */
      if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
         continue;

      rdpa_tcont_index_get(rdpa_tcont_obj, &index);
      snprintf(portDataBins->egress_port[portDataBins->total_ports].name, IFNAMESIZE-1, "tcont%d", (int)index);

      rdpa_tcont_egress_tm_get(rdpa_tcont_obj, &egress_tm_obj);

      if (egress_tm_obj)
      {
         portDataBins->egress_port[portDataBins->total_ports].num_of_queues = 0;
         rc = updateBquickPortQueuesStats(&egress_tm_obj);

         if (!rc)
         {
             portDataBins->total_ports++;
         }
      }
   }

   while ((rdpa_llid_obj = bdmf_get_next(rdpa_llid_drv(), rdpa_llid_obj, NULL)))
   {
      /* just for protection on memory corruption */
      if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
         continue;

      rdpa_llid_index_get(rdpa_llid_obj, &index);
      snprintf(portDataBins->egress_port[portDataBins->total_ports].name, IFNAMESIZE-1, "llid%d", (int)index);

      rdpa_llid_egress_tm_get(rdpa_llid_obj, &egress_tm_obj);

      if (egress_tm_obj)
      {
         portDataBins->egress_port[portDataBins->total_ports].num_of_queues = 0;
         rc = updateBquickPortQueuesStats(&egress_tm_obj);

         if (!rc)
         {
             portDataBins->total_ports++;
         }
      }
   }

   if (bas_rdpa_reset_counter == 0)
   {
      bas_rdpa_reset_counter = RESET_TIMER;

      for (i = 0; i < BAS_RDPA_MAX_NUM_PORTS; i++)
      {
         for (queue_id = 0; queue_id < BAS_RDPA_MAX_NUM_QUEUES; queue_id++)
         {
             memset(portDataBins->egress_port[i].hw_queue[queue_id].transmit_rate_hist, 0, HIST_MEMORY_SIZE);
             memset(portDataBins->egress_port[i].hw_queue[queue_id].discard_rate_hist, 0, HIST_MEMORY_SIZE);
             memset(portDataBins->egress_port[i].hw_queue[queue_id].latency_hist, 0, HIST_MEMORY_SIZE);

             memset(prevPortDataBins->egress_port[i].hw_queue[queue_id].transmit_rate_hist, 0, HIST_MEMORY_SIZE);
             memset(prevPortDataBins->egress_port[i].hw_queue[queue_id].discard_rate_hist, 0, HIST_MEMORY_SIZE);
             memset(prevPortDataBins->egress_port[i].hw_queue[queue_id].latency_hist, 0, HIST_MEMORY_SIZE);
         }
      }
      }
      else
      {
         bas_rdpa_reset_counter--;
      }
}

void onHistStatTimer(BAS_Timer timer)
{
   UNUSED(timer);

   updateBquickStatistics();
}

static void checkLatency(int indx, uint32_t thresh, uint32_t sensitivity)
{
   int queue_id, bin_idx;
   uint64_t cur_count, prev_count, delta = 0;

   for (queue_id = 0; queue_id < BAS_RDPA_MAX_NUM_QUEUES; queue_id++)
   {
      cur_count = 0;
      prev_count = 0;
      for ( bin_idx = BAS_RDPA_HISTOGRAM_LENGTH - sensitivity; bin_idx < BAS_RDPA_HISTOGRAM_LENGTH; bin_idx++)
      {
         cur_count += portDataBins->egress_port[indx].hw_queue[queue_id].latency_hist[bin_idx];
         prev_count += prevPortDataBins->egress_port[indx].hw_queue[queue_id].latency_hist[bin_idx];
      }

      if (prev_count)
      {
         delta = cur_count - prev_count;

         memcpy(prevPortDataBins->egress_port[indx].hw_queue[queue_id].latency_hist, portDataBins->egress_port[indx].hw_queue[queue_id].latency_hist, sizeof(uint64_t) * BAS_RDPA_HISTOGRAM_LENGTH);

         if (delta > thresh)
         {
            if (latency_event_sent[indx][queue_id] == 0)
            {
               BAS_ObjectHandle info = NULL;
               BAS_MessageHandle message = NULL;

               info = BAS_Object_Create();

               if (info != NULL)
               {
                  BAS_Object_AddString(info, "port", portDataBins->egress_port[indx].name);
                  BAS_Object_AddUint32(info, "queue_id",  queue_id);
                  BAS_Object_AddUint32(info, "rate(%)",  delta);

                  message = BAS_Message_Create();
                  BAS_Message_SetVersion(message, RDPA_EVENT_VERSION);
                  BAS_Message_SetName(message, BQUICK_HIGH_LATENCY_ALM);
                  BAS_Message_SetData(message, info);
                  BAS_Service_SendEvent(g_rdpaClient, g_rdpaService, message);

                  latency_event_sent[indx][queue_id] = 1;
               }
            }
         }
         else if (delta == 0)
         {
            /* if latency back to normal, re-trigger */
            latency_event_sent[indx][queue_id] = 0;
         }
      }
      else
      {
         memcpy(prevPortDataBins->egress_port[indx].hw_queue[queue_id].latency_hist, portDataBins->egress_port[indx].hw_queue[queue_id].latency_hist, sizeof(uint64_t) * BAS_RDPA_HISTOGRAM_LENGTH);
      }
   }
}

static void checkDropRate(int indx, uint32_t thresh, uint32_t sensitivity)
{
    int queue_id, bin_idx;
    uint64_t cur_count, prev_count, delta = 0;

    for (queue_id = 0; queue_id < BAS_RDPA_MAX_NUM_QUEUES; queue_id++)
    {
        cur_count = 0;
        prev_count = 0;

        for ( bin_idx = BAS_RDPA_HISTOGRAM_LENGTH - sensitivity; bin_idx < BAS_RDPA_HISTOGRAM_LENGTH; bin_idx++)
        {
            cur_count += portDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist[bin_idx];
            prev_count += prevPortDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist[bin_idx];
        }

        if (prev_count)
        {
            delta = cur_count - prev_count;

            memcpy(prevPortDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist, portDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist, sizeof(uint64_t) * BAS_RDPA_HISTOGRAM_LENGTH);

            if (delta > thresh)
            {
                if (drop_rate_event_sent[indx][queue_id] == 0)
                {
                     BAS_ObjectHandle info = NULL;
                     BAS_MessageHandle message = NULL;

                     info = BAS_Object_Create();

                     if (info != NULL)
                     {
                        BAS_Object_AddString(info, "port", portDataBins->egress_port[indx].name);
                        BAS_Object_AddUint32(info, "queue_id",  queue_id);
                        BAS_Object_AddUint32(info, "rate(%)",  delta);

                        message = BAS_Message_Create();
                        BAS_Message_SetVersion(message, RDPA_EVENT_VERSION);
                        BAS_Message_SetName(message, BQUICK_HIGH_DROP_RATE_ALM);
                        BAS_Message_SetData(message, info);
                        BAS_Service_SendEvent(g_rdpaClient, g_rdpaService, message);

                        drop_rate_event_sent[indx][queue_id] = 1;
                     }
                }
            }
            else if (delta == 0)
            {
                /* if drop rate back to normal, re-trigger */
                drop_rate_event_sent[indx][queue_id] = 0;
            }
        }
        else
        {
            memcpy(prevPortDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist, portDataBins->egress_port[indx].hw_queue[queue_id].discard_rate_hist, sizeof(uint64_t) * BAS_RDPA_HISTOGRAM_LENGTH);
        }
    }
}

static void onLatencyAlmTimer(BAS_Timer timer)
{
   UNUSED(timer);

   int rc = 0;
   int32_t i = 0, latencyThreshold, latencySensitivity;

   rc = BAS_Events_GetParamNumber(g_rdpaClient, BQUICK_HIGH_LATENCY_ALM,  "threshold", &latencyThreshold);
   if ( rc )
   {
      latencyThreshold = 10;
   }

   rc = BAS_Events_GetParamNumber(g_rdpaClient, BQUICK_HIGH_LATENCY_ALM,  "sensitivity", &latencySensitivity);
   if ( rc )
   {
      latencySensitivity = 2;
   }

   if (latencySensitivity > BAS_RDPA_HISTOGRAM_LENGTH)
   {
      latencySensitivity = BAS_RDPA_HISTOGRAM_LENGTH;
   }

   for (i = 0; i < BAS_RDPA_MAX_NUM_PORTS; i++)
   {
      checkLatency(i, latencyThreshold, latencySensitivity);
   }
}

static void onDropRateAlmTimer(BAS_Timer timer)
{
   UNUSED(timer);

   int rc = 0;
   int32_t i = 0, dropThreshold, dropSensitivity;

   rc = BAS_Events_GetParamNumber(g_rdpaClient, BQUICK_HIGH_DROP_RATE_ALM,  "threshold", &dropThreshold);
   if ( rc )
   {
      dropThreshold = 10;
   }

   rc = BAS_Events_GetParamNumber(g_rdpaClient, BQUICK_HIGH_DROP_RATE_ALM,  "sensitivity", &dropSensitivity);
   if ( rc )
   {
      dropSensitivity = 2;
   }

   if (dropSensitivity > BAS_RDPA_HISTOGRAM_LENGTH)
   {
      dropSensitivity = BAS_RDPA_HISTOGRAM_LENGTH;
   }

   for (i = 0; i < BAS_RDPA_MAX_NUM_PORTS; i++)
   {
      checkDropRate(i, dropThreshold, dropSensitivity);
   }
}

static void onFragRateAlmTimer(BAS_Timer timer)
{
   UNUSED(timer);
   //BAS_Events_GetParamNumber

   bdmf_object_handle rdpa_cpu_obj = 0;
   int rc = 0;
   int32_t i = 0, fragThreshold;
   uint64_t delta = 0;
   bdmf_number cur_ip_frag_packets = 0;
   static bdmf_number prev_ip_frag_packets[rdpa_cpu_port__num_of] = {};

   rdpa_cpu_reason_index_t reason_index = {};

   rc = BAS_Events_GetParamNumber(g_rdpaClient, BQUICK_HIGH_FRAG_RATE_ALM,  "threshold", &fragThreshold);
   if ( rc )
   {
      fragThreshold = 10;
   }

   for (i = rdpa_cpu_port_first; i < rdpa_cpu_port__num_of; i++)
   {
      if (!rdpa_cpu_get(i, &rdpa_cpu_obj))
      {
         reason_index.reason = rdpa_cpu_rx_reason_ip_frag;
         rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cur_ip_frag_packets);

         delta = cur_ip_frag_packets - prev_ip_frag_packets[i];

         if (prev_ip_frag_packets[i])
         {
            prev_ip_frag_packets[i] = cur_ip_frag_packets;

            if (delta > fragThreshold)
            {
               if (frag_rate_event_sent == 0)
               {
                  BAS_ObjectHandle info = NULL;
                  BAS_MessageHandle message = NULL;

                  info = BAS_Object_Create();

                  if (info != NULL)
                  {
                     BAS_Object_AddUint64(info, "fragmented packets",  delta);

                     frag_rate_event_sent = 1;

                     message = BAS_Message_Create();
                     BAS_Message_SetVersion(message, RDPA_EVENT_VERSION);
                     BAS_Message_SetName(message, BQUICK_HIGH_FRAG_RATE_ALM);
                     BAS_Message_SetData(message, info);
                     BAS_Service_SendEvent(g_rdpaClient, g_rdpaService, message);
                  }
               }
            }
            else if (delta == 0)
            {
              /* if frag rate back to normal, re-trigger */
              frag_rate_event_sent = 0;
            }
         }
         else
         {
             prev_ip_frag_packets[i] = cur_ip_frag_packets;
         }
         bdmf_put(rdpa_cpu_obj);
      }
   }
}


#if defined(XRDP) || defined(BCM_XRDP)

static int rdpa_GetDropCounters(RdpaDdosCounters_t *DdosCounters)
{
   bdmf_object_handle rdpa_sys_obj = 0;
   rdpa_system_stat_t rdpa_system_stat;

   int rc = 0;

   memset(&rdpa_system_stat, 0, sizeof(rdpa_system_stat));
   rc = rdpa_system_get(&rdpa_sys_obj);
   rc = rc ? rc: rdpa_system_stat_get(rdpa_sys_obj, &rdpa_system_stat);

   if (rc)
   {
      BAS_LOG_ERROR(("Get drop counters failed !\n"));
   }

   DdosCounters->dos_attack_mac_sa_eq_da = rdpa_system_stat.dos_attack.dos_attack_mac_sa_eq_da;
   DdosCounters->dos_attack_ip_land = rdpa_system_stat.dos_attack.dos_attack_ip_land;
   DdosCounters->dos_attack_tcp_blat = rdpa_system_stat.dos_attack.dos_attack_tcp_blat;
   DdosCounters->dos_attack_udp_blat = rdpa_system_stat.dos_attack.dos_attack_udp_blat;
   DdosCounters->dos_attack_tcp_nullscan = rdpa_system_stat.dos_attack.dos_attack_tcp_nullscan;
   DdosCounters->dos_attack_tcp_xmasscan = rdpa_system_stat.dos_attack.dos_attack_tcp_xmasscan;
   DdosCounters->dos_attack_tcp_synfinscan = rdpa_system_stat.dos_attack.dos_attack_tcp_synfinscan;
   DdosCounters->dos_attack_tcp_synerror = rdpa_system_stat.dos_attack.dos_attack_tcp_synerror;
   DdosCounters->dos_attack_tcp_shorthdr = rdpa_system_stat.dos_attack.dos_attack_tcp_shorthdr;
   DdosCounters->dos_attack_tcp_fragerror = rdpa_system_stat.dos_attack.dos_attack_tcp_fragerror;
   DdosCounters->dos_attack_icmpv4_fragment = rdpa_system_stat.dos_attack.dos_attack_icmpv4_fragment;
   DdosCounters->dos_attack_icmpv6_fragment = rdpa_system_stat.dos_attack.dos_attack_icmpv6_fragment;
   DdosCounters->dos_attack_icmpv4_longping = rdpa_system_stat.dos_attack.dos_attack_icmpv4_longping;
   DdosCounters->dos_attack_icmpv6_longping = rdpa_system_stat.dos_attack.dos_attack_icmpv6_longping;

   return rc;
}


static void onDdosAlmTimer(BAS_Timer timer)
{
   UNUSED(timer);

   RdpaDdosCounters_t  curDdosCounters;

   rdpa_GetDropCounters(&curDdosCounters);

   if (memcmp(&ddosCounters, &curDdosCounters, sizeof(ddosCounters)))
   {
      /* there was a change in counters */
      BAS_ObjectHandle info = NULL;
      BAS_MessageHandle message = NULL;

      info = BAS_Object_Create();

      if (info != NULL)
      {
         BAS_Object_AddUint32(info, "macSaEqDa",  curDdosCounters.dos_attack_mac_sa_eq_da);
         BAS_Object_AddUint32(info, "ipLand",  curDdosCounters.dos_attack_ip_land);
         BAS_Object_AddUint32(info, "tcpBlat",  curDdosCounters.dos_attack_tcp_blat);
         BAS_Object_AddUint32(info, "udpBlat",  curDdosCounters.dos_attack_udp_blat);
         BAS_Object_AddUint32(info, "tcpNullscan",  curDdosCounters.dos_attack_tcp_nullscan);
         BAS_Object_AddUint32(info, "tcpXmasscan",  curDdosCounters.dos_attack_tcp_xmasscan);
         BAS_Object_AddUint32(info, "tcpSynfinscan",  curDdosCounters.dos_attack_tcp_synfinscan);
         BAS_Object_AddUint32(info, "tcpSynerror",  curDdosCounters.dos_attack_tcp_synerror);
         BAS_Object_AddUint32(info, "tcpShorthdr",  curDdosCounters.dos_attack_tcp_shorthdr);
         BAS_Object_AddUint32(info, "tcpFragerror",  curDdosCounters.dos_attack_tcp_fragerror);
         BAS_Object_AddUint32(info, "icmpv4Fragment",  curDdosCounters.dos_attack_icmpv4_fragment);
         BAS_Object_AddUint32(info, "icmpv6Fragment",  curDdosCounters.dos_attack_icmpv6_fragment);
         BAS_Object_AddUint32(info, "icmpv4Longping",  curDdosCounters.dos_attack_icmpv4_longping);
         BAS_Object_AddUint32(info, "icmpv6Longping",  curDdosCounters.dos_attack_icmpv6_longping);

         message = BAS_Message_Create();
         BAS_Message_SetVersion(message, RDPA_EVENT_VERSION);
         BAS_Message_SetName(message, BQUICK_DDOS_ATTACK_ALM);
         BAS_Message_SetData(message, info);
         BAS_Service_SendEvent(g_rdpaClient, g_rdpaService, message);
      }

      memcpy(&ddosCounters, &curDdosCounters, sizeof(ddosCounters));
   }
}

#endif

static DLIST_HEAD(g_dpEventList);
#define RUNNER_MODULE "Runner"
static bool isSanityEventInList(BasDpEvent *pTmpDpEvent)
{
   BasDpEvent *pDpEvent = NULL;

   dlist_for_each_entry(pDpEvent, &g_dpEventList, dlist)
   {
      if ((!strcmp(pDpEvent->submodule, pTmpDpEvent->submodule)) &&
          (!strcmp(pDpEvent->content, pTmpDpEvent->content)))
      {
         pDpEvent->status = TRUE;
         return TRUE;
      }
   }
   return FALSE;
}

static char* trimString(char* str)
{
   char* start = str;
   char* end;

   if (str == NULL || *str == '\0')
   {
      return str;
   }

   while (*start != '\0' &&
      (isspace((unsigned char)*start) || !isprint((unsigned char)*start)))
   {
      start++;
   }

   if (*start == '\0')
   {
      *str = '\0';
      return str;
   }

   end = str + strlen(str) - 1;
   while (end >= start &&
      (isspace((unsigned char)*end) || !isprint((unsigned char)*end)))
   {
      end--;
   }

   *(end + 1) = '\0';
   if (str != start)
   {
      memmove(str, start, strlen(start) + 1);
   }

   return str;
}

static void checkSanity()
{
   FILE *fp = NULL;
   char *line = NULL;
   size_t len = 0;
   ssize_t nread;
   const char *delim = ":";
   char *token;
   char *saveptr;
   BasDpEvent tmpDpEvent;
   BasDpEvent *pTmpDpEvent = NULL;
   BasDpEvent *pDpEvent = NULL;

   fp = popen("bs /d/y/s", "r");
   if (NULL == fp)
   {
      BAS_LOG_ERROR(("get rdpa sanity failed!\n"));
      goto exit;
   }

   pTmpDpEvent = &tmpDpEvent;
   while ((nread = getline(&line, &len, fp)) != -1)
   {
      memset(&tmpDpEvent, 0, sizeof(BasDpEvent));
      saveptr = NULL;

      token = strtok_r(line, delim, &saveptr);
      if (token == NULL)
         continue;
      strncpy(pTmpDpEvent->severity, trimString(token), BAS_SANITY_SEVERITY_LEN);

      token = strtok_r(NULL, delim, &saveptr);
      if (token == NULL)
         continue;
      strncpy(pTmpDpEvent->submodule, trimString(token), BAS_SANITY_SUBMODULE_LEN);

      token = strtok_r(NULL, delim, &saveptr);
      if (token == NULL)
         continue;
      strncpy(pTmpDpEvent->content, trimString(token), BAS_SANITY_CONTENT_LEN);

      if (!isSanityEventInList(pTmpDpEvent))
      {
         pDpEvent = (BasDpEvent *)malloc(sizeof(BasDpEvent));
         memcpy(pDpEvent, pTmpDpEvent, sizeof(*pDpEvent));
         strncpy(pDpEvent->module, RUNNER_MODULE, BAS_SANITY_MODULE_LEN);
         pDpEvent->status = TRUE;
         pDpEvent->reported = FALSE;
         dlist_append(&pDpEvent->dlist, &g_dpEventList);
      }
   }

   free(line);
   pclose(fp);

exit:
   return;
}

static void sendSanityEventMsg(BasDpEvent *pDpEvent)
{
   BAS_ObjectHandle info = NULL;
   BAS_MessageHandle message = NULL;

   info = BAS_Object_Create();
   if (!info)
      goto exit;
      
   BAS_Object_AddString(info, "module",  pDpEvent->module);
   BAS_Object_AddString(info, "submodule",  pDpEvent->submodule);
   BAS_Object_AddString(info, "severity",  pDpEvent->severity);
   BAS_Object_AddString(info, "content",  pDpEvent->content);
   if (!pDpEvent->reported)
   {
      BAS_Object_AddString(info, "status",  "on");
      pDpEvent->reported = TRUE;
   }
   else if (!pDpEvent->status)
      BAS_Object_AddString(info, "status",  "off");

   message = BAS_Message_Create();
   BAS_Message_SetVersion(message, RDPA_EVENT_VERSION);
   BAS_Message_SetName(message, BQUICK_SANITY_EVENT_ALM);
   BAS_Message_SetData(message, info);
   BAS_Service_SendEvent(g_rdpaClient, g_rdpaService, message);

exit:
   return;
}

static void onSanityTimer(BAS_Timer timer)
{
   UNUSED(timer);
   BasDpEvent *pDpEvent = NULL;
   DlistNode *tmp, *tmpNext;

   // update the status for this run
   dlist_for_each_entry(pDpEvent, &g_dpEventList, dlist)
   {
       pDpEvent->status = FALSE;
   }

   // get data
   checkSanity();

   // update the list
   tmp = g_dpEventList.next;
   while (tmp != &g_dpEventList)
   {
      tmpNext = tmp->next;
      pDpEvent = dlist_entry(tmp, BasDpEvent, dlist);
      BAS_LOG_TRACE(("pDpEvent %px: submodule %s content %s pDpEvent->reported %s pDpEvent->status %s\n", pDpEvent,
         pDpEvent->submodule, pDpEvent->content, pDpEvent->reported?"TRUE":"FALSE", pDpEvent->status?"TRUE":"FALSE"));

      if (!pDpEvent->reported)
      {
          sendSanityEventMsg(pDpEvent);
      }

      // not there anymore in the current run, cleanup
      if (!pDpEvent->status)
      {
         sendSanityEventMsg(pDpEvent);
         dlist_unlink(tmp);
         free(tmp);
      }
      tmp = tmpNext;
   }

   return;
}

void startProcessingRdpaStatus(BAS_EventLoop loop)
{
   UNUSED(loop);

   /* Try to disable timers in case re-started/reconfigured */
   stopProcessingRdpaStatus(loop);

   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_STAT_TIMER))
   {
      if (!_timer)
      {
         _timer = BAS_EventLoop_StartTimer(loop, onHistStatTimer,
                                          TIMER_PERIOD, TIMER_PERIOD, NULL);
      }
   }

   #if defined(XRDP) || defined(BCM_XRDP)
   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_DDOS_ATTACK_ALM))
   {
      if (!_timer_ddos)
      {
         _timer_ddos = BAS_EventLoop_StartTimer(loop, onDdosAlmTimer,
                                       TIMER_PERIOD*100, TIMER_PERIOD*100, NULL);
      }
   }
   #endif

   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_HIGH_LATENCY_ALM))
   {
      if (!_timer_latency)
      {
         _timer_latency = BAS_EventLoop_StartTimer(loop, onLatencyAlmTimer,
                                       TIMER_PERIOD*100, TIMER_PERIOD*100, NULL);
      }
   }

   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_HIGH_DROP_RATE_ALM))
   {
      if (!_timer_drop_rate)
      {
         _timer_drop_rate = BAS_EventLoop_StartTimer(loop, onDropRateAlmTimer,
                                       TIMER_PERIOD*100, TIMER_PERIOD*100, NULL);
      }
   }

   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_HIGH_FRAG_RATE_ALM))
   {
      if (!_timer_frag_rate)
      {
         _timer_frag_rate = BAS_EventLoop_StartTimer(loop, onFragRateAlmTimer,
                                       TIMER_PERIOD*100, TIMER_PERIOD*100, NULL);
      }
   }

   if (BAS_Events_GetEnabled(g_rdpaClient, BQUICK_SANITY_EVENT_ALM))
   {
      if (!_timer_sanity)
      {
         _timer_sanity = BAS_EventLoop_StartTimer(loop, onSanityTimer,
                                       TIMER_PERIOD*200, TIMER_PERIOD*200, NULL);
      }
   }

}

void stopProcessingRdpaStatus(BAS_EventLoop loop)
{
   UNUSED(loop);

   if (_timer)
   {
      BAS_EventLoop_StopTimer(loop, _timer);
      _timer = NULL;
   }

   #if defined(XRDP) || defined(BCM_XRDP)
   if (_timer_ddos)
   {
      BAS_EventLoop_StopTimer(loop, _timer_ddos);
      _timer_ddos = NULL;
   }
   #endif

   if (_timer_latency)
   {
      BAS_EventLoop_StopTimer(loop, _timer_latency);
      _timer_latency = NULL;
   }

   if (_timer_drop_rate)
   {
      BAS_EventLoop_StopTimer(loop, _timer_drop_rate);
      _timer_drop_rate = NULL;
   }

   if (_timer_frag_rate)
   {
      BAS_EventLoop_StopTimer(loop, _timer_frag_rate);
      _timer_frag_rate = NULL;
   }

   if (_timer_sanity)
   {
      BAS_EventLoop_StopTimer(loop, _timer_sanity);
      _timer_sanity = NULL;
   }

}
