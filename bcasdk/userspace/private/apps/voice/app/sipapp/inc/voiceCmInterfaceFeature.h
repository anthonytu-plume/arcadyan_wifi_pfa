/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:sip
* 
*    Copyright (c) 2000 Broadcom 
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
* :>
*
****************************************************************************
*    Filename: voiceCmInterfaceFeature.h
*
****************************************************************************
*    Description:
*
*      API declaration for feature processing by the CCTK CMGR provisioning callback.
*     Use prefix vcmf for public API. vcmf = "voice call manager feature"
*
****************************************************************************/

#ifndef VOICE_CM_FEAT
#define VOICE_CM_FEAT

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Include Files ---------------------------------------------------- */

#include <bosTypes.h>
#include <dal_voice.h>
#include <cmgrApi.h>

/* ---- Private Constants and Types -------------------------------------- */
#define CALL_BARRING_MODE_OFF                     "0"
#define CALL_BARRING_MODE_ALL                     "1"
#define CALL_BARRING_MODE_DIGITMAP                "2"

/* ---- Function Prototypes -------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   vcmf_isFeatureActivated
**
** PURPOSE:    Determines whether the feature is activated (started) in MDM
**
** PARAMETERS: feature     (in)  feature code
**             user        (in)  ASCII string for the user
**
** RETURNS:    BOOL
**
*****************************************************************************
*/
BOS_BOOL vcmf_isFeatureActivated( DAL_VOICE_FEATURE_CODE feature, DAL_VOICE_PARMS* parms );

/*
*****************************************************************************
** FUNCTION:   vcmf_isFeatureAvailable
**
** PURPOSE:    Determines whether the feature is available (enabled) in MDM
**
** PARAMETERS: feature     (in)  feature code
**             user        (in)  ASCII string for the user
**
** RETURNS:    BOOL
**
*****************************************************************************
*/
BOS_BOOL vcmf_isFeatureAvailable( DAL_VOICE_FEATURE_CODE feature, DAL_VOICE_PARMS* parms );


/*****************************************************************************
**  FUNCTION:   vcmf_getCallFwd
**
**  PURPOSE:    Gets the call forwarding configuration
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWD structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWD* vcmf_getCallFwd( char* user );


/*****************************************************************************
**  FUNCTION:   vcmr_getCallFwdBusy
**
**  PURPOSE:    Gets the "busy" call forward config
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWDBUSY structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWDBUSY* vcmr_getCallFwdBusy( char* user );


/*****************************************************************************
**  FUNCTION:   vcmr_getCallFwdNoAns
**
**  PURPOSE:    Gets the "No answer" call forward config
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    CFGSIPCALLFWDNOANS structure
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
CFGSIPCALLFWDNOANS* vcmr_getCallFwdNoAns( char* user );


/*****************************************************************************
**  FUNCTION:   vcmr_setCallFwd
**
**  PURPOSE:    Sets a call forwarding configuration. This function can only be used to
**              set call forwarding number by means of a keypad entry. Setting of call
**              forward scenarios enable status is not allowed from this function
**
**  PARAMETERS: ptr  - pointer to the codeclist cfg object.
**
**  RETURNS:    BOS_STATUS.
**
**  NOTE:
**
******************************************************************************/
BOS_STATUS vcmr_setCallFwd( CFGSIPCALLFWD* callFwd, char* user );


/*****************************************************************************
**  FUNCTION:   vcmr_delCallFwd
**
**  PURPOSE:    Deletes a call forwarding configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object
**
**  RETURNS:    Nothing.
**
**  NOTE:       The function deallocates the dynamic memory
**              previously allocated in vcmf_getCallFwd
**
******************************************************************************/
void vcmr_delCallFwd( void* ptr );


/*****************************************************************************
**  FUNCTION:   vcmr_delCallFwdBusyNoAns
**
**  PURPOSE:    Deletes a call fwd configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       The function deallocates the dynamic memory
**              previously allocated in vcmr_getCallFwdBusy or vcmr_getCallFwdNoAns
**
******************************************************************************/
void vcmr_delCallFwdBusyNoAns( void* ptr );


#ifdef DMP_VOICE_SERVICE_2
/***********************************************************************************
** FUNCTION:   convertDSTInfoToTimeAdj
**
** PURPOSE:    Converts DST Info string to time adjustments.
**
** PARAMETERS: pStr        - DST Info string (NULL terminated)
**             pTimeAdj    - Pointer to time adjustment
**             pDSTTimeAdj - Pointer to DST time adjustment
**
** RETURNS:    None
**
** NOTE:
***********************************************************************************/
void convertDSTInfoToTimeAdj(const char *pStr, BOS_SINT32 *pTimeAdj, BOS_SINT32 *pDSTTimeAdj);
#endif /* DMP_VOICE_SERVICE_2 */

#ifdef __cplusplus
}
#endif


#endif  /* VOICE_CM_FEAT  */
