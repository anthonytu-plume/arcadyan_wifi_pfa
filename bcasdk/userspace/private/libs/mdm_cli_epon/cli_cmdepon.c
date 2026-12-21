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

/*****************************************************************************
*    Description:
*
*      EPON CLI command implementation.
*
*****************************************************************************/

#ifdef SUPPORT_CLI_CMD

#include "cms_util.h"
#include "cms_core.h"
#include "cms_qdm.h"
#include "cms_cli.h"
#include "cms_msg.h"

#include <fcntl.h>
#include <sys/types.h>

#ifdef DMP_X_BROADCOM_COM_EPON_1

#define OAM_VENDOR_NUM 8

static char *eponVendorName[OAM_VENDOR_NUM] = {
    "bcm", "ctc", "ntt", "dasan", "dpoe", "kt", "pmc", "cuc"};

typedef enum
{
    OprMaxlink         = 0x00,
    OprOamsel          = 0x01,
    OprDate            = 0x02,
    OprCtcauthid       = 0x03,
    OprCtcauthpass     = 0x04,
    OprSchmode         = 0x05,
    OprIdletime        = 0x06,
    OprExtendedId      = 0x07,
    OprTxlaseroff      = 0x08,
    OprFailsafe        = 0x09,
    OprOnutype         = 0x0c,
    OprInvalid         = 0xFF
} EponOprType;


static void eponBitVendorStr(unsigned char oamSel, char *vendorStr, int len)
{
    int i;

    if ((vendorStr == NULL) || (!oamSel))
        return;

    memset(vendorStr, 0, len);
    for (i = 0; i < OAM_VENDOR_NUM; i ++)
    {
        if (oamSel&(1<<i))
        {
            if ((int)(strlen(vendorStr) + strlen(eponVendorName[i]) + 2) > len)
            {
                break;
            }
            strcat(vendorStr, eponVendorName[i]);
            strcat(vendorStr, "/");
        }
    }

    //remove the last character '/'.
    i = strlen(vendorStr);
    if (i > 0)
    {
        vendorStr[i-1] = '\0';
    }
}

static void dumpEponObjInfo(void)
{
    EponObject *obj=NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;
    unsigned char oamSelStr[32];

    /* Get from EPON */
    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
    {
       cmsLog_error("get of MDMOID_EPON object failed, ret=%d", ret);
       return;
    }

    printf("XPON Obj Info:\n");

    if (obj->authenticationId != NULL)
    {
        printf("CtcAuthId:\t%s\n", obj->authenticationId);
    }

    if (obj->authenticationPassword != NULL)
    {
        printf("CtcAuthPass:\t%s\n", obj->authenticationPassword);
    }

    if (obj->dpoeFileName != NULL)
    {
        printf("FileName:\t%s\n", obj->dpoeFileName);
    }

    printf("MaxLinks:\t%d\n", obj->maxLinkNum);
    printf("SchMode:\t%d\n", obj->eponSchMode);
    printf("IdleTimeOffset:\t%d\n", obj->eponIdleTimeOffset);

    if (obj->oamSelection != 0)
    {
        eponBitVendorStr(obj->oamSelection, (char *)oamSelStr, sizeof(oamSelStr));
    }
    else
    {// default oam mode is based on profile
#ifdef DPOE_OAM_BUILD
        sprintf((char*) &oamSelStr, "%s", "Default is dpoe");
#else
        sprintf((char*) &oamSelStr, "%s", "Default is ctc");
#endif

    }
    printf("OamSel:\t\t0x%x, %s\n", obj->oamSelection, oamSelStr);

    if (obj->date != NULL)
    {
        printf("Date:\t\t%s\n", obj->date);
    }

    if (obj->dpoeMfgTime != NULL)
    {
        printf("DpoeMfgTime:\t%s\n", obj->dpoeMfgTime);
    }

    if (obj->extendedId != NULL)
    {
        printf("Extended ID:\t%s\n", obj->extendedId);
    }

    printf("EponTxLaserPowerOff:\t%s\n",
        obj->eponTxLaserPowerOff?"True":"False");
    printf("FailSafe:\t%d\n", obj->failSafe);

    cmsObj_free((void **) &obj);
}

static void saveEponObjInfo(EponOprType type, UINT8 *data, UINT16 len)
{
    EponObject *obj=NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
    {
        cmsLog_error("get of MDMOID_EPON object failed, ret=%d", ret);
        return;
    }

    switch (type)
    {
        case OprMaxlink: // maxLinkNum
            obj->maxLinkNum = *data;
            break;

        case OprOamsel: //OamSel
            obj->oamSelection = *data;
            break;

        case OprDate: //date
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->date);
            obj->date = cmsMem_alloc(len+1, ALLOC_ZEROIZE);
            memcpy(obj->date, data, len);
            break;

        case OprCtcauthid: //ctcauthid
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->authenticationId);
            obj->authenticationId = cmsMem_alloc(len+1, ALLOC_ZEROIZE);
            memcpy(obj->authenticationId, data, len);
            break;

        case OprCtcauthpass: //ctcauthpass
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->authenticationPassword);
            obj->authenticationPassword = cmsMem_alloc(len+1, ALLOC_ZEROIZE);
            memcpy(obj->authenticationPassword, data, len);
            break;

         case OprSchmode: // schmode
            obj->eponSchMode = *data;
            break;

        case OprIdletime: // idletimeoffset
            obj->eponIdleTimeOffset = *data;
            break;

        case OprExtendedId: //extendedId
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->extendedId);
            obj->extendedId = cmsMem_alloc(len+1, ALLOC_ZEROIZE);
            memcpy(obj->extendedId, data, len);
            break;

        case OprTxlaseroff:
            obj->eponTxLaserPowerOff = *data;
            break;

        case OprFailsafe:
            obj->failSafe = *data;
            break;

        default:
            break;
    }

    ret = cmsObj_set(obj, &iidStack);
    if (ret != CMSRET_SUCCESS)
        printf("set cms error (%d)\n", ret);

    ret = cmsMgm_saveConfigToFlash();
    if (ret != CMSRET_SUCCESS)
    {
        printf("Could not save config to flash, ret=%d\n", ret);
    }

    cmsObj_free((void **) &obj);
}

static UBOOL8 checkDateStr(UINT8 *dataStr, UINT16 len)
{
    UINT16 i;

    for(i = 0; i < len; i++)
    {
        if ((dataStr[i] > '9') || (dataStr[i] < '0'))
            return FALSE;
    }
    return TRUE;
}

void cmdEponCfgHelp(int argc)
{
    if ( argc <= 1 )
        fprintf(stdout,
         "\nUsage: eponcfg date <YYYMMDD>\n"
         "       eponcfg oamsel <bcm/ctc/ntt/dasan/dpoe/kt/pmc/cuc>\n"
         "       eponcfg ctcauthid <user>\n"
         "       eponcfg ctcauthpass <pass>\n"
         "       eponcfg maxlink <num>\n"
         "       eponcfg show\n"
         "       eponcfg schmode <0/1/2>\n"
         "       eponcfg idletime <#ns>\n"
         "       eponcfg extendedId <info>\n"
         "       eponcfg txlaseroff <true/false>\n"
         "       eponcfg failsafe <0/1>\n"
         "       eponcfg --help\n");
    else
        fprintf(stderr, "eponcfg: invalid number of parameters " \
         "for option '--help'\n");
}

static unsigned char eponLookupVendorType(char *vendorStr)
{
    int i;
    unsigned char vendorType = 0;

    for (i = 0; i < OAM_VENDOR_NUM; i ++)
    {
        if (!strncmp(vendorStr, eponVendorName[i], strlen(eponVendorName[i])))
        {   //find the rigth vendor name
            vendorType = 1<<i;
            break;
        }
    }

    return vendorType;
}

void processEponCfgCmd(char *cmdLine)
{
    const int maxOpt=3;
    SINT32 argc = 0;
    char *argv[maxOpt];
    char *last = NULL;
    char dataBuf[BUFLEN_64];

    /* parse the command line and build the argument vector */
    argv[0] = strtok_r(cmdLine, " ", &last);
    if (argv[0] != NULL)
    {
        for (argc = 1; argc < maxOpt; argc++)
        {
        argv[argc] = strtok_r(NULL, " ", &last);
        if (argv[argc] == NULL)
            break;
        }
    }

    if (argv[0] == NULL)
    {
        cmdEponCfgHelp(argc);
    }
    else if (strcasecmp(argv[0], "date") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'date'\n");
            return;
        }
        if ((strlen(argv[1]) == 8) &&
          checkDateStr((UINT8 *)argv[1], strlen(argv[1])))
        {
            saveEponObjInfo(OprDate, (UINT8 *)argv[1], strlen(argv[1]));
        }
        else
        {
            fprintf(stderr, "eponcfg: invalid value of parameters " \
                "for option 'date'\n");
            return;
        }
    }
    else if (strcasecmp(argv[0], "oamsel") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'oamsel'\n");
            return;
        }
        else
        {
            char *valPtr = argv[1];
            char *tmpPtr;
            unsigned char vendorMask = 0;
            tmpPtr = strtok_r(valPtr, "/", &last);
            while (valPtr)
                {
                vendorMask |= eponLookupVendorType(valPtr);
                valPtr = tmpPtr;
                tmpPtr = strtok_r(NULL, "/", &last);
                }

            dataBuf[0] = (vendorMask > 0) ? vendorMask : 2;
            saveEponObjInfo(OprOamsel, (UINT8 *)dataBuf, 1);
        }
    }
    else if (strcasecmp(argv[0], "ctcauthid") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'ctcauthid'\n");
            return;
        }
        saveEponObjInfo(OprCtcauthid, (UINT8 *)argv[1], strlen(argv[1]));
    }
    else if (strcasecmp(argv[0], "ctcauthpass") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'ctcauthpass'\n");
            return;
        }
        saveEponObjInfo(OprCtcauthpass, (UINT8 *)argv[1], strlen(argv[1]));
    }
    else if (strcasecmp(argv[0], "maxlink") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'maxlink'\n");
            return;
        }
        dataBuf[0] = strtoul(argv[1], NULL, 0);
        saveEponObjInfo(OprMaxlink, (UINT8 *)dataBuf, 1);
    }
    else if (strcasecmp(argv[0], "show") == 0)
    {
      if (argc != 1)
         fprintf(stderr, "eponcfg: invalid number of parameters " \
               "for option 'show'\n");
      else
      {
          printf("\n");
          dumpEponObjInfo();
          printf("\n");
      }	
    }
    else if (strcasecmp(argv[0], "schmode") == 0)
    {
      if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'schmode'\n");
            return;
        }
        dataBuf[0] = strtoul(argv[1], NULL, 0);
        saveEponObjInfo(OprSchmode, (UINT8 *)dataBuf, 1);
    }
    else if (strcasecmp(argv[0], "idletime") == 0)
    {
      if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'idletime'\n");
            return;
        }
        dataBuf[0] = strtoul(argv[1], NULL, 0);
        saveEponObjInfo(OprIdletime, (UINT8 *)dataBuf, 1);
    }
    else if (strcasecmp(argv[0], "extendedId") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'extendedId'\n");
            return;
        }
        saveEponObjInfo(OprExtendedId, (UINT8 *)argv[1], strlen(argv[1]));
    }
    else if(strcasecmp(argv[0], "txlaseroff") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'txlaseroff'\n");
            return;
        }
        else
        {
            if (strcasecmp(argv[1],"true") == 0)
            {
            dataBuf[0] = TRUE;
            }
            else if (strcasecmp(argv[1], "false") == 0)
            {
            dataBuf[0] = FALSE;
            }
            else
            {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "only 'true' or 'false' \n");
            return;
            }
            saveEponObjInfo(OprTxlaseroff, (UINT8 *)dataBuf, 1);
        }
    }
    else if (strcasecmp(argv[0], "failsafe") == 0)
    {
        if (argc != 2)
        {
            fprintf(stderr, "eponcfg: invalid number of parameters " \
                "for option 'failsafe'\n");
            return;
        }
        dataBuf[0] = strtoul(argv[1], NULL, 0);
        saveEponObjInfo(OprFailsafe, (UINT8 *)dataBuf, 1);
    }
    else if (strcasecmp(argv[0], "--help") == 0)
    {
      cmdEponCfgHelp(argc);
    }
    else
    {
      fprintf(stderr, "\nInvalid option '%s'\n", argv[0]);
    }
    return;
}
#endif

#endif /* SUPPORT_CLI_CMD */
