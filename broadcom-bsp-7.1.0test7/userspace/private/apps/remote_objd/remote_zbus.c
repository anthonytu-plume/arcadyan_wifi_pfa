/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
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
 *
 ************************************************************************/

#include "bdk_dbus.h"
#include <stdio.h>
#include <errno.h>

#include "bdk_dbus.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "cms_image.h"
#include "bcm_ulog.h"
#include "remote_zbus.h"
#include "remote_database.h"
#include "sys_directory_ns.h"
#include "bcm_zbus_intf.h"

extern char compName[32];

// Debug function for CMS_MSG_REMOTE_OBJ_NS_LOOKUP
void processNsLookup(const char *fullpath)
{
    SysdirNsNode *nsNodes;

    bcmuLog_debug("Entered:fullpath=%s", fullpath);

    if (IS_EMPTY_STRING(fullpath))
    {
        printf("No fullpath given, nothing to lookup\n");
        return;
    }

    nsNodes = sysdir_ns_lookup(fullpath);
    if (nsNodes != NULL)
    {
        SysdirNsNode *tmp = nsNodes;
        printf("Remote components for %s: (myCompName=%s)\n",
               fullpath, compName);
        while (tmp != NULL)
        {
            printf("   compName=%s namespc=%s (reqFullpath=%s flags=0x%x)\n",
                   tmp->info.ownerCompName, tmp->info.namespc,
                   tmp->reqFullpath, tmp->flags);
            tmp = tmp->next;
        }
        printf("\n");
        sysdir_ns_freeNsNodes(&nsNodes);
    }
    else
    {
       printf("No remote components found for %s\n", fullpath);
    }
    return;
}


static void deleteIpParamInfosFromDiag(BcmGenericParamInfo **paramInfoArray, UINT32 *numParamInfos)
{
   BcmGenericParamInfo *origArray = NULL;
   BcmGenericParamInfo *newArray = NULL;
   UINT32 i, j = 0;

   if ((paramInfoArray == NULL) || (numParamInfos == NULL) || (*numParamInfos == 0))
   {
      // bad input args or nothing to do
      return;
   }

   origArray = *paramInfoArray;

   newArray = cmsMem_alloc(*numParamInfos * sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);
   if (newArray == NULL)
   {
      bcmuLog_error("Could not allocate %d BcmGenericParamInfos", *numParamInfos);
      return;
   }

   for (i = 0; i < *numParamInfos; i++)
   {
      if (!cmsUtl_strncmp(origArray[i].fullpath, "Device.IP.", strlen("Device.IP.")) &&
          cmsUtl_strncmp(origArray[i].fullpath, "Device.IP.Diagnostics", strlen("Device.IP.Diagnostics")))
      {
         bcmuLog_debug("skip %s", origArray[i].fullpath);
      }
      else
      {
         // Keep this BcmGenericParamInfo entry by copying it to the newArray,
         // and transfer ownership of all the string params (deepCopy = FALSE).
         cmsUtl_copyParamInfoArray(&(newArray[j++]), &(origArray[i]), 1, FALSE);
      }
   }

   cmsUtl_freeParamInfoArray(paramInfoArray, *numParamInfos);
   bcmuLog_debug("numParams %d => %d", *numParamInfos, j);
   *numParamInfos = j;
   *paramInfoArray = newArray;
   return;
}

static void deleteNatParamInfosFromOpenplat(BcmGenericParamInfo **paramInfoArray, UINT32 *numParamInfos)
{
   BcmGenericParamInfo *origArray = NULL;
   BcmGenericParamInfo *newArray = NULL;
   UINT32 i, j = 0;

   if ((paramInfoArray == NULL) || (numParamInfos == NULL) || (*numParamInfos == 0))
   {
      // bad input args or nothing to do
      return;
   }

   origArray = *paramInfoArray;

   newArray = cmsMem_alloc(*numParamInfos * sizeof(BcmGenericParamInfo), ALLOC_ZEROIZE);
   if (newArray == NULL)
   {
      bcmuLog_error("Could not allocate %d BcmGenericParamInfos", *numParamInfos);
      return;
   }

   for (i = 0; i < *numParamInfos; i++)
   {
      /* sysmgmt already has Device.NAT.PortMapping., openplat_md does not
       * have to add it in its array
       */
      if (!cmsUtl_strncmp(origArray[i].fullpath, "Device.NAT.PortMapping.",
                          strlen("Device.NAT.PortMapping.")))
      {
         bcmuLog_debug("skip %s", origArray[i].fullpath);
      }
      else
      {
         // Keep this BcmGenericParamInfo entry by copying it to the newArray,
         // and transfer ownership of all the string params (deepCopy = FALSE).
         cmsUtl_copyParamInfoArray(&(newArray[j++]), &(origArray[i]), 1, FALSE);
      }
   }

   cmsUtl_freeParamInfoArray(paramInfoArray, *numParamInfos);
   bcmuLog_debug("numParams %d => %d", *numParamInfos, j);
   *numParamInfos = j;
   *paramInfoArray = newArray;
   return;
}

static void deleteIpParamAttrsFromDiag(BcmGenericParamAttr **paramAttrArray, UINT32 *numParamAttrs)
{
   BcmGenericParamAttr *origArray = NULL;
   BcmGenericParamAttr *newArray = NULL;
   UINT32 i, j = 0;

   if ((paramAttrArray == NULL) || (numParamAttrs == NULL) || (*numParamAttrs == 0))
   {
      // bad input args or nothing to do
      return;
   }

   origArray = *paramAttrArray;

   newArray = cmsMem_alloc(*numParamAttrs * sizeof(BcmGenericParamAttr), ALLOC_ZEROIZE);
   if (newArray == NULL)
   {
      bcmuLog_error("Could not allocate %d BcmGenericParamAttrs", *numParamAttrs);
      return;
   }

   for (i = 0; i < *numParamAttrs; i++)
   {
      if (!cmsUtl_strncmp(origArray[i].fullpath, "Device.IP.", strlen("Device.IP.")) &&
          cmsUtl_strncmp(origArray[i].fullpath, "Device.IP.Diagnostics", strlen("Device.IP.Diagnostics")))
      {
         bcmuLog_debug("skip %s", origArray[i].fullpath);
      }
      else
      {
         // Keep this BcmGenericParamAttr entry by copying it to the newArray,
         // and transfer ownership of all the string params (deepCopy = FALSE).
         cmsUtl_copyParamAttrArray(&(newArray[j++]), &(origArray[i]), 1, FALSE);
      }
   }

   cmsUtl_freeParamAttrArray(paramAttrArray, *numParamAttrs);
   bcmuLog_debug("numParams %d => %d", *numParamAttrs, j);
   *numParamAttrs = j;
   *paramAttrArray = newArray;
   return;
}


BcmRet zbus_out_getParamValues(const char **fullpathArray, UINT32 numEntries,
                               UBOOL8 nextLevelOnly, UINT32 flags,
                               ParamArray **result)
{
    const ZbusAddr *destAddr;
    SysdirNsNode *tail, *outReq, *outReqList = NULL;
    ParamArray *r = NULL;
    UINT32 i;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered: numEntries=%d", numEntries);

    for (i = 0; i < numEntries; i++)
    {
        bcmuLog_debug("ns_lookup fullPath: %s", fullpathArray[i]);
        outReq = sysdir_ns_lookup(fullpathArray[i]);

        // append outReq at the end of outReqList so the result will be
        // somewhat in the same order as the request.
        if (outReqList == NULL)
        {
            outReqList = outReq;
        }
        else
        {
            tail = outReqList;
            while (tail->next != NULL)
            {
                tail = tail->next;
            }
            tail->next = outReq;
        }
    }

    r = parray_new();
    if (r == NULL)
    {
        bcmuLog_error("Failed to allocate buffer for result!");
        ret = BCMRET_RESOURCE_EXCEEDED;
        goto exit;
    }

    while (outReqList != NULL)
    {
        SysdirNsNode *p, *q;
        SINT32 numNamespaces, i;
        const char *compName;
        const char **fullPaths;

        compName = outReqList->info.ownerCompName;
        p = outReqList;
        numNamespaces = 0;
        // Get the number of namespaces managed by the same component.
        while (p != NULL)
        {
            if (0 == strcmp(p->info.ownerCompName, compName))
            {
                numNamespaces++;
            }
            p = p->next;
        }

        // Allocate an array of fullPaths for the namespaces, and copy over.
        fullPaths = cmsMem_alloc(numNamespaces * sizeof(char *), ALLOC_ZEROIZE);
        p = outReqList;
        i = 0;
        while (p != NULL)
        {
            if (0 == strcmp(p->info.ownerCompName, compName))
            {
                fullPaths[i++] = (char *)&(p->reqFullpath);
            }
            p = p->next;
        }

        /* The pPathList contains requests of parameters for the same remote md.
         * Request parameter values from it.
         */
        destAddr = zbusIntf_componentNameToZbusAddr(compName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not get destAddr for compName %s", compName);
        }
        else
        {
            BcmGenericParamInfo *paramInfoArray = NULL;
            UINT32 numParamInfos = 0;

            // If we are running in sysmgmt, and we send a getParamValues of
            // "Device." to the tr69 component, we only want the local param
            // values of the tr69 component.  Same logic applies if we are
            // running in tr69 component and send getpv to sysmgmt.
            ret = bus_out_getParameterValues(destAddr, fullPaths, numNamespaces,
                                             nextLevelOnly,
                                             (flags|OGF_LOCAL_MDM_ONLY),
                                             &paramInfoArray, &numParamInfos);
            if (ret == BCMRET_SUCCESS)
            {
                if (!strcmp(compName, BDK_COMP_DIAG))
                {
                    deleteIpParamInfosFromDiag(&paramInfoArray, &numParamInfos);
                }

                // Insert the entire paramInfoArray into r (paramArray, which is really just a vbuf).
                // Note that parray_insert transfers the string ownership to r.
                // r is not yet in a serialized format, the caller will serialize.
                if (0 != parray_insert(r, paramInfoArray, numParamInfos))
                {
                    bcmuLog_error("parray_insert failed for %s (numParamInfos=%d)", compName, numParamInfos);
                }
                cmsUtl_freeParamInfoArray(&paramInfoArray, numParamInfos);
            }
            else
            {
                bcmuLog_error("Failed to getParamValues for %s", compName);
            }
        }

        // Remove the nodes which has the same compName as the head of outReqList
        p = outReqList;
        q = p->next;
        while (q != NULL)
        {
            if (0 == strcmp(q->info.ownerCompName, compName))
            {
                p->next = q->next;
                cmsMem_free(q);
            }
            else
            {
                p = q;
            }
            q = p->next;
        }

        //Finally remove the head, which contains the same compName.
        p = outReqList;
        outReqList = outReqList->next;
        cmsMem_free(p);
        cmsMem_free(fullPaths);
    }

exit:
    *result = r;

    // outReqList should be null when we get here.
    sysdir_ns_freeNsNodes(&outReqList);

    bcmuLog_debug("ret=%d", ret);
    return ret;
}

BcmRet zbus_out_getParamNames(const char *fullPath, UBOOL8 nextLevelOnly,
                              UINT32 flags, ParamArray **result)
{
    SysdirNsNode *p, *outReq = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    ParamArray *r;
    const ZbusAddr *destAddr;

    *result = NULL;

    outReq = sysdir_ns_lookup(fullPath);

    r = parray_new();
    if (r == NULL)
    {
        bcmuLog_error("Failed to allocate buffer for result!");
        ret = BCMRET_RESOURCE_EXCEEDED;
        goto exit;
    }

    for (p = outReq; p != NULL; p = p->next)
    {
        destAddr = zbusIntf_componentNameToZbusAddr(p->info.ownerCompName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not get destAddr for compName %s",
                          p->info.ownerCompName);
        }
        else
        {
            BcmGenericParamInfo *paramInfoArray = NULL;
            UINT32 numParamInfos = 0;

            // See comment in zbus_out_getParamValues
            ret = bus_out_getParameterNames(destAddr, p->reqFullpath,
                                            nextLevelOnly,
                                            (OGF_LOCAL_MDM_ONLY | flags),
                                            &paramInfoArray, &numParamInfos);
            if (ret == BCMRET_SUCCESS)
            {
                if (!strcmp(p->info.ownerCompName, BDK_COMP_DIAG))
                {
                    deleteIpParamInfosFromDiag(&paramInfoArray, &numParamInfos);
                }
                if (!strcmp(p->info.ownerCompName, BDK_COMP_OPENPLAT))
                {
                    deleteNatParamInfosFromOpenplat(&paramInfoArray, &numParamInfos);
                }
                if (0 != parray_insert(r, paramInfoArray, numParamInfos))
                {
                    bcmuLog_error("Failed to merge result for %s", p->info.ownerCompName);
                }
                cmsUtl_freeParamInfoArray(&paramInfoArray, numParamInfos);
            }
            else
            {
                bcmuLog_error("Failed to getParamNames for %s", p->info.ownerCompName);
            }
        }
    }
    *result = r;

exit:
    sysdir_ns_freeNsNodes(&outReq);
    return ret;
}

BcmRet zbus_out_getParamAttributes(const char **fullpathArray, UINT32 numEntries,
                                   UBOOL8 nextLevelOnly, UINT32 flags,
                                   ParamAttrArray **result)
{
    const ZbusAddr *destAddr;
    SysdirNsNode *tail, *outReq, *outReqList = NULL;
    ParamAttrArray *r = NULL;
    UINT32 i;
    BcmRet ret = BCMRET_SUCCESS;

    bcmuLog_debug("Entered: numEntries=%d", numEntries);

    for (i = 0; i < numEntries; i++)
    {
        bcmuLog_debug("ns_lookup fullPath: %s", fullpathArray[i]);
        outReq = sysdir_ns_lookup(fullpathArray[i]);
        // append outReq at the end of outReqList so the result will be
        // somewhat in the same order as the request.
        if (outReqList == NULL)
        {
            outReqList = outReq;
        }
        else
        {
            tail = outReqList;
            while (tail->next != NULL)
            {
                tail = tail->next;
            }
            tail->next = outReq;
        }
    }

    r = pAttrArray_new();
    if (r == NULL)
    {
        bcmuLog_error("Failed to allocate buffer for result!");
        ret = BCMRET_RESOURCE_EXCEEDED;
        goto exit;
    }

    while (outReqList != NULL)
    {
        SysdirNsNode *p, *q;
        SINT32 numNamespaces, i;
        const char *compName;
        const char **fullPaths;

        compName = outReqList->info.ownerCompName;
        p = outReqList;
        numNamespaces = 0;
        // Get the number of namespaces managed by the same component.
        while (p != NULL)
        {
            if (0 == strcmp(p->info.ownerCompName, compName))
            {
                numNamespaces++;
            }
            p = p->next;
        }

        // Allocate an array of fullPaths for the namespaces, and copy over.
        fullPaths = cmsMem_alloc(numNamespaces * sizeof(char *), ALLOC_ZEROIZE);
        p = outReqList;
        i = 0;
        while (p != NULL)
        {
            if (0 == strcmp(p->info.ownerCompName, compName))
            {
                fullPaths[i++] = (char *)&(p->reqFullpath);
            }
            p = p->next;
        }

        /* The pPathList contains requests of parameters for the same remote md.
         * Request parameter values from it.
         */
        destAddr = zbusIntf_componentNameToZbusAddr(compName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not get destAddr for compName %s", compName);
        }
        else
        {
            BcmGenericParamAttr *paramAttrArray = NULL;
            UINT32 numParamAttrs = 0;

            // See comment in zbus_out_getParamValues
            ret = bus_out_getParameterAttributes(destAddr, fullPaths, numNamespaces,
                                                 nextLevelOnly,
                                                 (OGF_LOCAL_MDM_ONLY | flags),
                                                 &paramAttrArray, &numParamAttrs);
            if (ret == BCMRET_SUCCESS)
            {
                if (!strcmp(compName, BDK_COMP_DIAG))
                {
                    deleteIpParamAttrsFromDiag(&paramAttrArray, &numParamAttrs);
                }

                // Insert the entire paramAttrArray into r (paramAttrArray, which is really just a vbuf).
                // Note that parray_insert transfers the string ownership to r.
                // r is not yet in a serialized format, the caller will serialize.
                if (0 != pAttrArray_insert(r, paramAttrArray, numParamAttrs))
                {
                    bcmuLog_error("Failed to merge result for %s", compName);
                }
                cmsUtl_freeParamAttrArray(&paramAttrArray, numParamAttrs);
            }
            else
            {
                bcmuLog_error("Failed to getParamAttrs for %s", compName);
            }
        }

        // Remove the nodes which has the same compName as the head of outReqList
        p = outReqList;
        q = p->next;
        while (q != NULL)
        {
            if (0 == strcmp(q->info.ownerCompName, compName))
            {
                p->next = q->next;
                cmsMem_free(q);
            }
            else
            {
                p = q;
            }
            q = p->next;
        }

        //Finally remove the head, which contains the same compName.
        p = outReqList;
        outReqList = outReqList->next;
        cmsMem_free(p);
        cmsMem_free(fullPaths);
    }

exit:
    *result = r;

    // outReqList should be null when we get here.
    sysdir_ns_freeNsNodes(&outReqList);

    bcmuLog_debug("Exit: ret=%d", ret);
    return ret;
}

BcmRet zbus_out_setParamAttributes(const ParamAttrArray *pList)
{
    BcmRet ret = BCMRET_SUCCESS;
    const ZbusAddr *destAddr;
    UINT32 i, j, nsCount, numEntries;
    UBOOL8 *processed;

    numEntries = pAttrArray_get_count(pList);
    bcmuLog_debug("Entered: numEntries=%d", numEntries);
    processed = cmsMem_alloc(numEntries * sizeof(UBOOL8), ALLOC_ZEROIZE);
    if (processed == NULL)
    {
        bcmuLog_error("Failed to allocate array (numEntries=%d)", numEntries);
        return BCMRET_RESOURCE_EXCEEDED;
    }

    for (i = 0; i < numEntries; i++)
    {
        BcmGenericParamAttr *param, *target, *source;
        UINT32 k, index;
        SysdirNsNode *remoteComponent;
        char *fullPath = NULL;
        ParamAttrArray *pSubList = NULL;
        CmsVbuf *pIndexList;

        if (processed[i] == TRUE)
        {
            continue;
        }

        processed[i] = TRUE;

        param = (BcmGenericParamAttr *)(pList->data) + i;
        remoteComponent = sysdir_ns_lookup(param->fullpath);
        nsCount = sysdir_ns_numNsNode(remoteComponent);
        if (nsCount != 1)
        {
            bcmuLog_error("Failed to find a single remoteComponent for %s (got=%d)",
                          fullPath, nsCount);
            sysdir_ns_freeNsNodes(&remoteComponent);
            param->errorCode = CMSRET_INVALID_PARAM_NAME;
            ret = param->errorCode;
            goto exit;
        }

        pIndexList = cmsVbuf_new();
        if (pIndexList == NULL)
        {
            bcmuLog_error("Failed to create pIndexList!");
            sysdir_ns_freeNsNodes(&remoteComponent);
            ret = BCMRET_RESOURCE_EXCEEDED;
            goto exit;
        }

        // storage for subList (to the same remote component).
        pSubList = pAttrArray_new();
        if (pSubList == NULL)
        {
            bcmuLog_error("Failed to create pSubList!");
            cmsVbuf_destroy(pIndexList);
            sysdir_ns_freeNsNodes(&remoteComponent);
            ret = BCMRET_RESOURCE_EXCEEDED;
            goto exit;
        }

        ret = pAttrArray_insert(pSubList, param, 1);
        if (ret != BCMRET_SUCCESS)
        {
            pAttrArray_free(pSubList);
            cmsVbuf_destroy(pIndexList);
            sysdir_ns_freeNsNodes(&remoteComponent);
            goto exit;
        }

        cmsVbuf_putUINT32(pIndexList, i);

        // We have found 1 paramInfo, now look for other paramInfos in the
        // pList going to the same remote component.
        for (j = i + 1; j < numEntries; j++)
        {
            SysdirNsNode *s;
            BcmGenericParamAttr *p;

            if (processed[j] == TRUE)
            {
                continue;
            }

            p = (BcmGenericParamAttr *)(pList->data) + j;

            s = sysdir_ns_lookup(p->fullpath);
            nsCount = sysdir_ns_numNsNode(s);
            if (nsCount != 1)
            {
                bcmuLog_error("Failed to find a single remoteComponent for %s (count=%d)",
                              p->fullpath, nsCount);
                sysdir_ns_freeNsNodes(&s);
                p->errorCode = CMSRET_INVALID_PARAM_NAME;
                ret = p->errorCode;
                goto exit_inner;
            }

            if (0 == strcmp(remoteComponent->info.ownerCompName, s->info.ownerCompName))
            {
                pAttrArray_insert(pSubList, p, 1);
                cmsVbuf_putUINT32(pIndexList, j);
                processed[j] = TRUE;
            }
            sysdir_ns_freeNsNodes(&s);
        }

        //Now process the subList, which is for a single remote component.
        destAddr = zbusIntf_componentNameToZbusAddr(remoteComponent->info.ownerCompName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not find destAddr for %s", remoteComponent->info.ownerCompName);
            ret = BCMRET_INVALID_ARGUMENTS;
            goto exit_inner;
        }

        bcmuLog_debug("sending request for %s", remoteComponent->info.ownerCompName);
        ret = bus_out_setParameterAttributes(destAddr, (BcmGenericParamAttr *)pSubList->data,
                                             pAttrArray_get_count(pSubList), 0);

exit_inner:

        // Copy the result (return code) from pSubList back to the main pList.
        for (k = 0; k < pAttrArray_get_count(pSubList); k++)
        {
            cmsVbuf_getUINT32(pIndexList, &index);
            target = (BcmGenericParamAttr *)(pList->data) + index;
            source = (BcmGenericParamAttr *)(pSubList->data) + k;
            memcpy(target, source, sizeof(BcmGenericParamAttr));
            source->fullpath = NULL;
            if (target->errorCode != BCMRET_SUCCESS)
            {
                bcmuLog_error("setParameterAttr on %s failed (errorCode=%d)",
                              target->fullpath, target->errorCode);
            }
        }

        pAttrArray_free(pSubList);
        cmsVbuf_destroy(pIndexList);
        sysdir_ns_freeNsNodes(&remoteComponent);

        if (ret != BCMRET_SUCCESS)
        {
            break;
        }
    }

exit:
    cmsMem_free(processed);
    return ret;
}

// Helper function which converts args to/from what ZBus uses.  No fancy
// logic here.
static BcmRet wrap_dbus_out_getNextObj(const ZbusAddr *destAddr,
                                       const char *fullpath,
                                       const char *limitSubtree,
                                       UINT32 flags,
                                       char **pNextFullpath,
                                       ParamArray **objParams)
{
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    char *nextFullpath = NULL;
    BcmRet ret;

    // objParams is set only on success.
    *objParams = NULL;
    *pNextFullpath = NULL;

    bcmuLog_debug("fullPath: %s (limit=%s)", fullpath, limitSubtree);

    ret = bus_out_getNextObject(destAddr, fullpath, limitSubtree,
                                (flags|OGF_LOCAL_MDM_ONLY),
                                &nextFullpath, &paramInfoArray, &numParamInfos);

    if (ret == BCMRET_SUCCESS)
    {
        ParamArray *p = parray_new();
        if (BCMRET_SUCCESS == parray_insert(p, paramInfoArray, numParamInfos))
        {
            *objParams = p;
            *pNextFullpath = nextFullpath;
        }
        else
        {
            bcmuLog_error("Failed to insert into parray!");
            ret = BCMRET_RESOURCE_EXCEEDED;
            cmsMem_free(nextFullpath);
            parray_free(p);
        }
        cmsUtl_freeParamInfoArray(&paramInfoArray, numParamInfos);
    }

    bcmuLog_debug("ret=%d", ret);
    return ret;
}

BcmRet zbus_out_getNextObj(const char *genericPath,
                           UBOOL8 isMultiCompGetNext,
                           const InstanceIdStack *parentIidStack,
                           const InstanceIdStack *iidStack,
                           UINT32 flags,
                           char **pNextFullpath,
                           ParamArray **result)
{
    BcmRet ret;
    const ZbusAddr *destAddr = NULL;
    const char *compName = NULL;
    char *limitSubtree = NULL, *objFullpath = NULL;
    SysdirNsNode *remoteComponent = NULL;
    UINT32 nsCount, firstInstanceId, lastInstanceId = 0;
    UBOOL8 keepLooping;

    cmsUtl_genericPathToFullPath(genericPath, parentIidStack, &limitSubtree, 1);

    if (iidStack->currentDepth == 0)
    {
        objFullpath = cmsMem_strdup(genericPath);
    }
    else
    {
        cmsUtl_genericPathToFullPath(genericPath, iidStack, &objFullpath, 0);
    }

    bcmuLog_notice("Entered: limitSubtree=%s objFullpath=%s isMultiCompGetNext=%d",
                   limitSubtree, objFullpath, isMultiCompGetNext);

    if (isMultiCompGetNext)
    {
        if (iidStack->currentDepth > 0)
        {
            remoteComponent = sysdir_ns_lookup(objFullpath);
            nsCount = sysdir_ns_numNsNode(remoteComponent);
            if (nsCount == 1)
            {
                compName = remoteComponent->info.ownerCompName;
            }
        }

        if (compName == NULL)
        {
            compName = sysdir_ns_lookupNextRange(objFullpath, &firstInstanceId, &lastInstanceId);
            if (compName == NULL)
            {
                bcmuLog_notice("No component is found, return NO_MORE_INSTANCES");
                ret = BCMRET_NO_MORE_INSTANCES;
                goto exit;
            }
        }
    }
    else
    {
        remoteComponent = sysdir_ns_lookup(objFullpath);
        nsCount = sysdir_ns_numNsNode(remoteComponent);
        if (nsCount != 1)
        {
             // This could happen if the build supports an object, but the
             // component for that object does not register itself with
             // sys_directory because there is no hardware, e.g. Wifi.
             bcmuLog_debug("Could not find single remote component for %s (got %d)",
                           objFullpath, nsCount);
             ret = BCMRET_NO_MORE_INSTANCES;
             goto exit;
        }
        compName = remoteComponent->info.ownerCompName;
    }

    do
    {
        keepLooping = FALSE;
        destAddr = zbusIntf_componentNameToZbusAddr(compName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not find destAddr for %s", compName);
            ret = BCMRET_INVALID_ARGUMENTS;
            goto exit;
        }

        ret = wrap_dbus_out_getNextObj(destAddr, objFullpath, limitSubtree,
                                       flags, pNextFullpath, result);

        if (isMultiCompGetNext && (ret == BCMRET_NO_MORE_INSTANCES))
        {
            // If NO_MORE_INSTANCES in this component, go to the next component,
            // if there is one.
            bcmuLog_notice("no more instances of %s in %s, try next",
                         genericPath, compName);

            if (lastInstanceId > 0)
            {
                InstanceIdStack stack = *iidStack;
                if (stack.currentDepth == 0)
                {
                    //If stack is empty, assume the instance depth is 1.
                    stack.currentDepth = 1;
                }
                stack.instance[stack.currentDepth-1] = lastInstanceId + 1;
                cmsMem_free(objFullpath);
                cmsUtl_genericPathToFullPath(genericPath, &stack, &objFullpath, 0);
            }

            bcmuLog_notice("lookupNextRange objFullpath=%s", objFullpath);
            compName = sysdir_ns_lookupNextRange(objFullpath, &firstInstanceId, &lastInstanceId);
            if (compName != NULL)
            {
                //More component to search...
                bcmuLog_notice("search in %s", compName);
                keepLooping = TRUE;
                cmsMem_free(objFullpath);
                objFullpath = cmsMem_strdup(genericPath);
            }
        }
    } while (keepLooping);

    bcmuLog_debug("Exit: gerericPath=%s ret=%d", genericPath, ret);
exit:
    sysdir_ns_freeNsNodes(&remoteComponent);
    cmsMem_free(limitSubtree);
    cmsMem_free(objFullpath);
    return ret;
}

BcmRet zbus_out_getAncestorObj(const char *ancestorGenericPath,
                               const char *decendentGenericPath,
                               InstanceIdStack *iidStack,
                               UINT32 flags,
                               ParamArray **result)
{
    const ZbusAddr *destAddr = NULL;
    const char *compName = NULL;
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    UINT32 nsCount;
    char *ancestorFullPath = NULL;
    char *decendentFullPath = NULL;
    const char *fullpathArray[1];
    SysdirNsNode *remoteComponent = NULL;
    BcmRet ret;

    bcmuLog_notice("Entered: ancestorGenericPath=%s decendentGenericPath=%s",
                   ancestorGenericPath, decendentGenericPath);

    // This function assumes ancestor and descendent are in the same component.
    // This may break in weird, trivial cases.
    *result = NULL;

    if (iidStack->currentDepth > 0)
    {
        cmsUtl_genericPathToFullPath(decendentGenericPath,
                                     iidStack,
                                     &decendentFullPath,
                                     0);
    
        cmsUtl_genericPathToFullPath(ancestorGenericPath,
                                     iidStack,
                                     &ancestorFullPath,
                                     1);
    }
    else
    {
        decendentFullPath = cmsMem_strdup(decendentGenericPath);
        ancestorFullPath = cmsMem_strdup(ancestorGenericPath);
    }

    remoteComponent = sysdir_ns_lookup(decendentFullPath);
    nsCount = sysdir_ns_numNsNode(remoteComponent);
    if (nsCount != 1)
    {
        bcmuLog_error("Could not find single remote component for %s (got %d)",
                      decendentGenericPath, nsCount);
        ret = BCMRET_INTERNAL_ERROR;
        goto exit;
    }

    compName = remoteComponent->info.ownerCompName;
    destAddr = zbusIntf_componentNameToZbusAddr(compName);
    if (destAddr == NULL)
    {
        bcmuLog_error("Failed to find destAddr for compName=%s", compName);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto exit;
    }

    bcmuLog_debug("calculated ancestor fullpath: %s", ancestorFullPath);
    fullpathArray[0] = ancestorFullPath;
    ret = bus_out_getParameterValues(destAddr,
                                     fullpathArray, 1,
                                     TRUE,
                                     (flags|OGF_LOCAL_MDM_ONLY),
                                     &paramInfoArray, &numParamInfos);

    if (ret == BCMRET_SUCCESS)
    {
        ParamArray *r;
        char *tmp = NULL;
        InstanceIdStack ancestorIidStack = {0};

        r = parray_new();
        if (0 == parray_insert(r, paramInfoArray, numParamInfos))
        {
            *result = r;
            cmsUtl_parseFullpathToGeneric(ancestorFullPath, &tmp, &ancestorIidStack);
            CMSMEM_FREE_BUF_AND_NULL_PTR(tmp);
            *iidStack = ancestorIidStack;
        }
        else
        {
            parray_free(r);
            ret = BCMRET_RESOURCE_EXCEEDED;
        }
        cmsUtl_freeParamInfoArray(&paramInfoArray, numParamInfos);
    }

exit:
    CMSMEM_FREE_BUF_AND_NULL_PTR(ancestorFullPath);
    CMSMEM_FREE_BUF_AND_NULL_PTR(decendentFullPath);
    sysdir_ns_freeNsNodes(&remoteComponent);
    return ret;
}

BcmRet zbus_out_addInstance(const char *fullpath, UINT32 flags, UINT32 *newInstanceId)
{
    BcmRet ret;
    SysdirNsNode *remoteComponent = NULL;
    UINT32 nsCount = 0;
    const char *compName = NULL;
    const ZbusAddr *destAddr = NULL;

    if (IS_EMPTY_STRING(fullpath) || newInstanceId == NULL)
    {
        bcmuLog_error("Null input args! (%p/%p)", fullpath, newInstanceId);
        return BCMRET_INVALID_ARGUMENTS;
    }

    bcmuLog_notice("Entered: fullpath=%s flags=0x%x", fullpath, flags);

    remoteComponent = sysdir_ns_lookup(fullpath);
    nsCount = sysdir_ns_numNsNode(remoteComponent);
    if (nsCount != 1)
    {
       const char *qosPrefix = "Device.QoS.";
       const char *natPrefix = "Device.NAT.PortMapping.";
       SysdirNsNode *node = remoteComponent;
       if (!strncmp(fullpath, qosPrefix, strlen(qosPrefix)))
       {
          // QoS.Queue and Qos.Shaper objects are in sysmgmt, DSL, and Wifi
          // components.  The fullpath did not contain an alias hint or
          // instance id, so we don't know which component to create the object in.
          // There is a CDRouter test that does this, but it only cares if the
          // obj is created, it does not care which component.  In the real world,
          // a new QoS.Queue will only get created in the DSL component because
          // Wifi and ethernet have their QoS.Queues pre-made.  Shapers might be
          // created in any component though.  Customers may have to customize
          // this code for specific carrier requirements, or have the ACS
          // include an alias hint or instance id in the fullpath.
          bcmuLog_debug("got %d results for %s, best guess for target component...",
                        nsCount, fullpath);

          compName = BDK_COMP_SYSMGMT;  // default guess
          while (node != NULL)
          {
             cmsLog_debug("got [%s]%s", node->info.ownerCompName, node->info.namespc);
             if (!strcmp(node->info.ownerCompName, BDK_COMP_DSL))  // higher priority guess, but may not make sense for Shaper
             {
                compName = BDK_COMP_DSL;
             }
             node = node->next;
          }
          cmsLog_notice("guess target component: %s => %s", fullpath, compName);
       }
       else if (!strncmp(fullpath, natPrefix, strlen(natPrefix)))
       {
          // NAT.PortMapping objects are in sysmgmt and Openplat
          // components.  The fullpath did not contain an alias hint or
          // instance id, so we don't know which component to create the object in.
          // There is a CDRouter test that does this, but it only cares if the
          // obj is created, it does not care which component.  In the real world,
          // a new PortMapping will only get created in the sysmgmt component because
          // openplat always creates its own not from remote_d
          bcmuLog_debug("got %d results for %s, best guess for target component...",
                        nsCount, fullpath);

          compName = BDK_COMP_SYSMGMT;  // default guess
       }
       else
       {
          bcmuLog_error("got %d results for %s!  expected 1", nsCount, fullpath);
          ret = BCMRET_INTERNAL_ERROR;
          goto exit;
       }
    }
    else
    {
       // We got exactly 1 remote component where we should create the new
       // object instance.
       compName = remoteComponent->info.ownerCompName;
    }

    destAddr = zbusIntf_componentNameToZbusAddr(compName);
    if (destAddr == NULL)
    {
        bcmuLog_error("Failed to get zbus destAddr for %s (%s)",
                       compName, fullpath);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto exit;
    }

    // send operation out on bus
    bcmuLog_debug("dest=%s (for %s)", destAddr->compName, fullpath);
    ret = bus_out_addObject(destAddr, fullpath, (flags|OGF_LOCAL_MDM_ONLY), newInstanceId);

exit:
    sysdir_ns_freeNsNodes(&remoteComponent);
    return ret;
}

BcmRet zbus_out_delInstance(const char *fullpath, UINT32 flags)
{
    BcmRet ret;
    SysdirNsNode *remoteComponent=NULL;
    UINT32 nsCount = 0;
    const char *compName=NULL;
    const ZbusAddr *destAddr;

    if (IS_EMPTY_STRING(fullpath))
    {
        bcmuLog_error("empty fullpath");
        return BCMRET_INVALID_ARGUMENTS;
    }

    remoteComponent = sysdir_ns_lookup(fullpath);
    nsCount = sysdir_ns_numNsNode(remoteComponent);
    if (nsCount != 1)
    {
        bcmuLog_error("got %d results for %s!", nsCount, fullpath);
        ret = BCMRET_INTERNAL_ERROR;
        goto exit;
    }

    // We got exactly 1 match to fullpath
    compName = remoteComponent->info.ownerCompName;
    destAddr = zbusIntf_componentNameToZbusAddr(compName);
    if (destAddr == NULL)
    {
        bcmuLog_error("Failed to get zbus destAddr for %s (%s)",
                       compName, fullpath);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto exit;
    }

    // send operation out on bus
    bcmuLog_notice("dest=%s (for %s)", destAddr->compName, fullpath);
    ret = bus_out_deleteObject(destAddr, fullpath, (flags|OGF_LOCAL_MDM_ONLY));

exit:
    sysdir_ns_freeNsNodes(&remoteComponent);
    return ret;
}


BcmRet zbus_out_clearStatistics(const char *fullpath, UINT32 flags)
{
    BcmRet ret;
    SysdirNsNode *remoteComponent=NULL;
    UINT32 nsCount = 0;
    const char *compName=NULL;
    const ZbusAddr *destAddr;

    if (IS_EMPTY_STRING(fullpath))
    {
        bcmuLog_error("empty fullpath");
        return BCMRET_INVALID_ARGUMENTS;
    }

    remoteComponent = sysdir_ns_lookup(fullpath);
    nsCount = sysdir_ns_numNsNode(remoteComponent);
    if (nsCount != 1)
    {
        bcmuLog_error("got %d results for %s!", nsCount, fullpath);
        ret = BCMRET_INTERNAL_ERROR;
        goto exit;
    }

    // We got exactly 1 match to fullpath
    compName = remoteComponent->info.ownerCompName;
    destAddr = zbusIntf_componentNameToZbusAddr(compName);
    if (destAddr == NULL)
    {
        bcmuLog_error("Failed to get zbus destAddr for %s (%s)",
                       compName, fullpath);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto exit;
    }

    // send operation out on bus
    // flags are currently not used or looked at.  All clear statistics
    // operations sent out on the bus are local.
    bcmuLog_notice("dest=%s fullpath=%s flags=0x%x",
                   destAddr->compName, fullpath, flags);
    ret = zbus_out_mdmOp(destAddr->compName,
                         BCM_DATABASEOP_CLEAR_STATISTICS_LOCAL, fullpath, NULL);

exit:
    sysdir_ns_freeNsNodes(&remoteComponent);
    return ret;
}


BcmRet zbus_out_setParamValues(ParamArray *pList, UINT32 flags)
{
    BcmRet ret = BCMRET_SUCCESS;
    const ZbusAddr *destAddr = NULL;
    UINT32 i, j, nsCount, numEntries;
    UBOOL8 *processed;

    numEntries = parray_get_count(pList);
    bcmuLog_debug("Entered: numEntries=%d", numEntries);
    processed = cmsMem_alloc(numEntries * sizeof(UBOOL8), ALLOC_ZEROIZE);
    if (processed == NULL)
    {
        bcmuLog_error("Failed to allocate array of %d UBOOL8!", numEntries);
        return BCMRET_RESOURCE_EXCEEDED;
    }

    for (i = 0; i < numEntries; i++)
    {
        BcmGenericParamInfo *param, *target, *source;
        UINT32 k, index;
        SysdirNsNode *remoteComponent;
        ParamArray *pSubList;
        CmsVbuf *pIndexList;

        if (processed[i] == TRUE)
        {
            continue;
        }

        processed[i] = TRUE;

        param = (BcmGenericParamInfo *)(pList->data) + i;
        remoteComponent = sysdir_ns_lookup(param->fullpath);
        nsCount = sysdir_ns_numNsNode(remoteComponent);
        if (nsCount != 1)
        {
            bcmuLog_error("Failed to find a single remoteComponent for %s (got %d)",
                          param->fullpath, nsCount);
            sysdir_ns_freeNsNodes(&remoteComponent);
            param->errorCode = CMSRET_INVALID_PARAM_NAME;
            continue;
        }

        // map from subList back to main pList
        pIndexList = cmsVbuf_new();
        if (pIndexList == NULL)
        {
            sysdir_ns_freeNsNodes(&remoteComponent);
            bcmuLog_error("Failed to create pIndexList!");
            ret = BCMRET_RESOURCE_EXCEEDED;
            goto exit;
        }

        // storage for subList (to the same remote component).
        pSubList = parray_new();
        if (pSubList == NULL)
        {
            bcmuLog_error("Failed to create pSubList!");
            sysdir_ns_freeNsNodes(&remoteComponent);
            cmsVbuf_destroy(pIndexList);
            ret = BCMRET_RESOURCE_EXCEEDED;
            goto exit;
        }

        // insert current paramInfo (first one for this remote component) into
        // the subList.
        ret = parray_insert(pSubList, param, 1);
        if (ret != BCMRET_SUCCESS)
        {
            parray_free(pSubList);
            sysdir_ns_freeNsNodes(&remoteComponent);
            cmsVbuf_destroy(pIndexList);
            parray_free(pSubList);
            goto exit;
        }

        cmsVbuf_putUINT32(pIndexList, i);

        // We have found 1 paramInfo, now look for other paramInfos in the
        // pList going to the same remote component.
        for (j = i + 1; j < numEntries; j++)
        {
            SysdirNsNode *subNsNodes;
            BcmGenericParamInfo *subParamInfo;

            if (processed[j] == TRUE)
            {
                continue;
            }

            subParamInfo = (BcmGenericParamInfo *)(pList->data) + j;
            subNsNodes = sysdir_ns_lookup(subParamInfo->fullpath);
            nsCount = sysdir_ns_numNsNode(subNsNodes);
            if (nsCount != 1)
            {
                bcmuLog_error("Failed to find a single remoteComponent for %s (got %d)",
                              subParamInfo->fullpath, nsCount);
                sysdir_ns_freeNsNodes(&subNsNodes);
                subParamInfo->errorCode = CMSRET_INVALID_PARAM_NAME;
                ret = subParamInfo->errorCode;
                goto exit_inner;
            }

            if (0 == strcmp(remoteComponent->info.ownerCompName,
                            subNsNodes->info.ownerCompName))
            {
                parray_insert(pSubList, subParamInfo, 1);
                cmsVbuf_putUINT32(pIndexList, j);
                processed[j] = TRUE;
            }
            sysdir_ns_freeNsNodes(&subNsNodes);
        }

        //Now process the subList, which is for a single remote component.
        destAddr = zbusIntf_componentNameToZbusAddr(remoteComponent->info.ownerCompName);
        if (destAddr == NULL)
        {
            bcmuLog_error("Could not find destAddr for %s", remoteComponent->info.ownerCompName);
            ret = BCMRET_INVALID_ARGUMENTS;
            goto exit_inner;
        }

        bcmuLog_debug("sending request for %s", remoteComponent->info.ownerCompName);
        ret = bus_out_setParameterValues(destAddr,
                                     (BcmGenericParamInfo *)pSubList->data,
                                     parray_get_count(pSubList),
                                     flags);

exit_inner:
        // Copy the result (return code) from pSubList back to the main pList.
        for (k = 0; k < parray_get_count(pSubList); k++)
        {
            cmsVbuf_getUINT32(pIndexList, &index);
            target = (BcmGenericParamInfo *)(pList->data) + index;
            source = (BcmGenericParamInfo *)(pSubList->data) + k;
            memcpy(target, source, sizeof(BcmGenericParamInfo));
            source->fullpath = NULL;
            source->type = NULL;
            source->value = NULL;
            source->profile = NULL;
            if (target->errorCode != BCMRET_SUCCESS)
            {
                bcmuLog_error("setParameterValue on %s failed (value=%s errorCode=%d), no rollback is supported!",
                              target->fullpath, target->value, target->errorCode);
            }
        }

        parray_free(pSubList);
        cmsVbuf_destroy(pIndexList);
        sysdir_ns_freeNsNodes(&remoteComponent);

        if (ret != BCMRET_SUCCESS)
        {
            break;
        }
    }

exit:
    cmsMem_free(processed);
    return ret;
}

BcmRet zbus_out_saveConfig(void)
{
    SysdirCompNode *cList, *p;
    BcmRet ret;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        bcmuLog_debug("saving configs for %s", p->compName);
        ret = zbus_out_mdmOp(p->compName,
                             BCM_DATABASEOP_SAVECONFIG_LOCAL, NULL, NULL);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("Failed to save config for %s, ret=%d", p->compName, ret);
        }
    }
    sysdir_ns_freeCompNodes(&cList);
    return BCMRET_SUCCESS;
}

BcmRet zbus_out_invalidateConfig(void)
{
    SysdirCompNode *cList, *p;
    BcmRet ret;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        bcmuLog_debug("invalidating configs for %s", p->compName);
        ret = zbus_out_mdmOp(p->compName, BCM_DATABASEOP_INVALIDATECONFIG_LOCAL, NULL, NULL);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("Failed to invalidate config for %s, ret=%d", p->compName, ret);
        }
    }
    sysdir_ns_freeCompNodes(&cList);
    return BCMRET_SUCCESS;
}

static BcmRet concat_componentConfig(char **pConfigBuf, char *config)
{
    size_t totalLen, len;
    BcmRet ret = BCMRET_SUCCESS;

    if ((pConfigBuf == NULL) || (config == NULL))
    {
        bcmuLog_error("NULL input params %p/%p", pConfigBuf, config);
        return BCMRET_INVALID_ARGUMENTS;
    }

    len = strlen(config);

    if (*pConfigBuf == NULL)
    {
        totalLen = len + 1;
        *pConfigBuf = cmsMem_alloc(totalLen, ALLOC_ZEROIZE);
    }
    else
    {
        totalLen = strlen(*pConfigBuf) + len + 1;
        *pConfigBuf = cmsMem_realloc(*pConfigBuf, totalLen);
    }

    if (*pConfigBuf == NULL)
    {
        bcmuLog_error("Failed to allocate buffer!");
        return BCMRET_RESOURCE_EXCEEDED;
    }

    strcat(*pConfigBuf, config);
    bcmuLog_notice("len of result=%d", strlen(*pConfigBuf));

    return ret;
}

BcmRet zbus_out_readConfig(char **result, UINT32 type)
{
    SysdirCompNode *cList, *p;
    char *componentConfig = NULL;
    const char *op = NULL;
    BcmRet ret;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        char *buf = NULL;

        // If we are doing a dumpmdm or dumpcfg from sysmgmt, and we send
        // to tr69 component (which is also capable of getting remote 
        // components), we only want the local data from tr69 component.  We
        // do not want the tr69 component to go back on the bus and do a 
        // "global" read.
        if (type == REMOTE_CONFIG_READ_PSI)
        {
            op = BCM_DATABASEOP_READCONFIG_LOCAL;
        }
        else
        {
            op = BCM_DATABASEOP_READMDM_LOCAL;
        }
        bcmuLog_notice("sending op=%s to remote comp %s", op, p->compName);
        ret = zbus_out_mdmOp(p->compName, op, NULL, &buf);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_notice("Failed to do %s for %s", op, p->compName);
            continue;
        }
        concat_componentConfig(&componentConfig, buf);
        CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
    }
    *result = componentConfig;
    sysdir_ns_freeCompNodes(&cList);
    return BCMRET_SUCCESS;
}


typedef enum
{
    REMOTE_CONFIG_OP_VALIDATE=1,
    REMOTE_CONFIG_OP_WRITE=2
} REMOTE_CONFIG_OP;

static BcmRet monolithic_config_file_op(const char *configBuf, REMOTE_CONFIG_OP op)
{
    SysdirCompNode *cList, *p;
    BcmRet ret = BCMRET_SUCCESS;

    // CMS monolithic config file is just one config file with all configs in
    // it.  We send it to every component.  When the "ignore unrecognized
    // parameters" menuconfig option is enabled, the component will ignore
    // params it does not understand, and only validate the ones that it does.

    // The sysdir_ns_getAllRemoteComponents() below excludes my own component,
    // so do my own component here first.
    // But don't send it to sysmgmt_md to avoid deadlock.  ssk is currently
    // holding all MDM locks and has already validated/wrote the config file
    // for the sysmgmt component.
    if (cmsUtl_strcmp(compName, BDK_COMP_SYSMGMT))
    {
       bcmuLog_notice("%s CMS monolithic config file to my own comp %s",
                      (op == REMOTE_CONFIG_OP_VALIDATE) ? "VALIDATE" : "WRITE",
                      compName);
       ret = zbus_out_mdmOp(compName,
                            ((op == REMOTE_CONFIG_OP_VALIDATE) ? BCM_DATABASEOP_VALIDATECONFIG : BCM_DATABASEOP_WRITECONFIG),
                            configBuf, NULL);
       if (ret != BCMRET_SUCCESS)
       {
           bcmuLog_error("%s reported error ret=%d", compName, ret);
           return ret;
       }
    }

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        bcmuLog_notice("sending CMS monolithic config file to %s", p->compName);
        ret = zbus_out_mdmOp(p->compName,
                             ((op == REMOTE_CONFIG_OP_VALIDATE) ? BCM_DATABASEOP_VALIDATECONFIG : BCM_DATABASEOP_WRITECONFIG),
                             configBuf, NULL);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("%s reported error ret=%d", p->compName, ret);
            break;
        }
    }
    sysdir_ns_freeCompNodes(&cList);
    return ret;
}


BcmRet zbus_out_configOpCommon(const char *buf, REMOTE_CONFIG_OP op)
{
    char **sectionArray = NULL;
    UINT32 sectionCount = 0;
    UINT32 i;
    const char *componentName=NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (buf == NULL)
    {
        bcmuLog_error("config buf is NULL");
        return BCMRET_INVALID_ARGUMENTS;
    }

    componentName = cmsImg_configTagToComponentName(buf);

    bcmuLog_notice("Entered: op=%s componentName=%s",
                   (op == REMOTE_CONFIG_OP_VALIDATE) ? "VALIDATE" : "WRITE",
                   componentName);

    // The only types of config files that are supported by remote_objd are
    // CMS monolithic config and BDK_CONCAT_CONFIG
    if (cmsUtl_strcmp(componentName, BDK_COMP_CMS_CLASSIC) &&
        cmsUtl_strcmp(componentName, BDK_CONCAT_CONFIG))
    {
        bcmuLog_error("invalid/unsupported componentName %s", componentName);
        return BCMRET_INVALID_ARGUMENTS;
    }

    // CMS monolithic config file
    if (!cmsUtl_strcmp(componentName, BDK_COMP_CMS_CLASSIC))
    {
       cmsLog_notice("got Monolithic config file, do special case validation/write");
       ret = monolithic_config_file_op(buf, op);
       if (ret != BCMRET_SUCCESS)
       {
          bcmuLog_error("Monolithic config file %s failed, ret=%d",
                        ((op == REMOTE_CONFIG_OP_VALIDATE) ? "VALIDATE" : "WRITE"),
                        ret);
       }
       return ret;
    }

    // This must be a BDK_CONCAT_CONFIG
    ret = (BcmRet) cmsImg_parseConfigBufIntoSections(buf, &sectionArray, &sectionCount);
    if (ret != BCMRET_SUCCESS)
    {
        bcmuLog_error("parseConfigBufIntoSections failed, ret=%d", ret);
        return ret;
    }

    // At this point, sectionCount is guaranteed to be > 0
    for (i=0; i < sectionCount; i++)
    {
        componentName = cmsImg_configTagToComponentName(sectionArray[i]);
        if ((componentName == NULL) ||
            (cmsUtl_strcmp(componentName, BDK_CONFIG_INVALID) == 0))
        {
            bcmuLog_error("Unidentifiable or invalid config section at %u/%u", i, sectionCount);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
        else if (strcmp(componentName, BDK_COMP_OPENPLAT) == 0)
        {
            bcmuLog_notice("Skip validating/writing OpenPlat configuration, it is not supported");
        }
        else if (strstr(componentName, "ERROR") ||
                 strstr(componentName, "BDK_Concat"))
        {
            // The conconcatinated config file should have been broken up at this point,
            // so it is an error to detect it here.
            bcmuLog_error("Bad componentName %s", componentName);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
        else if (strcmp(componentName, BDK_COMP_CMS_CLASSIC) == 0)
        {
            // We should have handled this case above.  If we get here, that
            // means we detected a monolithic config file inside a concatenated
            // config file, which is an error.
            bcmuLog_error("monolitic config file inside concatenated config file!");
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
        else
        {
            // This is the normal, per-section processing...
            if (!strcmp(compName, BDK_COMP_SYSMGMT) && !strcmp(componentName, BDK_COMP_SYSMGMT))
            {
                // As a special case to avoid deadlocks, the BDK sysmgmt
                // comp will validate and write its own config file section
                // in ssk, so ignore that section here.
                bcmuLog_debug("ignore sysmgmt section");
            }
            else
            {
                bcmuLog_notice("sending config file block to %s for %s",
                               componentName,
                               ((op == REMOTE_CONFIG_OP_VALIDATE) ? "validate" : "write"));
                ret = zbus_out_mdmOp(componentName,
                               ((op == REMOTE_CONFIG_OP_VALIDATE) ? BCM_DATABASEOP_VALIDATECONFIG : BCM_DATABASEOP_WRITECONFIG),
                               sectionArray[i], NULL);
            }
        }

        if (ret != BCMRET_SUCCESS)
        {
            // For validation, we can simply quit as soon as we detect an error in any component.
            // But for write, it is very hard to go back and undo any previously written config files.
            if (op == REMOTE_CONFIG_OP_WRITE)
            {
                bcmuLog_error("Got error %d while writing config file for %s",
                              ret, componentName);
            }
            break;
        }
    }

    cmsUtl_freeArrayOfStrings(&sectionArray, sectionCount);

    bcmuLog_notice("Exit: op=%s ret=%d", (op == REMOTE_CONFIG_OP_VALIDATE) ? "VALIDATE" : "WRITE", ret);
    return ret;
}

BcmRet zbus_out_validateConfig(const char *buf)
{
    return (zbus_out_configOpCommon(buf, REMOTE_CONFIG_OP_VALIDATE));
}

BcmRet zbus_out_writeConfig(const char *buf)
{
    return (zbus_out_configOpCommon(buf, REMOTE_CONFIG_OP_WRITE));
}


BcmRet zbus_out_getNumberOfParamValueChanges(UINT32 *num)
{
    SysdirCompNode *cList, *p;
    UINT32 totalParamsChanged = 0;
    char *numStr = NULL;
    BcmRet ret;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        ret = zbus_out_mdmOp(p->compName, BCM_DATABASEOP_GET_NUM_VALUE_CHANGES_LOCAL, NULL, &numStr);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("Failed to get number of param value changes for %s, ret=%d", p->compName, ret);
        }
        else
        {
            totalParamsChanged += (atoi(numStr));
            CMSMEM_FREE_BUF_AND_NULL_PTR(numStr);
        }
    }

    sysdir_ns_freeCompNodes(&cList);
    *num = totalParamsChanged;
    return BCMRET_SUCCESS;
}

void combine_componentStringOfParams(char **result, char *componentStringOfParams)
{
   char *combinedStrings = *result;

   if (!IS_EMPTY_STRING(componentStringOfParams))
   {
      UINT32 len = strlen(componentStringOfParams);

      if (combinedStrings == NULL)
      {
          combinedStrings = cmsMem_alloc(len+1, ALLOC_ZEROIZE);
          strcat(combinedStrings, componentStringOfParams);
      }
      else
      {
          // append new string to current string.
          // with the new format, there is no need for comma between tuples.
          // <_DELIM_>fullpath,type,value</_DELIM_><_DELIM_>fullpath,type,value</_DELIM_>
          UINT32 totalLen = strlen(combinedStrings)+len+1;
          combinedStrings = cmsMem_realloc(combinedStrings, totalLen);
          strcat(combinedStrings, componentStringOfParams);
      }

      *result = combinedStrings;
   }
}

BcmRet zbus_out_getChangedParams(char **componentStringOfChangedParams)
{
    SysdirCompNode *cList, *p;
    char *result = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        char *componentStringOfParams=NULL;

        bcmuLog_notice("getChangedParams for %s", p->compName);
        ret = zbus_out_mdmOp(p->compName, BCM_DATABASEOP_GET_CHANGED_PARAMS_LOCAL, NULL, &componentStringOfParams);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_notice("Failed to get changed params for %s, ret=%d", p->compName, ret);
            CMSMEM_FREE_BUF_AND_NULL_PTR(result);
            break;
        }

        if (componentStringOfParams != NULL)
        {
            // Note that componentStringOfParams might be an empty string.
            // combine_componentStringOfParams() will handle it, but the
            // buffer still needs to be freed.
            combine_componentStringOfParams(&result, componentStringOfParams);
            CMSMEM_FREE_BUF_AND_NULL_PTR(componentStringOfParams);
        }
    }
    sysdir_ns_freeCompNodes(&cList);

    if (ret == BCMRET_SUCCESS)
        *componentStringOfChangedParams = result;

    return ret;
}

BcmRet zbus_out_clearAllParamValueChanges(void)
{
    SysdirCompNode *cList, *p;
    BcmRet ret = BCMRET_SUCCESS;

    cList = sysdir_ns_getAllRemoteComponents();
    for (p = cList; p != NULL; p = p->next)
    {
        bcmuLog_debug("clear all params value changed for  %s", p->compName);
        ret = zbus_out_mdmOp(p->compName, BCM_DATABASEOP_CLEAR_ALL_PARAM_VALUE_CHANGES_LOCAL, NULL, NULL);
        if (ret != BCMRET_SUCCESS)
        {
            bcmuLog_error("Failed to clear all params value changed for %s, ret=%d", p->compName, ret);
            break;
        }
    }
    sysdir_ns_freeCompNodes(&cList);
    return ret;
}
