/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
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
*********************************************************************/

#include "bas.h"
#include "bas_client.h"
#include "bas_wldataelm.h"
#include <wde_mdm2json.h>

#include "cms_log.h"

#include <cms.h>
#include <cms_core.h>
#include <cms_log.h>
#include <cms_msg.h>
#include <cms_util.h>
#include <demap.h>

#define RET_OK   (1)
#define RET_NOT_FOUND   (2)
#define RET_FAIL (0)
enum { LOCK_TIMEOUT = 5000 };

int CmsDM_dump_DataELM(char **buf, int *len);

const char example_json_str[] ="{}";

void wldataelm_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
    BAS_Message_SetVersion(resp, WLDATAELM_TELEMETRY_VERSION);

    // use helper functions to get platform info
    unsigned long long uptimeMsec = 0;
    BAS_Utsname uts;
    BAS_Uname(&uts);
    BAS_GetUptime(&uptimeMsec);
    char * j_string = NULL;
    BAS_ObjectHandle myroot = NULL;
#ifdef XML_TO_JSON
    char* cfgbuf = NULL;
    int cfgbuf_len = 0;
#endif

#if defined(USE_DEMAP)
    json_object* jobj = demap_mdm_to_nfm(MDMOID_DEV2_DATA_ELM_NETWORK);
    j_string = (char *) json_object_to_json_string(jobj);
    //printf("JSON <%s>\n", j_string);

    // temporary to save the raw json data to /var for validation
    //json_object_to_file("/var/out.json", jobj);

    myroot = (BAS_ObjectHandle) BAS_Object_CreateFromJson(j_string, strlen(j_string));

    json_object_put(jobj);
#elif defined(XML_TO_JSON)
    json_object* jobj = json_object_new_object();
    // dump DE mdm(xml) into buffer
    CmsDM_dump_DataELM(&cfgbuf, &cfgbuf_len);

    // convert from xml format to json format
    wde_mdmToJson(cfgbuf, cfgbuf_len, jobj);
    cmsMem_free(cfgbuf);

    j_string = (char *) json_object_to_json_string(jobj);
    //printf("JSON <%s>\n", j_string);

    // temporary to save the raw json data to /var for validation
    //json_object_to_file("/var/out.json", jobj);

    myroot = (BAS_ObjectHandle) BAS_Object_CreateFromJson(j_string, strlen(j_string));

    json_object_put(jobj);
#else
    myroot = (BAS_ObjectHandle) BAS_Object_CreateFromJson(example_json_str, strlen(example_json_str));
#endif

    BAS_Message_SetData(resp, myroot);

#if 0
{
    char * d_string = NULL;
    //printf("JSON <%s>\n", j_string);

    d_string = BAS_Message_DumpOutput(resp);
    printf("#### %s:%d ##### msg:\n%s\n",__FUNCTION__,__LINE__,d_string);
    free(d_string);
}
#endif

}


#ifdef XML_TO_JSON

static int cmsDM_try_lock(UBOOL8 *locked_here)
{
    CmsRet cret;
    //assert(locked_here);

    if ((cret = cmsLck_acquireLockWithTimeout(LOCK_TIMEOUT)) == CMSRET_SUCCESS)
    {
        *locked_here = TRUE;
        return RET_OK;
    }
    else if (cret == CMSRET_WOULD_DEADLOCK)
    {
        /* We ignore CMSRET_WOULD_DEADLOCK,
         * assuming the calling thread already has cms lock.
         */
        *locked_here = FALSE;
        return RET_OK;
    }
    else
    {
        cmsLog_error("failed to get cms lock, error=%d", cret);
        cmsLck_dumpInfo();
        return RET_FAIL;
    }
}

static int cmsDM_try_unlock(UBOOL8 *locked_here)
{
    //assert(locked_here);
    if (*locked_here == TRUE)
    {
        cmsLck_releaseLock();
        *locked_here = FALSE;
    }

    return RET_OK;
}


int CmsDM_dump_DataELM(char **buf, int *len)
{
    int ret = RET_FAIL;
    CmsRet cret = CMSRET_SUCCESS;
    UBOOL8 locked = FALSE;
    MdmInfo mInfo;
    CmsMemStats memStats;
    UINT32 localBufLen = 0;
    char *tmpBuf = NULL;

    cmsLog_debug("Enter");

    if (RET_OK != cmsDM_try_lock(&locked))
        return ret;

    // Now get the local MDM.
    // Calculate the buffer for the local MDM.  It consists of 2 parts:
    // the MDM structure itself (mallocBegin - shmBegin) + dynamically allocated
    // shared mem (shmBytesAllocd).
    cmsMdm_getInfo(&mInfo);
    cmsMem_getStats(&memStats);
    localBufLen = ((UINT32)(mInfo.mallocBegin - mInfo.shmBegin)) + memStats.shmBytesAllocd;

    // string representation is bigger than binary, so multiply by 3
    localBufLen = localBufLen * 3;

    cmsLog_debug("allocating local %d bytes for MDM dump", localBufLen);
    tmpBuf = cmsMem_alloc(localBufLen, ALLOC_ZEROIZE);
    if (tmpBuf == NULL)
    {
        cmsLog_error("failed to allocate %d bytes", localBufLen);
        cmsDM_try_unlock(&locked);
        return CMSRET_RESOURCE_EXCEEDED;
    }

    cret = cmsMgm_writeObjectToBuf(MDMOID_DEV2_DATA_ELM_NETWORK, tmpBuf, &localBufLen);
    if (cret != CMSRET_SUCCESS)
    {
        cmsLog_error("read config failed, ret=%d", cret);
    }
    else
    {
        char *p;
        int i;

        //printf("%s", tmpBuf); //original xml data
        // clear the first line: "Dump Network in MDM\n"
        p = strstr(tmpBuf, "Dump Network in MDM");
        if (p != NULL)
        {
            //p = tmpBuf;
            for (i=0; p[i] != '\n'; i++)
            {
                p[i]=0x20;
            }
        }

        // clear the last line: 
        p = strstr(tmpBuf, "</DslCpeConfig>");
        if (p != NULL)
        {
            size_t l = strlen("</DslCpeConfig>");
            memset(p, 0x20, l);
        }

        //printf("%s", tmpBuf); //modified xml data

        *buf = tmpBuf;
        *len = cmsUtl_strlen(tmpBuf);
    }
    cmsDM_try_unlock(&locked);
    return ret;
}
#endif
