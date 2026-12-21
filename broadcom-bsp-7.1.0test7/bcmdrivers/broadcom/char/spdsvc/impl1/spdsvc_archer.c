/*
  <:copyright-BRCM:2022:proprietary:standard

     Copyright (c) 2022 Broadcom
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

/*
*******************************************************************************
* File Name  : spdsvc_archer.c
*
* Description: This file contains the Archer implementation of the
*              Broadcom Speed Service Driver.
*
*******************************************************************************
*/

#include <linux/netdevice.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include "spdsvc.h"
#include "spdsvc_tr471.h"
#include "bcm_archer_spdsvc.h"

/* No flow based TR471 Archer (Non Crossbow based platforms ) support yet */

int spdsvc_hw_tr471_generator_enable(void *param_p)
{
    return 0;
}

int spdsvc_hw_tr471_generator_disable(int connindex)
{
    return 0;
}

int spdsvc_hw_tr471_analyzer_enable(spdsvc_tuple_t *tuple_p, int connindex)
{
    return 0;
}

int spdsvc_hw_tr471_analyzer_disable(int connindex)
{
    return 0;
}

int spdsvc_hw_tr471_is_tx_in_progress(int connindex)
{
    return 0;
}

int spdsvc_hw_analyzer_enable(spdsvc_socket_t *socket_p)
{
    return 0;
}

int spdsvc_hw_analyzer_disable(void)
{
    return 0;
}

int spdsvc_hw_generator_enable(spdsvc_generator_t *generator_p)
{
    return 0;
}

int spdsvc_hw_generator_disable(void)
{
    return 0;
}

int spdsvc_hw_get_result(spdsvc_result_t *result_p)
{
    return 0;
}

int __init spdsvc_hw_construct(void)
{
    return 0;
}

void __exit spdsvc_hw_destruct(void)
{

}
