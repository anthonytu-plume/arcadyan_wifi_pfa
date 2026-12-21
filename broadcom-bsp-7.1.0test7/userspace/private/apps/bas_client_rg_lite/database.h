/*
 * <:copyright-BRCM:2025:proprietary:standard
 * 
 *    Copyright (c) 2025 Broadcom 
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
 *:>
 */

#ifndef RG_DATABASE_H
#define RG_DATABASE_H

#include "bcm_retcodes.h"
#include "cms_params_modsw.h"
#include "lcm.h"

#define LCM_DIR                 CMS_DATA_STORAGE_DIR"/lcm"
#define RG_DB_NAME              LCM_DIR"/rg.db"
#define RG_INVALID_ROW_IDX      -1
#define RG_ANOMALY_ENTRIES_MAX   5

#define RG_TBL_NAME_BASD                 "basd"
#define RG_TBL_NAME_BASD_ANOMALY         "basd_anomaly"
#define RG_TBL_NAME_BAS_RGCLIENT_ANOMALY "rgclient_anomaly"
#define RG_TBL_NAME_BAS_RG_ANOMALY       "rg_anomaly"
#define RG_TBL_NAME_BAS_RDS_ANOMALY      "rds_anomaly"
#define RG_TBL_NAME_BAS_OPENPLAT_ANOMALY "openplat_anomaly"
#define RG_TBL_NAME_BAS_TR471_ANOMALY    "tr471_anomaly"

#define RG_NAME_BAS_CLIENT_RGCLIENT      "rgclient"
#define RG_NAME_BAS_CLIENT_RG            "rg"
#define RG_NAME_BAS_CLIENT_RDS           "rds"
#define RG_NAME_BAS_CLIENT_OPENPLAT      "openplat"
#define RG_NAME_BAS_CLIENT_TR471         "tr471"

/* this entry is used in anomaly tables and status tables */
typedef struct rg_app_status_entry_t
{
    int  rowIdx;  /* only appliable for sqlite db of anomaly history */
    char name[32];
    char status[32];
    char lastChange[64];
    char statusChangeReason[64];
} rg_app_status_entry_t;

typedef struct rg_app_anomaly_tbl_name_t
{
    char appName[32];
    char anomalyTblName[32];
} rg_app_anomaly_tbl_name_t;



/** rgDb_init.
 * This API function opens the database, and creates frame work status tables for
 * basd and all the clients defined above
 *
 * @param none.
 * @return SUCCESS or one of the following fault codes:
 *         OPEN_FILE_ERROR, INTERNAL_ERROR.
 */
BcmRet rgDb_init(void);

/** rgDb_clean.
 * This API function closes the database.
 *
 * @param none.
 * @return SUCCESS or one of the following fault codes:
 *         INTERNAL_ERROR.
 */
BcmRet rgDb_clean(void);

/** rgDb_getAnomalyTable
 * return the table (given tblName) of entry and numberOfEntries 
 *
 * @param tblName - name of queried table
 * @param **tbl - pointer to table entries - this is allocated in this routine, caller free the table
 * @param *numOfEntries - point to int to receive the number of entry in the returned tabled
 * @return BcmRet, error is BCMRET_SW_MODULE_SYSTEM_RESOURCE_EXCEEDED if fail to allocate the table.  
 */
BcmRet rgDb_getAnomalyTable(const char *tblName, rg_app_status_entry_t **tbl, int *numberOfEntries);

/** rgDb_addAnomalyTable
 * add the entry into the anomaly table, row index of entry in table is returned 
 *
 * @param *status entry  - the pointer to the status entry to add to the anomaly table
 * @param *rowIdx - pointer to int to receive the rowIdx of the added entry in the table
 * @return BcmRet, error is BCMRET_INTERNAL_ERROR is fail to add
 */
BcmRet rgDb_addAnomalyEntry(rg_app_status_entry_t *entry, int *rowIdx);

#endif /* RG_DATABASE_H */
