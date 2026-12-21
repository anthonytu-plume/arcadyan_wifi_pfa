/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#include <errno.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bcm_ulog.h"
#include "cms_util.h"
#include "lcm.h"

#include "database.h"

static sqlite3 *rg_db = NULL;

/* These are the anomaly history tables (see database.h) for basd and clients in the rg db.
 * Add new app name and anomaly history table name of app into this array to save the history in db
 */
rg_app_anomaly_tbl_name_t anomaly_tables[] =
{
   {RG_TBL_NAME_BASD, RG_TBL_NAME_BASD_ANOMALY},
   {RG_NAME_BAS_CLIENT_RGCLIENT, RG_TBL_NAME_BAS_RGCLIENT_ANOMALY},
   {RG_NAME_BAS_CLIENT_RG, RG_TBL_NAME_BAS_RG_ANOMALY},
   {RG_NAME_BAS_CLIENT_RDS, RG_TBL_NAME_BAS_RDS_ANOMALY},
   {RG_NAME_BAS_CLIENT_OPENPLAT, RG_TBL_NAME_BAS_OPENPLAT_ANOMALY},
   {RG_NAME_BAS_CLIENT_TR471, RG_TBL_NAME_BAS_TR471_ANOMALY},
   { "", "" }
};

static int rgDb_getTableNumberOfEntries(const char *tblName)
{
    int rows = 0;
    char sql[256] = {0};
    sqlite3_stmt *res = NULL;

    snprintf(sql, sizeof(sql), "SELECT COUNT(*) FROM %s;", tblName);

    int rc = sqlite3_prepare_v2(rg_db, sql, -1, &res, 0);    

    if (rc != SQLITE_OK)
    {
        bcmuLog_error("Failed to fetch data: %s\n", sqlite3_errmsg(rg_db));
        return rows;
    }

    for (rc = sqlite3_step(res);
         rc == SQLITE_ROW;
         rc = sqlite3_step(res))
    {
        rows = sqlite3_column_int(res, 0);
    }

    sqlite3_finalize(res);
    
    return rows;
}

BcmRet createDefaultAnomalyTbl(const char *tblName)
{
    BcmRet ret = BCMRET_SUCCESS;
    char sql[2048] = {0};
    int rc;
    char *err_msg = NULL;
    
    snprintf(sql, sizeof(sql),
             "CREATE TABLE IF NOT EXISTS %s (\
RowIdx INTEGER PRIMARY KEY,                  \
Name TEXT, \
Status TEXT,                                 \
LastChange TEXT,                             \
StatusChangeReason TEXT                      \
);", tblName);

    rc = sqlite3_exec(rg_db, sql, 0, 0, &err_msg);

    if (rc != SQLITE_OK )
    {
        bcmuLog_error("Failed to create %s table\n", tblName);
        bcmuLog_error("SQL error: %s\n", err_msg);
        sqlite3_free(err_msg);
        ret = BCMRET_INTERNAL_ERROR;
    }
    else
    {
        bcmuLog_debug("%s table created successfully\n", tblName);
    }
    return ret;
}

BcmRet rgDb_init(void)
{
    BcmRet ret = BCMRET_SUCCESS;
    char *err_msg = 0;
    int index = 0;

    if (mkdir(LCM_DIR, 0755) && (errno != EEXIST))
    {
        bcmuLog_error("  Warning: Failed to make work dir %s. errno=%d\n",
                      LCM_DIR, errno);
        return ret;
    }

    int rc = sqlite3_open(RG_DB_NAME, &rg_db);

    if (rc != SQLITE_OK)
    {
        bcmuLog_error("Cannot open database: %s\n", sqlite3_errmsg(rg_db));
        sqlite3_close(rg_db);
        
        return BCMRET_OPEN_FILE_ERROR;
    }

    /* this create the frame work of the anomaly history tables */       
    while (strlen(anomaly_tables[index].appName) > 0)
    {
       if (createDefaultAnomalyTbl(anomaly_tables[index].anomalyTblName) != SQLITE_OK)
       {
          bcmuLog_error("Failed to create %s table\n", anomaly_tables[index].anomalyTblName);
          bcmuLog_error("SQL error: %s\n", err_msg);
          sqlite3_free(err_msg);
          goto out;
       }
       else
       {
          bcmuLog_debug("%s table created successfully\n", anomaly_tables[index].anomalyTblName);
       }
       index++;
    }
    //test_rg_database();

out:
    return ret;
}

BcmRet rgDb_clean(void)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (rg_db != NULL)
        sqlite3_close(rg_db);

    return ret;
}

BcmRet rgDb_updateAnomalyEntry(const rg_app_status_entry_t *entry)
{
   BcmRet ret = BCMRET_SUCCESS;
   char *err_msg = 0;
   char sql[1024*2] = {0};

   snprintf(sql, sizeof(sql),
                   "UPDATE %s SET \
RowIdx=%d, Name='%s', Status='%s', StatusChangeReason='%s'\
        WHERE LastChange='%s';",
            entry->name, entry->rowIdx, entry->name, entry->status,
            entry->statusChangeReason, entry->lastChange);

   int rc = sqlite3_exec(rg_db, sql, 0, 0, &err_msg);

   if (rc != SQLITE_OK )
   {
      bcmuLog_error("Failed to update anomaly entry at rowIdx %d for %s\n",
                    entry->rowIdx,entry->name);
      bcmuLog_error("SQL error: %s\n", err_msg);
      sqlite3_free(err_msg);
      ret = BCMRET_INTERNAL_ERROR;
   }
   else
   {
      bcmuLog_debug("%s anomaly entry is updated successfully at rowIdx %d\n",
                    entry->name,entry->rowIdx);
   }

   return ret;
}

BcmRet rgDb_addAnomalyEntry(rg_app_status_entry_t *entry, int *rowIdx)
{
    BcmRet ret = BCMRET_SUCCESS;
    int rc = 0;
    int numberOfEntries = 0;
    char *err_msg = 0;
    char sql[1024*2] = {0};

    numberOfEntries = rgDb_getTableNumberOfEntries(entry->name);
    if (numberOfEntries == RG_ANOMALY_ENTRIES_MAX)
    {
        snprintf(sql, sizeof(sql),
                 "DELETE FROM %s WHERE RowIdx IN (SELECT RowIdx FROM %s LIMIT 1);",
                 entry->name, entry->name);
        rc = sqlite3_exec(rg_db, sql, 0, 0, &err_msg);

        if (rc != SQLITE_OK )
        {
           bcmuLog_error("Failed to delete the top Anomaly entry of %s\n",entry->name);
           bcmuLog_error("SQL error: %s\n", err_msg);
           sqlite3_free(err_msg);
           *rowIdx = RG_INVALID_ROW_IDX;
           return BCMRET_INTERNAL_ERROR;
        }
    }

    snprintf(sql, sizeof(sql),
       "INSERT INTO %s (\
Name, Status, LastChange, StatusChangeReason) \
        VALUES (\
'%s','%s','%s','%s');",
             entry->name, entry->name, entry->status, entry->lastChange,
entry->statusChangeReason);

    rc = sqlite3_exec(rg_db, sql, 0, 0, &err_msg);

    if (rc != SQLITE_OK )
    {
       bcmuLog_error("Failed to add anomaly entry to table %s\n",entry->name);
       bcmuLog_error("SQL error: %s\n", err_msg);
       sqlite3_free(err_msg);
       *rowIdx = RG_INVALID_ROW_IDX;
       ret = BCMRET_INTERNAL_ERROR;
    }
    else
    {
       *rowIdx = sqlite3_last_insert_rowid(rg_db);
       entry->rowIdx = *rowIdx;
       ret = rgDb_updateAnomalyEntry(entry);
       bcmuLog_debug("%s anomaly entry is added successfully at rowIdx %d\n",
                     entry->name,*rowIdx);
    }

    return ret;
}

static BcmRet rgDb_fillEntry(sqlite3_stmt *res, rg_app_status_entry_t *entry)
{
    BcmRet ret = BCMRET_SUCCESS;

    entry->rowIdx = sqlite3_column_int(res, 0);
    strncpy(entry->name, (char *)sqlite3_column_text(res, 1), 32);
    strncpy(entry->status, (char *)sqlite3_column_text(res, 2), 32);
    strncpy(entry->lastChange, (char *)sqlite3_column_text(res, 3), 64);
    strncpy(entry->statusChangeReason, (char *)sqlite3_column_text(res, 4), 64);

    return ret;
}

static BcmRet rgDb_getTable(const char *tblName, void *tbl, int numberOfEntries)
{
    BcmRet ret = BCMRET_SUCCESS;
    char sql[1024] = {0};
    sqlite3_stmt *res = NULL;

    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY RowIdx DESC;", tblName);

    int rc = sqlite3_prepare_v2(rg_db, sql, -1, &res, 0);    

    if (rc != SQLITE_OK)
    {
        bcmuLog_error("Failed to fetch data: %s\n", sqlite3_errmsg(rg_db));
        return BCMRET_INTERNAL_ERROR;
    }
    rg_app_status_entry_t *anomaly = (rg_app_status_entry_t *)tbl;

    for (int i = 0, rc = sqlite3_step(res);
         i < numberOfEntries && rc == SQLITE_ROW && anomaly != NULL;
         rc = sqlite3_step(res), i++, anomaly++)
    {
       rgDb_fillEntry(res, (void *)anomaly);
    }
    sqlite3_finalize(res);
    
    return ret;
}

BcmRet rgDb_getAnomalyTable(const char *tblName, rg_app_status_entry_t **tbl, int *numberOfEntries)
{
    BcmRet ret = BCMRET_SUCCESS;
    int rows = 0;

    rows = rgDb_getTableNumberOfEntries(tblName);
    *numberOfEntries = rows;
    if (rows == 0)
    {
       return ret;
    }

    *tbl = (rg_app_status_entry_t *)calloc(rows, sizeof(rg_app_status_entry_t));

    if (tbl != NULL)
    {
        ret = rgDb_getTable(tblName, (void *)*tbl, rows);
    }
    else
    {
        bcmuLog_error("Cannot allocate memory for basd anomoly table\n");
        ret = BCMRET_SW_MODULE_SYSTEM_RESOURCE_EXCEEDED;
    }
    return ret;
}

