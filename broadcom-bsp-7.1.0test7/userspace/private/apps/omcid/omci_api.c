/***********************************************************************
 *
 *  Copyright (c) 2007 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2007:proprietary:omcid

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
*      OMCI channel file descriptor related functions. The file descriptor
*      is used to receive and transmit OMCI messages.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>
#include <errno.h>
#include "owsvc_api.h"
#include "omcid_pktapi.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/* OMCI channel file descriptor. */
static int OmccFileDesc = -1;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  gpon_omci_api_init
*  PURPOSE:   Initialize the OMCI message file descriptor.
*  PARAMETERS:
*      accessType - blocking or non-blocking.
*  RETURNS:
*      0 - successful operation, < 0 otherwise.
*  NOTES:
*      None.
*****************************************************************************/
int gpon_omci_api_init(omciAccessType accessType)
{
    unsigned int flags = O_RDWR;

    if (OmccFileDesc >= 0)
    {
        omciLog_error("OmccFileDesc already initialised (fd=%d), "
          "call gpon_omci_api_exit first", OmccFileDesc);
        return -1;
    }

    /* Select flags. */
    switch (accessType)
    {
        case OMCI_ACCESS_TYPE_BLOCKING:
            break;

        case OMCI_ACCESS_TYPE_NONBLOCKING:
            flags |= O_NONBLOCK;
            break;

        default:
            omciLog_error("Invalid Access Type: %d", accessType);
            return -1;
    }

    omciLog_debug("Opening %s...", BCMGPON_FILE);
    OmccFileDesc = open(BCMGPON_FILE, flags);
    if (OmccFileDesc < 0)
    {
        omciLog_error("Error opening file: %s : %s",
          BCMGPON_FILE, strerror(errno));
        return -1;
    }

    return 0;
}

/*****************************************************************************
*  FUNCTION:  gpon_omci_api_exit
*  PURPOSE:   Close the OMCI message file descriptor.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void gpon_omci_api_exit(void)
{
    omciLog_debug("Closing %s", BCMGPON_FILE);
    close(OmccFileDesc);
    OmccFileDesc = -1;
}

/*****************************************************************************
*  FUNCTION:  gpon_omci_api_get_handle
*  PURPOSE:   Get the OMCI message file descriptor.
*  PARAMETERS:
*      pHandle - pointer to the OMCI handle.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void gpon_omci_api_get_handle(int *pHandle)
{
    *pHandle = OmccFileDesc;
}

/*****************************************************************************
*  FUNCTION:  gpon_omci_api_transmit
*  PURPOSE:   Send an OMCI message.
*  PARAMETERS:
*      pPacket - pointer to the OMCI message.
*      size - OMCI message size.
*  RETURNS:
*      The number of bytes written.
*  NOTES:
*      None.
*****************************************************************************/
int gpon_omci_api_transmit(omciPacket *pPacket __attribute__((unused)),
  int size)
{
    int count = 0;

    count = write(OmccFileDesc, (unsigned char *)pPacket, size);
    if (count < 0)
    {
        if (errno == ENOLINK)
        {
            omciLog_notice("Error writing to file: %s", strerror(errno));
        }
        else
        {
            omciLog_error("Error writing to file: %s", strerror(errno));
        }
    }

    return count;
}

/*****************************************************************************
*  FUNCTION:  gpon_omci_api_receive
*  PURPOSE:   Read one OMCI message from the file descriptor.
*  PARAMETERS:
*      pPacket - pointer to the OMCI message.
*      size - maximum number of bytes to read.
*  RETURNS:
*      The number of bytes read.
*  NOTES:
*      None.
*****************************************************************************/
int gpon_omci_api_receive(omciPacket *pPacket __attribute__((unused)),
  int size __attribute__((unused)))
{
    int count = 0;

    count = read(OmccFileDesc, (unsigned char *)pPacket, size);
    if(count < 0)
    {
        omciLog_error("Error reading from file: %s", strerror(errno));
    }

    return count;
}
