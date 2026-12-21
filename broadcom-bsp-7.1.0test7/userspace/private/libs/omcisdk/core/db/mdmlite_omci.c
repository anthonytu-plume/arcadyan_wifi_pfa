/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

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


/*****************************************************************************
*    Description:
*
*      OMCI application related mdm-lite helper functions.
*
*      Portions of this code may have been modified by generative ai.
*
*****************************************************************************/


/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"

#include "mdmlite_api.h"
#include "mdmlite_glue.h"
#include "mdmlite_local.h"
#include "omciobj_defs.h"
#include "omcime_defs.h"
#include "omciutl_cmn.h"
#include "omci_schema_data.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCIMIB_PRINTBUF_MAX 512000
#define OMCIMIB_MUTEX_LOCK_MAX 3

typedef struct
{
    UBOOL8 initialized;
    pthread_t self;
    int count;
    pthread_mutex_t m;
#ifdef OMCI_PROFILING_ENABLE
    CmsTimestamp lockTms;
    CmsTimestamp unlockTms;
#endif /* OMCI_PROFILING_ENABLE */
} omciMibMutex_t;


/* ---- Macros ------------------------------------------------------------ */

#define omcimib_assert(expr) \
  omcimib_assertFunc(__FILE__, __LINE__, #expr, (expr))

/* #define OMCIMIB_DEBUG 1 */
#ifdef OMCIMIB_DEBUG
#define omcimib_print omciPrintf
#else
#define omcimib_print(argu, arg1...)
#endif  /* OMCIMIB_DEBUG */


/* ---- Private Function Prototypes --------------------------------------- */

#ifndef CONFIG_OMCI_MIB_DT
extern void omciSchemaInitFromGeneratedData(void);
static void omcimib_assertFunc(const char *filename, UINT32 lineNumber,
  const char *exprString, SINT32 expr);
static void omcimib_initLock(void);
static void omcimib_deleteLock(void);
static CmsRet omcimib_mdmInit(void);
static void omciMib_populateOidNodePtrTable(void);
#ifdef OMCI_SCHEMA_TABLE_OBJECT_COUNT
static void linkTableObjectsToParents(_MdmObjectNode *meNodes);
static CmsRet createTableObjectInstanceHeads(void);
#endif
#endif /* CONFIG_OMCI_MIB_DT */


/* ---- Public Variables -------------------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

_MdmObjectNode *OidNodePtrTable[OMCI_MAX_OID + 1];
#ifndef CONFIG_OMCI_MIB_DT
static omciMibMutex_t OmciMibMutex;
#endif /* CONFIG_OMCI_MIB_DT */


/* ---- Functions --------------------------------------------------------- */

#ifndef CONFIG_OMCI_MIB_DT
/*****************************************************************************
*  FUNCTION:  omcimib_assertFunc
*  PURPOSE:   Assert function.
*  PARAMETERS:
*      filename - file name of assertion location.
*      lineNumber - line number of assertion location.
*      exprString - expression string.
*      expr - expression.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void omcimib_assertFunc(const char *filename, UINT32 lineNumber,
  const char *exprString, SINT32 expr)
{
    pid_t pid;
    int rc;

    if (expr == 0)
    {
        mdmlite_error("Assertion \"%s\" failed at %s:%d",
          exprString, filename, lineNumber);

        pid = getpid();
        if ((rc = kill(pid, SIGABRT)) < 0)
        {
            mdmlite_error("invalid pid(%d)", pid);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omcimib_initLock
*  PURPOSE:   Create OMCI MIB lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static void omcimib_initLock(void)
{
    pthread_mutexattr_t attr;

    OmciMibMutex.count = 0;

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&OmciMibMutex.m, &attr);
    OmciMibMutex.initialized = 1;
}

/*****************************************************************************
*  FUNCTION:  omcimib_deleteLock
*  PURPOSE:   Delete OMCI MIB lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static void omcimib_deleteLock(void)
{
    pthread_mutex_destroy(&OmciMibMutex.m);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_lockMib
*  PURPOSE:   Get the OMCI MIB lock for access.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_lockMib(void)
{
    pthread_mutex_lock(&OmciMibMutex.m);
    OmciMibMutex.self = pthread_self();
    OmciMibMutex.count++;
#ifdef OMCI_PROFILING_ENABLE
    omciTms_get(&OmciMibMutex.lockTms);
#endif /* OMCI_PROFILING_ENABLE */
    omcimib_assert(OmciMibMutex.count <= OMCIMIB_MUTEX_LOCK_MAX);
}

/*****************************************************************************
*  FUNCTION:  omcimib_unlock
*  PURPOSE:   Release the OMCI MIB lock for access.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef OMCI_PROFILING_ENABLE
void mibWrapper_unlockMibTrace(const char *funcName)
#else /* OMCI_PROFILING_ENABLE */
void mibWrapper_unlockMib(void)
#endif /* OMCI_PROFILING_ENABLE */
{
#ifdef OMCI_PROFILING_ENABLE
    UINT32 deltaMs = 0;

    omciTms_get(&OmciMibMutex.unlockTms);
    deltaMs = omciTms_deltaInMilliSeconds(&OmciMibMutex.unlockTms,
      &OmciMibMutex.lockTms);
    if (deltaMs >= OMCIMIB_MUTEX_TIMER_MAX)
    {
        omciPrintf("[OMCIPROF] %s: long omcimib lock time %d ms\n",
          funcName, deltaMs);
    }
#endif /* OMCI_PROFILING_ENABLE */

    /* coverity[missing_lock] */
    omcimib_assert(OmciMibMutex.self == pthread_self());
    OmciMibMutex.count--;
    omcimib_assert(OmciMibMutex.count >= 0);
    pthread_mutex_unlock(&OmciMibMutex.m);
}

#ifdef OMCI_SCHEMA_TABLE_OBJECT_COUNT
/*****************************************************************************
*  FUNCTION:  populateChildNodes
*  PURPOSE:   Populate childObjNodes array for a parent ME with its table
*             object children using direct OID-based node lookup.
*  PARAMETERS:
*      parentNode - Parent ME node whose childObjNodes array will be populated.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void populateChildNodes(_MdmObjectNode *parentNode)
{
    UINT32 k, childIdx;
    _MdmObjectNode *tableNode = NULL;
    const OmciTableObjectInfo_t *tableInfo = NULL;

    childIdx = 0;

    /* Iterate through table objects and find children of this parent. */
    for (k = 0; k < OMCI_SCHEMA_TABLE_OBJECT_COUNT; k++)
    {
        tableInfo = &omciTableObjectInfoTable[k];

        /* Skip if not a child of this parent. */
        if (tableInfo->parentOid != parentNode->oid)
        {
            continue;
        }

        tableNode = mdmlite_getObjectNode(tableInfo->tableOid);

        if (tableNode == NULL)
        {
            mdmlite_error("Table object OID %u not found",
              tableInfo->tableOid);
            continue;
        }

        /* Copy the table object node into childObjNodes array. */
        (void)memcpy_s(&parentNode->childObjNodes[childIdx],
          sizeof(_MdmObjectNode), tableNode, sizeof(_MdmObjectNode));
        /* Update parent pointer in the copied node. */
        parentNode->childObjNodes[childIdx].parent = parentNode;
        /*
         * Update OidNodePtrTable to point to the copy, not the original.
         * This ensures mdmlite_getObjectNode() returns the same node that
         * _createSubTree uses when recursing through childObjNodes.
         */
        mdmlite_setObjectNode(&parentNode->childObjNodes[childIdx]);
        childIdx++;
    }
}

/*****************************************************************************
*  FUNCTION:  linkTableObjectsToParents
*  PURPOSE:   Allocate childObjNodes arrays for parent MEs and populate them
*             with table object nodes using pre-calculated numChildObjNodes.
*  PARAMETERS:
*      meNodes - Array of all ME object nodes.
*  RETURNS:
*      None.
*  NOTES:
*      Uses numChildObjNodes from omciObjectInfoTable (pre-calculated by JSON
*      generator) instead of counting at runtime. This eliminates one full pass
*      through the table object list.
*****************************************************************************/
static void linkTableObjectsToParents(_MdmObjectNode *meNodes)
{
    UINT32 i, j;
    _MdmObjectNode *parentNode = NULL;

    /* Allocate childObjNodes arrays for parent MEs with table objects. */
    for (i = 0; i < OMCI_SCHEMA_OBJECT_COUNT; i++)
    {
        parentNode = &meNodes[i];

        /* Skip nodes without children (numChildObjNodes pre-calculated). */
        if (parentNode->numChildObjNodes == 0)
        {
            continue;
        }

        /* Allocate child array. */
        parentNode->childObjNodes = (_MdmObjectNode*)mdmlite_alloc(
          sizeof(_MdmObjectNode) * parentNode->numChildObjNodes);

        if (parentNode->childObjNodes == NULL)
        {
            mdmlite_error("mdmlite_alloc childObjNodes failed for oid=%u",
              parentNode->oid);

            /* Clean up previously allocated childObjNodes. */
            for (j = 0; j < i; j++)
            {
                if (meNodes[j].childObjNodes != NULL)
                {
                    mdmlite_free(meNodes[j].childObjNodes);
                    meNodes[j].childObjNodes = NULL;
                    meNodes[j].numChildObjNodes = 0;
                }
            }
            return;
        }

        memset(parentNode->childObjNodes, 0,
          sizeof(_MdmObjectNode) * parentNode->numChildObjNodes);

        /* Populate childObjNodes with table objects using direct OID lookup. */
        populateChildNodes(parentNode);
    }
}

/*****************************************************************************
*  FUNCTION:  createTableObjectInstanceHeads
*  PURPOSE:   Create instance heads for table objects (instanceDepth=2).
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet - CMSRET_SUCCESS or error code.
*  NOTES:
*      Table objects need an instHead with iidStack=[0] (parent ME instance 0).
*      We can't use mdmlite_createSubTree() recursion here because parent MEs
*      are already initialized from the root createSubTree call.
*****************************************************************************/
static CmsRet createTableObjectInstanceHeads(void)
{
    const OmciTableObjectInfo_t *tableInfo = NULL;
    _MdmObjectNode *tableNode = NULL;
    _InstanceHeadNode *instHead = NULL;
    InstanceIdStack tableIidStack;
    UINT32 i;
    CmsRet ret = CMSRET_SUCCESS;

    for (i = 0; i < OMCI_SCHEMA_TABLE_OBJECT_COUNT; i++)
    {
        tableInfo = &omciTableObjectInfoTable[i];
        tableNode = mdmlite_getObjectNode(tableInfo->tableOid);

        if (tableNode != NULL && tableNode->objData == NULL)
        {
            instHead = (_InstanceHeadNode*)mdmlite_alloc(sizeof(_InstanceHeadNode));
            if (instHead == NULL)
            {
                mdmlite_error("Failed to allocate instHead for table OID %u",
                  tableInfo->tableOid);
                ret = CMSRET_RESOURCE_EXCEEDED;
                break;
            }

            /* Initialize the instance head with parent ME's iidStack[0]. */
            memset(&tableIidStack, 0, sizeof(tableIidStack));
            PUSH_INSTANCE_ID(&tableIidStack, 0); /* Parent ME instance 0. */

            instHead->nextInstanceIdToAssign = 1;
            instHead->iidStack = tableIidStack;
            instHead->next = NULL;

            /*
             * Link directly to objNode->objData since it's the first
             * (and only) instHead.
             */
            tableNode->objData = instHead;
        }
        else if (tableNode == NULL)
        {
            mdmlite_error("Failed to get table object node for OID %u",
              tableInfo->tableOid);
            ret = CMSRET_INTERNAL_ERROR;
            break;
        }
        /* If tableNode->objData != NULL, instHead already exists - skip. */
    }

    return ret;
}

#endif /* OMCI_SCHEMA_TABLE_OBJECT_COUNT */

/*****************************************************************************
*  FUNCTION:  omciMib_populateOidNodePtrTable
*  PURPOSE:   Build _MdmObjectNode tree from JSON-generated schema and
*             populate OidNodePtrTable[] so mdmlite_getObjectNode() and
*             mdmlite_createSubTree() work with JSON-based schema.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Allocates one root node (G_988, MDMOID_G_988) and one node per ME/table
*      object from omciObjectInfoTable/omciParamInfoTable. Parent ME nodes
*      have instanceDepth=1 and OBN_INSTANCE_NODE set. Table objects are set
*      as children of their parent MEs (instanceDepth=2) using
*      omciTableObjectInfoTable mapping.
*****************************************************************************/
static void omciMib_populateOidNodePtrTable(void)
{
    _MdmObjectNode *root = NULL;
    _MdmObjectNode *meNodes = NULL;
    UINT32 paramIdx = 0;
    UINT32 i, j, k;
    UINT32 numParentMEs = OMCI_SCHEMA_OBJECT_COUNT;
    const OmciObjectInfo_t *objInfo = NULL;
    _MdmObjectNode *objNode = NULL;
    _MdmParamNode *params = NULL;
    const OmciParamInfo_t *pInfo = NULL;
    _MdmParamNode *p = NULL;
    _MdmObjectNode *tableNode = NULL;
    _MdmObjectNode *parentNode = NULL;

#ifdef OMCI_SCHEMA_TABLE_OBJECT_COUNT
    numParentMEs -= OMCI_SCHEMA_TABLE_OBJECT_COUNT;
#endif

    root = (_MdmObjectNode*)mdmlite_alloc(sizeof(_MdmObjectNode));
    if (root == NULL)
    {
        mdmlite_error("mdmlite_alloc root failed");
        return;
    }

    memset(root, 0, sizeof(_MdmObjectNode));

    root->oid = MDMOID_G_988;
    root->name = (char*)"G_988";
    root->instanceDepth = 0;
    root->parent = NULL;
    root->numParamNodes = 0;
    root->params = NULL;
    root->numChildObjNodes = (UINT16)numParentMEs;
    root->childObjNodes = NULL;  /* Set after meNodes allocated. */

    meNodes = (_MdmObjectNode*)mdmlite_alloc(sizeof(_MdmObjectNode) *
      OMCI_SCHEMA_OBJECT_COUNT);
    if (meNodes == NULL)
    {
        mdmlite_error("mdmlite_alloc meNodes failed");
        mdmlite_free(root);
        return;
    }

    memset(meNodes, 0, sizeof(_MdmObjectNode) * OMCI_SCHEMA_OBJECT_COUNT);
    root->childObjNodes = meNodes;

    /* 1: Create all object nodes (parent MEs + table objects). */
    for (i = 0; i < OMCI_SCHEMA_OBJECT_COUNT; i++)
    {
        objInfo = &omciObjectInfoTable[i];
        objNode = &meNodes[i];
        params = NULL;

        objNode->oid = (MdmObjectId)objInfo->oid;
        objNode->name = (char*)objInfo->objectName;
        objNode->flags = OBN_INSTANCE_NODE;
        /* Default for parent MEs, updated for table objects below. */
        objNode->instanceDepth = 1;
        /* Default to root, updated for table objects below. */
        objNode->parent = root;
        objNode->numParamNodes = (UINT16)objInfo->totalParams;
        /* Use pre-calculated value from JSON generator. */
        objNode->numChildObjNodes = objInfo->numChildObjNodes;
        objNode->childObjNodes = NULL;
        objNode->objData = NULL;

        if (objInfo->totalParams > 0)
        {
            params = (_MdmParamNode*)mdmlite_alloc(sizeof(_MdmParamNode) *
              objInfo->totalParams);
            if (params == NULL)
            {
                mdmlite_error("mdmlite_alloc params failed oid=%u",
                  objInfo->oid);

                /* Free previously allocated params in this loop. */
                for (j = 0; j < i; j++)
                {
                    if (meNodes[j].params != NULL)
                    {
                        mdmlite_free(meNodes[j].params);
                        meNodes[j].params = NULL;
                    }
                }

                /* Free meNodes and root */
                mdmlite_free(meNodes);
                mdmlite_free(root);
                return;
            }

            memset(params, 0, sizeof(_MdmParamNode) * objInfo->totalParams);
            objNode->params = params;

            for (j = 0; j < objInfo->totalParams; j++)
            {
                pInfo = &omciParamInfoTable[paramIdx + j];
                p = &params[j];

                p->name = pInfo->paramName;
                p->parent = (_MdmObjectNode*)objNode;
                p->type = (_MdmParamTypes) pInfo->type;
                p->flags = (pInfo->writable ? PRN_WRITABLE : 0) |
                  (pInfo->isSensitive ? PRN_SENSITIVE : 0);
                p->offsetInObject = (UINT16)pInfo->offsetInObject;
                p->defaultValue = pInfo->defaultValue;
                p->suggestedValue = NULL;
                p->vData.min = (void*)(uintptr_t) pInfo->minVal;
                p->vData.max = (void*)(uintptr_t) pInfo->maxVal;
            }
        }

        paramIdx += objInfo->totalParams;
        mdmlite_setObjectNode(objNode);
    }

#ifdef OMCI_SCHEMA_TABLE_OBJECT_COUNT
    /*
     * 2: Set up parent-child relationships for table objects using
     *    direct OID lookups.
     */
    for (k = 0; k < OMCI_SCHEMA_TABLE_OBJECT_COUNT; k++)
    {
        const OmciTableObjectInfo_t *tableInfo = &omciTableObjectInfoTable[k];

        tableNode = mdmlite_getObjectNode(tableInfo->tableOid);
        parentNode = mdmlite_getObjectNode(tableInfo->parentOid);

        if (tableNode == NULL || parentNode == NULL)
        {
            mdmlite_error("OID lookup failed: parent OID=%u, table OID=%u",
              tableInfo->parentOid, tableInfo->tableOid);
            continue;
        }

        /* Update table object to be child of parent ME. */
        tableNode->parent = parentNode;
        tableNode->instanceDepth = 2;  /* Nested under parent ME. */
    }

    /*
     * 3: Allocate and populate childObjNodes arrays for parent MEs.
     *    numChildObjNodes is pre-calculated in omciObjectInfoTable.
     */
    linkTableObjectsToParents(meNodes);

#endif /* OMCI_SCHEMA_TABLE_OBJECT_COUNT */

    mdmlite_setObjectNode(root);
}

/*****************************************************************************
*  FUNCTION:  omcimib_mdmInit
*  PURPOSE:   OMCI MIB schema (not the actual instances) initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet omcimib_mdmInit(void)
{
    _MdmObjectNode *rootObjNode = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    omcimib_initLock();

    /*
     * Initialize schema tree from JSON-generated OmciObjectInfo_t and
     * OmciParamInfo_t arrays. Populates omciSchemaNodePtrTable for
     * retrieval.
     */
    omciSchemaInitFromGeneratedData();

    /*
     * Build _MdmObjectNode tree and OidNodePtrTable[] from same data so
     * mdmlite_getObjectNode() and mdmlite_createSubTree() work.
     */
    omciMib_populateOidNodePtrTable();

    /*
     * Create the actual ME instance tree. This populates objNode->objData
     * for all MEs so instance creation works.
     */
    rootObjNode = mdmlite_getObjectNode(MDMOID_G_988);
    if (rootObjNode != NULL)
    {
        ret = mdmlite_createSubTree(rootObjNode, 0, NULL, &iidStack,
          NULL, NULL);
        if (ret != CMSRET_SUCCESS)
        {
            mdmlite_error("mdmlite_createSubTree failed for root, ret=%d", ret);
        }

#ifdef OMCI_SCHEMA_TABLE_OBJECT_COUNT
        /* Create instance heads for table objects. */
        if (ret == CMSRET_SUCCESS)
        {
            ret = createTableObjectInstanceHeads();
        }
#endif /* OMCI_SCHEMA_TABLE_OBJECT_COUNT */
    }
    else
    {
        mdmlite_error("Failed to get root object node for MDMOID_G_988");
        ret = CMSRET_INTERNAL_ERROR;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpMib
*  PURPOSE:   Dump the entire OMCI MIB. Sensitive attributes are redacted
*             unless OMCI_SECDATA_DEBUG is defined.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpMib(void)
{
    char *printBuf;
    UINT32 len = OMCIMIB_PRINTBUF_MAX;

    printBuf = mdmlite_alloc(OMCIMIB_PRINTBUF_MAX);
    if (printBuf == NULL)
    {
        mdmlite_error("mdmlite_alloc(%d) failed", OMCIMIB_PRINTBUF_MAX);
        return;
    }

    mdmlite_serializeObjectToBuf(MDMOID_G_988, printBuf, &len);
    omciPrintf("%s\n", printBuf);
    mdmlite_free(printBuf);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpObjectId
*  PURPOSE:   Dump a mdmObj based on the specified oid.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpObjectId(MdmObjectId oid)
{
    mdmlite_dumpObject(oid);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_dumpObject
*  PURPOSE:   Dump a mdmObj.
*  PARAMETERS:
*      mdmObj - mdm object pointer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_dumpObject(const void *mdmObj)
{
    MdmObjectId oid;

    oid =(unsigned int)(*((MdmObjectId*)mdmObj));
    mdmlite_dumpObject(oid);
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_initMib
*  PURPOSE:   OMCI MIB init function.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibWrapper_initMib(void)
{
    omcimib_print("%s()\n", __FUNCTION__);
    return omcimib_mdmInit();
}

/*****************************************************************************
*  FUNCTION:  mibWrapper_cleanUpMib
*  PURPOSE:   OMCI MIB exit function.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibWrapper_cleanUpMib(void)
{
    omcimib_print("%s()\n", __FUNCTION__);
    omcimib_deleteLock();
}

#endif /* CONFIG_OMCI_MIB_DT */

/*****************************************************************************
*  FUNCTION:  omcimib_lckcheck
*  PURPOSE:   Verify the caller has the lock.
*  PARAMETERS:
*      funcName - function name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omcimib_lckcheck(const char *funcName __attribute__((unused)))
{
#ifndef CONFIG_OMCI_MIB_DT
    if (OmciMibMutex.count == 0)
    {
        mdmlite_error("omcimib lock required for %s\n", funcName);
    }
#endif /* CONFIG_OMCI_MIB_DT */
}

/*****************************************************************************
*  FUNCTION:  mdmlite_getMaxOid
*  PURPOSE:   Get the maximum oid value of OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      The maximum oid value.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 mdmlite_getMaxOid(void)
{
    return OMCI_MAX_OID;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_getObjectNode
*  PURPOSE:   Get the OidNodePtrTable[] entry of the specified oid.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      _MdmObjectNode.
*  NOTES:
*      None.
*****************************************************************************/
_MdmObjectNode *mdmlite_getObjectNode(MdmObjectId oid)
{
    if (oid > mdmlite_getMaxOid())
    {
        mdmlite_error("Invalid oid %d (max=%d)", oid, mdmlite_getMaxOid());
        return NULL;
    }

    return (OidNodePtrTable[oid]);
}

/*****************************************************************************
*  FUNCTION:  mdmlite_setObjectNode
*  PURPOSE:   Initialize OidNodePtrTable[] with objNode pointer.
*  PARAMETERS:
*      objNodeP - pointer to objNode from the schema table.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mdmlite_setObjectNode(_MdmObjectNode *objNodeP)
{
    if (objNodeP->oid > mdmlite_getMaxOid())
    {
        mdmlite_error("Invalid oid %d (max=%d)", objNodeP->oid,
          mdmlite_getMaxOid());
        return;
    }

    OidNodePtrTable[objNodeP->oid] = objNodeP;
}

/*****************************************************************************
*  FUNCTION:  mdmlite_traverseOidNodes
*  PURPOSE:   Traverse the object node table OidNodePtrTable[].
*  PARAMETERS:
*      cbFunc - callback function.
*      cbContext - callback context.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mdmlite_traverseOidNodes(_MdmNodeTraverseCallback cbFunc, void *cbContext)
{
    _MdmObjectNode *objNodeP;
    UINT32 i;

    for (i = 0; i <= mdmlite_getMaxOid(); i++)
    {
        if (OidNodePtrTable[i] != NULL)
        {
            objNodeP = OidNodePtrTable[i];
            if (cbFunc != NULL)
            {
                cbFunc(objNodeP, NULL, cbContext);
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  mdmlite_getOidInfo
*  PURPOSE:   Get the oid info entry of the specified oid.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      _MdmOidInfoEntry.
*  NOTES:
*      None.
*****************************************************************************/
_MdmOidInfoEntry *mdmlite_getOidInfo(MdmObjectId oid)
{
    static _MdmOidInfoEntry oidInfoEntry = {0};

    oidInfoEntry.oid = oid;
    /* Point to global name. */
    oidInfoEntry.fullPath = omciUtl_getObjName(oid);

    return &oidInfoEntry;
}

