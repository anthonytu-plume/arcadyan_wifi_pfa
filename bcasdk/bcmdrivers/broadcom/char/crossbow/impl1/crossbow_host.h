/*
  <:copyright-BRCM:2025:proprietary:standard

  Copyright (c) 2025 Broadcom 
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
*
* File Name  : crossbow_host.h
*
* Description: Management of Host MAC Addresses
*
*******************************************************************************
*/

#ifndef __CROSSBOW_HOST_H_INCLUDED__
#define __CROSSBOW_HOST_H_INCLUDED__

typedef enum {
    CROSSBOW_HOST_OK                                        = 0,
    CROSSBOW_HOST_ERROR_NOENT                               = 1,
    CROSSBOW_HOST_ERROR_NORES                               = 2,
    CROSSBOW_HOST_ERROR_ENTRY_EXISTS                        = 3,
    CROSSBOW_HOST_ERROR_HOST_MAC_INVALID                    = 4,
    CROSSBOW_HOST_ERROR_HOST_MAC_ADDR_TABLE_INDEX_INVALID   = 5,
    CROSSBOW_HOST_ERROR_HOST_DEV_TABLE_INDEX_INVALID        = 6,
    CROSSBOW_HOST_ERROR_MAX
} crossbow_host_ret_t;

#define CROSSBOW_HOST_MAC_ADDR_TABLE_SIZE      64


int crossbow_add_host_mac(char *mac_p);

int crossbow_del_host_mac(char *mac_p);

int crossbow_host_mode_set(crossbow_mode_t mode);

void crossbow_host_mode_get(crossbow_mode_t *mode_p);

void crossbow_host_info_dump(struct seq_file *s);

int __init crossbow_host_construct(void);

void __exit crossbow_host_destruct(void);

#endif  /* __CROSSBOW_HOST_H_INCLUDED__ */
