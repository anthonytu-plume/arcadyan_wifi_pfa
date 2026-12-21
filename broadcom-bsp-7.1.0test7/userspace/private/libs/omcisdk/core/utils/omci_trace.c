/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      OMCI run-time trace utility.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciTrace
*  PURPOSE:   OMCI trace function.
*  PARAMETERS:
*      module - debug module.
*      subModuleNameP - sub module name.
*      funcNameP - function name.
*      formatP - print format string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciTrace(OmciDebugModule module, const char *subModuleNameP,
  const char *funcNameP, const char *formatP, ...)
{
    char *logBuf = NULL;
    size_t bufSize;
    FILE *stream = NULL;
    FILE *fs = NULL;
    va_list args;

    if (omciCfg_getOmciDebugModule(module) != 0)
    {
        const char *subName = (subModuleNameP != NULL) ? subModuleNameP : "UNKNOWN";
        const char *fName = (funcNameP != NULL) ? funcNameP : "unknown";
        const char *fmt = (formatP != NULL) ? formatP : "\n";

        stream = open_memstream(&logBuf, &bufSize);
        if (stream == NULL)
        {
            omciLog_error("Failed to open memory stream");
            return;
        }

        va_start(args, formatP);
        fprintf(stream, "===> [%-6.6s] %s() ", subName, fName);
        vfprintf(stream, fmt, args);
        va_end(args);

        fflush(stream);
        fclose(stream);

        if ((omciCfg_getOmciDebugModule(OMCI_DEBUG_MODULE_FILE) != 0) &&
          ((fs = omciUtl_getOmciDebugFile()) != NULL))
        {
            fprintf(fs, "%s", logBuf);
            fflush(fs);
        }
        else
        {
            omciPrintf("%s", logBuf);
        }

        free(logBuf);
    }
}
