/*
  <:copyright-BRCM:2023:proprietary:standard

  Copyright (c) 2023 Broadcom 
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

#ifndef __ARCHER_TRACE_H__
#define __ARCHER_TRACE_H__

#define ARCHER_TRACE_ENTRY_MAX  (1 << 13)

typedef long archer_trace_time_t;

typedef struct {
    archer_trace_time_t time_ns;
    char *name;
    int val_0;
    int val_1;
    int val_2;
    int val_3;
} archer_trace_entry_t;

typedef struct {
    archer_trace_entry_t entry[ARCHER_TRACE_ENTRY_MAX];
    int wr_index;
    int rd_index;
    int count;
} archer_trace_t;

extern archer_trace_t archer_trace_g;

static inline void archer_trace_add(char *name, int val_0, int val_1,
                                    int val_2, int val_3)
{
    archer_trace_entry_t *entry_p =
        &archer_trace_g.entry[archer_trace_g.wr_index];

    entry_p->time_ns = archer_driver_get_time_ns();
    entry_p->name = name;
    entry_p->val_0 = val_0;
    entry_p->val_1 = val_1;
    entry_p->val_2 = val_2;
    entry_p->val_3 = val_3;

    if(++archer_trace_g.wr_index == ARCHER_TRACE_ENTRY_MAX)
    {
        archer_trace_g.wr_index = 0;
    }

    if(++archer_trace_g.count > ARCHER_TRACE_ENTRY_MAX)
    {
        if(++archer_trace_g.rd_index == ARCHER_TRACE_ENTRY_MAX)
        {
            archer_trace_g.rd_index = 0;
        }
    }
}

void archer_trace_dump(void);

void archer_trace_init(void);

#endif /* __ARCHER_TRACE_H__ */
