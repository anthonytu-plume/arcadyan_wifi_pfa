/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      OMCI object operation/manipulation APIs.
*      Note: functions in this file do not operate on the OMCI data tree.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omciutl_cmn.h"
#include "owsvc_api.h"
#include "omciobj_ops.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCIOBJ_DUMPBUF_MAXLEN 2048

typedef struct
{
    char *paramNameP;
    void *inValP;
    void **outValPP;
    OmciParamInfo_t *outParamInfoP;
} OmciObjParamOpsContext;

typedef struct
{
    char *bufP;
    UINT32 offset;
    UINT32 max;
} OmciObjParamDumpContext;

typedef struct
{
    void *refObjP;
} OmciObjOpsContext;

typedef struct
{
    BcmRet ret;
    union
    {
        OmciObjParamOpsContext ops;
        OmciObjParamDumpContext dump;
        /* Object operations. */
        OmciObjOpsContext oops;
    };
} OmciObjParamContext;

typedef UBOOL8 (*OmciObjTravCmpFunc)(void *objP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
typedef UBOOL8 (*OmciObjTravActFunc)(void *objP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet getNthParamInfo(UINT16 oid, UINT32 paramIdx,
  OmciParamInfo_t **paramInfoPP);
static UBOOL8 setParamByName(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static UBOOL8 getParamByName(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static BcmRet setParamStr(void *omciObjP, OmciParamInfo_t *paramInfoP,
  char *strValP);
static UBOOL8 setParamDefaultVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static UBOOL8 freeParamMem(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static UBOOL8 dumpParam(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static UBOOL8 dupParam(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP);
static void travCompParams(void *omciObjP, OmciObjTravCmpFunc cmpFunc,
  OmciObjTravActFunc actFunc, OmciObjParamContext *ctxP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getNthParamInfo
*  PURPOSE:   Get parameter info based on paramIdx.
*  PARAMETERS:
*      oid - OMCI object id.
*      paramIdx - 0-based parameter index.
*      paramInfoPP - pointer to the parameter schema.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet getNthParamInfo(UINT16 oid, UINT32 paramIdx,
  OmciParamInfo_t **paramInfoPP)
{
    OmciParamInfo_t *attrInfoListP = NULL;
    UINT32 paramNum = 0;
    BcmRet ret = BCMRET_SUCCESS;

    /* Find number of attributes. */
    if ((ret = omciUtl_getOmciSchemaParamsInfo(oid, &attrInfoListP,
      (SINT32*)&paramNum)) != BCMRET_SUCCESS)
    {
        omciLog_error("getOmciSchemaParamsInfo() failed, oid=%u", oid);
        return ret;
    }

    if (paramIdx >= paramNum)
    {
        omciLog_error("Invalid paramIdx=%u, oid=%u, paramNum=%u",
          paramIdx, oid, paramNum);
        return BCMRET_INVALID_ARGUMENTS;
    }

    *paramInfoPP = &attrInfoListP[paramIdx];

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  setParamByName
*  PURPOSE:   Set a parameter value to the object based on parameter name.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 setParamByName(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (omciUtl_strcasecmp(ctxP->ops.paramNameP, paramInfoP->paramName) == 0)
    {
        /* Found match. */

        if ((ret = omciObj_setParamVal(omciObjP, paramInfoP, ctxP->ops.inValP))
          != BCMRET_SUCCESS)
        {
            omciLog_error("omciObj_setParamVal() failed, paramName=%s",
              paramInfoP->paramName);
        }

        ctxP->ret = ret;

        /* Stop traversing. */
        return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  getParamByName
*  PURPOSE:   Get a parameter value from the object based on parameter name.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getParamByName(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (omciUtl_strcasecmp(ctxP->ops.paramNameP, paramInfoP->paramName) == 0)
    {
        /* Found match. */

        if ((ret = omciObj_getParamVal(omciObjP, paramInfoP, ctxP->ops.outValPP))
          != BCMRET_SUCCESS)
        {
            omciLog_error("omciObj_getParamVal() failed, paramName=%s",
              paramInfoP->paramName);
        }

        if (ctxP->ops.outParamInfoP != NULL)
        {
            memcpy(ctxP->ops.outParamInfoP, paramInfoP,
              sizeof(OmciParamInfo_t));
        }

        ctxP->ret = ret;

        /* Stop traversing. */
        return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  setParamStr
*  PURPOSE:   Convert a string format param and set to the object.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      strValP - pointer to the parameter string.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet setParamStr(void *omciObjP, OmciParamInfo_t *paramInfoP,
  char *strValP)
{
    BcmRet ret = BCMRET_SUCCESS;

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_DATE_TIME:
        case OMCI_ATTR_TYPE_BASE64:
        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            ret = omciObj_setParamVal(omciObjP, paramInfoP, strValP);
            break;
        }
        case OMCI_ATTR_TYPE_SINT:
        {
            SINT32 val = 0;

            ret = (BcmRet)omciUtl_strtol(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciObj_setParamVal(omciObjP, paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_UINT:
        {
            UINT32 val = 0;

            ret = (BcmRet)omciUtl_strtoul(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciObj_setParamVal(omciObjP, paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_LONG64:
        {
            SINT64 val = 0;

            ret = (BcmRet)omciUtl_strtol64(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciObj_setParamVal(omciObjP, paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_UINT64:
        {
            UINT64 val = 0;

            ret = (BcmRet)omciUtl_strtoul64(strValP, NULL, 0, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciObj_setParamVal(omciObjP, paramInfoP, &val);
            break;
        }
        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            UBOOL8 val = FALSE;

            ret = omciUtl_strToBool(strValP, &val);
            ret = (ret != BCMRET_SUCCESS) ? ret :
              omciObj_setParamVal(omciObjP, paramInfoP, &val);
            break;
        }
        default:
        {
            omciLog_error("Invalid type, paramName=%s, type=%d",
              paramInfoP->paramName, paramInfoP->type);
            ret = BCMRET_INTERNAL_ERROR;
            break;
        }
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Set failed, paramName=%s type=%d, ret=%d",
          paramInfoP->paramName, paramInfoP->type, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setParamDefaultVal
*  PURPOSE:   Set parameter default value.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 setParamDefaultVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (paramInfoP->defaultValue != NULL)
    {
        if ((ret = setParamStr(omciObjP, paramInfoP, paramInfoP->defaultValue))
          != BCMRET_SUCCESS)
        {
            omciLog_error("setParamStr() failed, ret=%d", ret);
            ctxP->ret = (ctxP->ret != BCMRET_SUCCESS) ? ctxP->ret : ret;
        }
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  freeParamMem
*  PURPOSE:   Free pointer type parameter memory.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 freeParamMem(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP __attribute__((unused)))
{
    if (isParamPtrType(paramInfoP->type) == TRUE)
    {
        UINT8 *objP = (UINT8*)omciObjP;
        void *dstValP = &(objP[paramInfoP->offsetInObject]);

        omciMem_free((void*)(*(char**)dstValP));
        *(char**)dstValP = NULL;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  dupParam
*  PURPOSE:   Duplicate parameter value from the object in ctxP (src) to
*             omciObjP (dst).
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dupParam(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP __attribute__((unused)))
{
    UINT8 *srcObjP = (UINT8*)(ctxP->oops.refObjP);
    void *srcValP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (isParamPtrType(paramInfoP->type) == TRUE)
    {
        srcValP = &(srcObjP[paramInfoP->offsetInObject]);
        srcValP = (void*)(*(void**)srcValP);
    }
    else
    {
        srcValP = &(srcObjP[paramInfoP->offsetInObject]);
    }

    if ((ret = omciObj_setParamVal(omciObjP, paramInfoP, srcValP))
      != BCMRET_SUCCESS)
    {
        omciLog_error("omciObj_setParamVal() failed, paramName=%s",
          paramInfoP->paramName);

        /* Stop traversing. */
        ctxP->ret = ret;
        return FALSE;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  dumpParam
*  PURPOSE:   Dump parameter in an object.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      ctxP - callback context.
*  RETURNS:
*      TRUE to continue traversing, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpParam(void *omciObjP, OmciParamInfo_t *paramInfoP,
  OmciObjParamContext *ctxP)
{
    UINT8 *objP = (UINT8*)omciObjP;
    void *vvalP = (void*)&(objP[paramInfoP->offsetInObject]);
    OmciObjParamDumpContext *dumpCtxP = (OmciObjParamDumpContext*)&(ctxP->dump);
    char valBuf[BUFLEN_32] = {0};
    char *valBufP = valBuf;

#ifndef OMCI_SECDATA_DEBUG
    if (paramInfoP->isSensitive)
    {
        valBufP = "<redacted>";
    }
    else
#endif /* OMCI_SECDATA_DEBUG */
    {
        switch (paramInfoP->type)
        {
            case OMCI_ATTR_TYPE_STRING:
            case OMCI_ATTR_TYPE_HEXBINARY:
            {
                char **valPP = (char**)vvalP;

                valBufP = (*valPP != NULL) ? (*valPP) : "(null)";
                break;
            }
            case OMCI_ATTR_TYPE_SINT:
            {
                SINT32 *valP = (SINT32*)vvalP;
                SINT32 val = (*valP);

                snprintf(valBuf, sizeof(valBuf), "%d", val);
                break;
            }
            case OMCI_ATTR_TYPE_UINT:
            {
                UINT32 *valP = (UINT32*)vvalP;
                UINT32 val = (*valP);

                snprintf(valBuf, sizeof(valBuf), "%u", val);
                break;
            }
            case OMCI_ATTR_TYPE_LONG64:
            {
                SINT64 *valP = (SINT64*)vvalP;
                SINT64 val = (*valP);

                snprintf(valBuf, sizeof(valBuf), "%" PRId64, val);
                break;
            }
            case OMCI_ATTR_TYPE_UINT64:
            {
                UINT64 *valP = (UINT64*)vvalP;
                UINT64 val = (*valP);

                snprintf(valBuf, sizeof(valBuf), "%" PRIu64 , val);
                break;
            }
            case OMCI_ATTR_TYPE_BOOLEAN:
            {
               UBOOL8 *valP = (UBOOL8*)vvalP;
               UBOOL8 val = (*valP);

               snprintf(valBuf, sizeof(valBuf), "%s", (val ? "TRUE" : "FALSE"));
               break;
            }
            default:
            {
                omciLog_error("Invalid type, paramName=%s, type=%d",
                  paramInfoP->paramName, paramInfoP->type);
               break;
            }
        }
    }

    if (dumpCtxP->bufP != NULL)
    {
        SINT32 wrote;

        wrote = snprintf(&(dumpCtxP->bufP[dumpCtxP->offset]),
          (dumpCtxP->max > dumpCtxP->offset) ?
          (dumpCtxP->max - dumpCtxP->offset) : 0,
          "  %s: ",
          paramInfoP->paramName);
        if ((wrote > 0) && (dumpCtxP->offset + (UINT32)wrote < dumpCtxP->max))
        {
            dumpCtxP->offset += (UINT32)wrote;
        }
        else
        {
            dumpCtxP->offset = dumpCtxP->max - 1;
        }

        wrote = snprintf(&(dumpCtxP->bufP[dumpCtxP->offset]),
          (dumpCtxP->max > dumpCtxP->offset) ?
          (dumpCtxP->max - dumpCtxP->offset) : 0,
          "%s\n", valBufP);
        if ((wrote > 0) && (dumpCtxP->offset + (UINT32)wrote < dumpCtxP->max))
        {
            dumpCtxP->offset += (UINT32)wrote;
        }
        else
        {
            dumpCtxP->offset = dumpCtxP->max - 1;
        }
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  travCompParams
*  PURPOSE:   Traverse parameters in an object.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      cmpFunc - user supplied compare function.
*      actFunc - user supplied action function.
*      ctxP - callback context.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void travCompParams(void *omciObjP, OmciObjTravCmpFunc cmpFunc,
  OmciObjTravActFunc actFunc, OmciObjParamContext *ctxP)
{
    UINT16 oid = OID((OmciGenObject*)omciObjP);
    OmciParamInfo_t *attrInfoListP = NULL;
    OmciParamInfo_t *paramInfoP = NULL;
    UINT32 paramNum = 0;
    UBOOL8 found = FALSE;
    UBOOL8 continueB = TRUE;
    BcmRet ret = BCMRET_SUCCESS;
    UINT32 i;

    /* Find number of attributes. */
    if ((ret = omciUtl_getOmciSchemaParamsInfo(oid, &attrInfoListP,
      (SINT32*)&paramNum)) != BCMRET_SUCCESS)
    {
        omciLog_error("oid %u getOmciSchemaParamsInfo() failed", oid);
        ctxP->ret = ret;
        return;
    }

    paramInfoP = attrInfoListP;

    for (i = 0; (i < paramNum) && (continueB == TRUE); i++, paramInfoP++)
    {
        found = (cmpFunc == NULL) ? TRUE :
          cmpFunc(omciObjP, paramInfoP, ctxP);

        if ((found == TRUE) && (actFunc != NULL))
        {
            continueB = actFunc(omciObjP, paramInfoP, ctxP);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciObj_initObj
*  PURPOSE:   Instantiate an object with default values defined in schema.
*  PARAMETERS:
*      oid - object id.
*      objPP - pointer to the returned object instance.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_initObj(UINT16 oid, void **objPP)
{
    OmciGenObject *objP = NULL;
    OmciObjParamContext ctx = {.ret = BCMRET_SUCCESS};
    UINT32 objSize;
    BcmRet ret = BCMRET_SUCCESS;

    if (objPP == NULL)
    {
        omciLog_error("Invalid parameter");
        return BCMRET_INVALID_ARGUMENTS;
    }

    /* Allocate an omciObj. */
    objSize = omciUtl_getObjSize(oid);

    if (objSize == 0)
    {
        omciLog_error("Unknown oid %u (not in schema), cannot init obj", oid);
        return BCMRET_INVALID_ARGUMENTS;
    }

    if ((objP = omciMem_alloc(objSize)) == NULL)
    {
        ret = BCMRET_RESOURCE_EXCEEDED;
        omciLog_error("oid %u malloc of %u bytes failed",
          oid, objSize);
        goto out1;
    }

    /* Set oid in the object. */
    setObjOid(objP, oid);

    travCompParams(objP, NULL, setParamDefaultVal, &ctx);
    ret = ctx.ret;

out1:
    if (ret != BCMRET_SUCCESS)
    {
        omciObj_freeObj((void**)&objP);
    }
    else
    {
        *objPP = objP;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_freeObj
*  PURPOSE:   Free an object and its parameters.
*  PARAMETERS:
*      objPP - pointer to the object instance.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciObj_freeObj(void **objPP)
{
    OmciObjParamContext ctx = {.ret = BCMRET_SUCCESS};

    if ((objPP == NULL) || (*objPP == NULL))
    {
        omciLog_error("Invalid parameter");
        return;
    }

    /* Free memory allocated for parameters. */
    travCompParams(*objPP, NULL, freeParamMem, &ctx);

    /* Free memory allocated for the object. */
    omciMem_free(*objPP);
    *objPP = NULL;
}

/*****************************************************************************
*  FUNCTION:  omciObj_getParamVal
*  PURPOSE:   Get a parameter value from the object.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      valPP - pointer to the resulting parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_getParamVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  void **valPP)
{
    UINT8 *objP = NULL;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (paramInfoP == NULL) ||
      (valPP == NULL)), "Invalid input", BCMRET_INVALID_ARGUMENTS);

    objP = (UINT8*)omciObjP;
    if (isParamPtrType(paramInfoP->type) == TRUE)
    {
        void *valP = NULL;

        valP = &(objP[paramInfoP->offsetInObject]);
        valP = (void*)(*(void**)valP);
        *valPP = valP;
    }
    else
    {
        *valPP = (void*)&(objP[paramInfoP->offsetInObject]);
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciObj_setParamVal
*  PURPOSE:   Set a parameter value to the object.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramInfoP - pointer to the parameter schema.
*      inValP - pointer to the input parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_setParamVal(void *omciObjP, OmciParamInfo_t *paramInfoP,
  void *inValP)
{
    UINT8 *objP = NULL;
    void *dstValP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (paramInfoP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    if ((inValP == NULL) && !isParamPtrType(paramInfoP->type))
    {
        omciLog_error("inValP is NULL for non-pointer attribute %s",
          paramInfoP->paramName);
        return BCMRET_INVALID_ARGUMENTS;
    }

    objP = (UINT8*)omciObjP;
    dstValP = &(objP[paramInfoP->offsetInObject]);

    switch (paramInfoP->type)
    {
        case OMCI_ATTR_TYPE_STRING:
        case OMCI_ATTR_TYPE_DATE_TIME:
        case OMCI_ATTR_TYPE_BASE64:
        case OMCI_ATTR_TYPE_HEXBINARY:
        {
            char *bufP = NULL;

            if ((inValP != NULL) &&
              ((bufP = omciMem_strdup((char*)inValP)) == NULL))
            {
                omciLog_error("malloc failed, param=%s value=%s",
                  paramInfoP->paramName, (char*)inValP);
                ret = BCMRET_RESOURCE_EXCEEDED;
            }
            else
            {
                omciMem_free((void*)(*(char**)dstValP));
                *(char**)dstValP = bufP;
            }

            break;
        }
        case OMCI_ATTR_TYPE_SINT:
        case OMCI_ATTR_TYPE_UINT:
        {
            *((UINT32*)dstValP) = *((UINT32*)inValP);
            break;
        }
        case OMCI_ATTR_TYPE_LONG64:
        case OMCI_ATTR_TYPE_UINT64:
        {
            *((UINT64*)dstValP) = *((UINT64*)inValP);
            break;
        }
        case OMCI_ATTR_TYPE_BOOLEAN:
        {
            *((UBOOL8*)dstValP) = *((UBOOL8*)inValP);
            break;
        }
        default:
        {
            omciLog_error("Invalid type, paramName=%s, type=%d",
              paramInfoP->paramName, paramInfoP->type);
            ret = BCMRET_INTERNAL_ERROR;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_getParamValByName
*  PURPOSE:   Get a parameter value from the object based on parameter name.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramNameP - pointer to the parameter name.
*      paramInfoP - pointer to the resulting parameter schema.
*      valPP - pointer to the resulting parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_getParamValByName(void *omciObjP, char *paramNameP,
  OmciParamInfo_t *paramInfoP, void **valPP)
{
    OmciObjParamContext ctx = {.ret = BCMRET_OBJECT_NOT_FOUND};
    BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (paramNameP == NULL) ||
      (valPP == NULL)), "Invalid input", BCMRET_INVALID_ARGUMENTS);

    ctx.ops.inValP = NULL;
    ctx.ops.paramNameP = paramNameP;
    ctx.ops.outValPP = valPP;
    ctx.ops.outParamInfoP = paramInfoP;

    travCompParams(omciObjP, NULL, getParamByName, &ctx);
    ret = ctx.ret;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_setParamValByName
*  PURPOSE:   Set a parameter value to the object based on parameter name.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramNameP - pointer to the parameter name.
*      inValP - pointer to the input parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_setParamValByName(void *omciObjP, char *paramNameP,
  void *inValP)
{
    OmciObjParamContext ctx = {.ret = BCMRET_OBJECT_NOT_FOUND};
    BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (paramNameP == NULL) ||
      (inValP == NULL)), "Invalid input", BCMRET_INVALID_ARGUMENTS);

    ctx.ops.inValP = inValP;
    ctx.ops.paramNameP = paramNameP;
    ctx.ops.outValPP = NULL;

    travCompParams(omciObjP, NULL, setParamByName, &ctx);
    ret = ctx.ret;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_getNthParam
*  PURPOSE:   Get a parameter value based on offset.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramIdx - 0-based parameter index.
*      paramInfoP - pointer to the resulting parameter schema.
*      valPP - pointer to the resulting parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_getNthParam(void *omciObjP, UINT32 paramIdx,
  OmciParamInfo_t *paramInfoP, void **valPP)
{
    UINT16 oid;
    OmciParamInfo_t *infoP = NULL;
    BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (valPP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    oid = OID((OmciGenObject*)omciObjP);

    if (getNthParamInfo(oid, paramIdx, &infoP) != BCMRET_SUCCESS)
    {
        omciLog_error("getNthParamInfo() failed, oid=%u, paramIdx=%u",
          oid, paramIdx);
        return ret;
    }

    if (paramInfoP != NULL)
    {
        memcpy(paramInfoP, infoP, sizeof(OmciParamInfo_t));
    }

    ret = omciObj_getParamVal(omciObjP, infoP, valPP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_setNthParamVal
*  PURPOSE:   Set parameter value based on offset.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*      paramIdx - 0-based parameter index.
*      inValP - pointer to the input parameter value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciObj_setNthParamVal(void *omciObjP, UINT32 paramIdx,
  void *inValP)
{
    UINT16 oid;
    OmciParamInfo_t *paramInfoP = NULL;
    BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

    retOnCondLogErrMsgRc(((omciObjP == NULL) || (inValP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    oid = OID((OmciGenObject*)omciObjP);

    if (getNthParamInfo(oid, paramIdx, &paramInfoP) != BCMRET_SUCCESS)
    {
        omciLog_error("getNthParamInfo() failed, oid=%u, paramIdx=%u",
          oid, paramIdx);
        return ret;
    }

    ret = omciObj_setParamVal(omciObjP, paramInfoP, inValP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciObj_dumpObj
*  PURPOSE:   Dump object content.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciObj_dumpObj(void *omciObjP)
{
    OmciObjParamContext ctx = {.ret = BCMRET_SUCCESS};
    OmciObjParamDumpContext *dumpCtxP = (OmciObjParamDumpContext*)&(ctx.dump);
    UINT32 len = OMCIOBJ_DUMPBUF_MAXLEN;
    UINT32 wrote;

    if (omciObjP == NULL)
    {
        omciLog_error("omciObjP is NULL");
        return;
    }

    ctx.dump.bufP = omciMem_alloc(len);
    if (ctx.dump.bufP == NULL)
    {
        omciLog_error("omciMem_alloc(%u) failed", len);
        return;
    }

    ctx.dump.max = len;
    ctx.dump.offset = 0;

    /* Print the object name. */
    wrote = snprintf(&(dumpCtxP->bufP[dumpCtxP->offset]),
      dumpCtxP->max - dumpCtxP->offset, "%s:\n",
      omciUtl_getObjName(OID((OmciGenObject*)omciObjP)));
    dumpCtxP->offset += (wrote < dumpCtxP->max - dumpCtxP->offset) ?
      wrote : dumpCtxP->max - dumpCtxP->offset;

    /* Print parameters name and value. */
    travCompParams(omciObjP, NULL, dumpParam, &ctx);

    omciPrintf("%s\n", ctx.dump.bufP);
    omciMem_free(ctx.dump.bufP);
}

/*****************************************************************************
*  FUNCTION:  omciObj_dumpTaBuf
*  PURPOSE:   Dump a table attribute buffer by printing each hex-string entry.
*  PARAMETERS:
*      taOid - table attribute OID (MDMOID of the TA schema object).
*      bufP - pointer to the flat buffer holding hex-string entries.
*      bufSize - total buffer size in bytes.
*      count - number of table entries in the buffer.
*      hexStrLen - length of each hex-string entry in bytes.
*  RETURNS:
*      None.
*  NOTES:
*      Used as the MeTaDumpFunc callback wired into MibUsrCtx.dumpTaFunc.
*****************************************************************************/
void omciObj_dumpTaBuf(UINT16 taOid, void *bufP, UINT32 bufSize,
  UINT16 count, UINT16 hexStrLen)
{
    OmciTableAttrInfo_t tableInfo = {0};
    UINT16 idx;

    if (bufP == NULL)
    {
        omciLog_error("bufP is NULL for taOid=%u", taOid);
        return;
    }

    if (bufSize != ((UINT32)count * (UINT32)hexStrLen))
    {
        omciLog_error("Inconsistent data: bufSize %u != count %u * hexStrLen %u",
          bufSize, count, hexStrLen);
        return;
    }

    if (omciUtl_getTableAttrInfoByTaOid(taOid, &tableInfo) != BCMRET_SUCCESS)
    {
        /* Be silent if the TA is not in the schema table. */
        omciLog_notice("omciUtl_getTableAttrInfoByTaOid() failed, taOid=%u",
          taOid);
        return;
    }

    omciPrintf("  %s.attr[pos=%u](count=%u):\n",
      omciUtl_getObjName(tableInfo.meOid),
      omciUtl_bitPosToAttrPos(tableInfo.attrMask), count);

    for (idx = 0; idx < count; idx++)
    {
        omciPrintf("    (%05u) \"%.*s\"\n", idx, (int)hexStrLen,
          (char*)bufP + idx * hexStrLen);
    }
}

/*****************************************************************************
*  FUNCTION:  omciObj_dupObj
*  PURPOSE:   Make a copy of the omciObj.
*  PARAMETERS:
*      omciObjP - pointer to the OMCI object.
*  RETURNS:
*      Pointer to the duplicated omciObj.
*  NOTES:
*      None.
*****************************************************************************/
void *omciObj_dupObj(void *omciObjP)
{
    OmciObjParamContext ctx = {.ret = BCMRET_SUCCESS};
    UINT16 oid;
    OmciGenObject *dupObjP = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    if (omciObjP == NULL)
    {
        omciLog_error("omciObjP is NULL");
        return NULL;
    }

    oid = OID((OmciGenObject*)omciObjP);
    ret = omciObj_initObj(oid, (void**)&dupObjP);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("omciObj_initObj() failed, oid=%u", oid);
        goto out1;
    }

    ctx.oops.refObjP = omciObjP;
    travCompParams(dupObjP, NULL, dupParam, &ctx);
    ret = ctx.ret;

out1:
    if (ret != BCMRET_SUCCESS)
    {
        omciMem_free(dupObjP);
        dupObjP = NULL;
    }

    return dupObjP;
}
