/**********************************************************************************
** <:copyright-BRCM:2009:proprietary:sip
** 
**    Copyright (c) 2009 Broadcom 
**    All Rights Reserved
** 
**  This program is the proprietary software of Broadcom and/or its
**  licensors, and may only be used, duplicated, modified or distributed pursuant
**  to the terms and conditions of a separate, written license agreement executed
**  between you and Broadcom (an "Authorized License").  Except as set forth in
**  an Authorized License, Broadcom grants no license (express or implied), right
**  to use, or waiver of any kind with respect to the Software, and Broadcom
**  expressly reserves all rights in and to the Software and all intellectual
**  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
**  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
**  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
** 
**  Except as expressly set forth in the Authorized License,
** 
**  1. This program, including its structure, sequence and organization,
**     constitutes the valuable trade secrets of Broadcom, and you shall use
**     all reasonable efforts to protect the confidentiality thereof, and to
**     use this information only in connection with your use of Broadcom
**     integrated circuit products.
** 
**  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
**     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
**     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
**     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
**     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
**     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
**     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
**     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
**     PERFORMANCE OF THE SOFTWARE.
** 
**  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
**     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
**     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
**     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
**     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
**     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
**     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
**     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
**     LIMITED REMEDY.
** :>
***********************************************************************************/

/***********************************************************************************
**
**    Description:
**
**      This file implements the User-Agent Profile information.
**
***********************************************************************************/


/* ---- Include Files ----------------------------------------------------------- */
#include <cctkInc.h>
#include <ceUap.h>
#include <ceMain.h>

/* ---- Public Variables -------------------------------------------------------- */

/* ---- Private Constants and Types --------------------------------------------- */

#define CE_UAP__ELEMENT__DTPATTERN_ELEMENT      "dial-tone-pattern"
#define CE_UAP__DTPATTERN_STANDARD              "standard-dial-tone"
#define CE_UAP__DTPATTERN_SPECIAL               "special-condition-tone"
#define CE_UAP__DTPATTERN_MSGWAITING            "message-waiting-tone"

#define CE_UAP__ELEMENT__MCIDSERVICE_ELEMENT    "mcid-service"
#define CE_UAP__MCIDSERVICE_PROVISIONED         "mcid-service-provisioned"
#define CE_UAP__MCIDSERVICE_WITHDRAWN           "mcid-service-withdrawn"

#define CE_UAP__ELEMENT__NODIALBEH_ELEMENT      "no-dialling-behaviour"
#define CE_UAP__NODIALBEH_REJECT                "rejectCall"
#define CE_UAP__NODIALBEH_IMMEDIATE             "immediateCallSetup"
#define CE_UAP__NODIALBEH_DEFERRED              "deferredCallSetup"

#define CE_UAP__ELEMENT__HOLDSERVICE_ELEMENT    "hold-service"
#define CE_UAP__HOLDSERVICE_PROVISIONED         "hold-service-provisioned"
#define CE_UAP__HOLDSERVICE_WITHDRAWN           "hold-service-withdrawn"

#define CE_UAP__ELEMENT__TOGGLESERVICE_ELEMENT  "toggle-service"
#define CE_UAP__TOGGLESERVICE_PROVISIONED       "toggle-service-provisioned"
#define CE_UAP__TOGGLESERVICE_WITHDRAWN         "toggle-service-withdrawn"

#define CE_UAP__ELEMENT__THREEPTYSERVICE_ELEMENT "three-pty-service"
#define CE_UAP__THREEPTYSERVICE_PROVISIONED     "three-pty-service-provisioned"
#define CE_UAP__THREEPTYSERVICE_WITHDRAWN       "three-pty-service-withdrawn"

#define CE_UAP__ELEMENT__CWSERVICE_ELEMENT      "cw-service"
#define CE_UAP__CWSERVICE_PROVISIONED           "cw-service-provisioned"
#define CE_UAP__CWSERVICE_WITHDRAWN             "cw-service-withdrawn"

#define CE_UAP__ELEMENT__PRIORITYLINE_ELEMENT   "priority-line"
#define CE_UAP__PRIORITYLINE_ENABLED            "priority-line-enabled"
#define CE_UAP__PRIORITYLINE_DISABLED           "priority-line-disabled"

/* ---- Private Variables ------------------------------------------------------- */

/* ---- Private Maps------------------------------------------------------------- */

/* ---- Private Function Prototypes --------------------------------------------- */

/* ---- Functions --------------------------------------------------------------- */

/***********************************************************************************
**  FUNCTION:   CeUap::CeUap
**
**  PURPOSE:    Class constructor.
**
**  PARAMETERS:
**              None
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
CeUap::CeUap( void ) :
   mbError         ( BOS_FALSE ),
   muData          ( NULL ),
   muSize          ( 0 ),
   mbSetElement    ( BOS_FALSE ),
   mbCntCfvElement ( BOS_FALSE ),
   mbCntScfElement ( BOS_FALSE ),
   mbCfv ( BOS_FALSE ),
   mbScf ( BOS_FALSE ),
   mbDnd ( BOS_FALSE ),
   muCfvCnt ( guCeInvalidGuid ),
   muScfCnt ( guCeInvalidGuid ),
   mbHasCallFeatInfo ( BOS_FALSE ),
   meDialTonePattern ( eCCTKDTPATTERN_UNKNOWN ),
   meMcidService ( eCCTKSVCSTATUS_UNKNOWN ),
   meNoDialBeh ( eCCTKNODIALBEH_UNKNOWN ),
   meHoldService ( eCCTKSVCSTATUS_UNKNOWN ),
   meToggleService ( eCCTKSVCSTATUS_UNKNOWN ),
   meThreePtyService ( eCCTKSVCSTATUS_UNKNOWN ),
   meCwService ( eCCTKSVCSTATUS_UNKNOWN ),
   mePriorityLine ( eCCTKSVCSTATUS_UNKNOWN ),
   mbDTPatternElement ( BOS_FALSE ),
   mbMcidServiceElement ( BOS_FALSE ),
   mbNoDialBehElement ( BOS_FALSE ),
   mbHoldServiceElement ( BOS_FALSE ),
   mbToggleServiceElement ( BOS_FALSE ),
   mbThreePtyServiceElement ( BOS_FALSE ),
   mbCwServiceElement ( BOS_FALSE ),
   mbPriorityLineElement ( BOS_FALSE )
{

}


/***********************************************************************************
**  FUNCTION:   CeUap::ceUapParse
**
**  PURPOSE:    Parse an input user-agent profile information and extract the data
**              of interest.
**
**  PARAMETERS:
**              uSize - the size of the data in input.
**              puData - pointer to the data.
**
**
**  RETURNS:    BOS_TRUE if the parsing and extraction of the data is successful
**              BOS_FALSE otherwise (could be a parsing error or a failure to
**              extract the intended data - result is the same)
**
**  NOTES:
***********************************************************************************/
BOS_BOOL CeUap::ceUapParse( BOS_UINT32 uSize,
                            BOS_UINT8 *puData )
{
   MXD_GNS::CXmlParser xmlParser;

   mbCfv = BOS_FALSE;
   mbScf = BOS_FALSE;
   mbDnd = BOS_FALSE;

   mbSetElement = BOS_FALSE;
   mbCntCfvElement = BOS_FALSE;
   mbCntScfElement = BOS_FALSE;

   muCfvCnt = guCeInvalidGuid;
   muScfCnt = guCeInvalidGuid;

   mxt_result res = xmlParser.Parse( this,
                                     static_cast<const uint8_t*> (puData),
                                     static_cast<const uint32_t> (uSize) );

   /* The parsing may have succeeded, but the content validation may have
   ** failed.
   */
   if ( MX_RIS_S( res ) && mbError )
   {
     res = resFE_FAIL;
   }

   /* Final result.
   */
   if ( MX_RIS_S( res ) )
   {
      return BOS_TRUE;
   }
   else
   {
      CCTK_TRACEE2( "%s: Parsing of ua-profile XML data has failed, res=0x%08x",
         __FUNCTION__, res );
      return BOS_FALSE;
   }
}


/***********************************************************************************
**  FUNCTION:   CeUap::ceUapRemNs
**
**  PURPOSE:    Removes namespace information from a given element.
**
**  PARAMETERS:
**              puData - pointer to the data to be looked at.
**
**
**  RETURNS:    Pointer to the modified information after processing.
**
**  NOTES:
***********************************************************************************/
const BOS_UINT8 *CeUap::ceUapRemNs( const BOS_UINT8 *puData )
{
   BOS_SINT32 uIx = strlen( reinterpret_cast<const char *> (puData) );
   BOS_BOOL bNotFound = BOS_TRUE;

   for ( ; uIx >= 0 && bNotFound ; uIx-- )
   {
      if ( puData[uIx] == ':' )
      {
         ++uIx;
         bNotFound = BOS_FALSE;
      }
   }

   return &puData[++uIx];
}


/* ------------------------------------------------------------------------------ */
/* ---- BELOW THIS POINT, THE CALLBACK INTERFACE FROM THE XML IS IMPLEMENTED ---- */
/* ------------------------------------------------------------------------------ */


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerStartElement
**
**  PURPOSE:    Callback from XML reader when start element information was
**              encountered.
**
**  PARAMETERS:
**              pszElementName - pointer to the element name.
**              uOffset - offset of the element.
**              pAttributes - attributes associated with the element.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:      The function does the miniamlistic processing required given the
**              current state of the art of what this is used for.
***********************************************************************************/
void CeUap::EvXmlParserHandlerStartElement( IN const char* pszElementName,
                                            IN MXD_GNS::CMarshaler* pAttributes,
                                            IN const uint32_t uOffset )
{
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(uOffset);

   const BOS_UINT8 *pElemName =
      ceUapRemNs( reinterpret_cast<const BOS_UINT8 *> (pszElementName) );

   /* Set element - determine the feature that is included in this particular
   ** information block.
   */
   if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                      CE_UAP__ELEMENT__SET_ELEMENT ) == 0)
   {
      mbSetElement = BOS_TRUE;
   }
   /* Call forward variable - counter element.
   */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__CFV_CNT ) == 0)
   {
      mbCntCfvElement = BOS_TRUE;
   }
   /* Selective call forwarding - counter element.
   */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__SCF_CNT ) == 0)
   {
      mbCntScfElement = BOS_TRUE;
   }
   /* Dial tone pattern element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__DTPATTERN_ELEMENT ) == 0)
   {
      mbDTPatternElement = BOS_TRUE;
   }
   /* mcid (Malicious Caller ID) service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__MCIDSERVICE_ELEMENT ) == 0)
   {
      mbMcidServiceElement = BOS_TRUE;
   }
   /* no-dialling-behaviour element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__NODIALBEH_ELEMENT ) == 0)
   {
      mbNoDialBehElement = BOS_TRUE;
   }
   /* hold-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__HOLDSERVICE_ELEMENT ) == 0)
   {
      mbHoldServiceElement = BOS_TRUE;
   }
   /* toggle-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__TOGGLESERVICE_ELEMENT ) == 0)
   {
      mbToggleServiceElement = BOS_TRUE;
   }
   /* three-pty-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__THREEPTYSERVICE_ELEMENT ) == 0)
   {
      mbThreePtyServiceElement = BOS_TRUE;
   }
   /* cw-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__CWSERVICE_ELEMENT ) == 0)
   {
      mbCwServiceElement = BOS_TRUE;
   }
   /* Priority-line element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__PRIORITYLINE_ELEMENT ) == 0)
   {
      mbPriorityLineElement = BOS_TRUE;
   }

   pAttributes->Clear();
}


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerEndElement
**
**  PURPOSE:    Callback from XML reader when end element information was
**              encountered.
**
**  PARAMETERS:
**              pszElementName - pointer to the element name.
**              uOffset - offset of the element.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:      Used to reset the status information that dictates what the
**              content of a specific element we care about should have been.
***********************************************************************************/
void CeUap::EvXmlParserHandlerEndElement( IN const char* pszElementName,
                                          IN const uint32_t uOffset )
{
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(uOffset);

   const BOS_UINT8 *pElemName =
      ceUapRemNs( reinterpret_cast<const BOS_UINT8 *> (pszElementName) );

   /* Set element - determine the feature that is included in this particular
   ** information block.
   */
   if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                      CE_UAP__ELEMENT__SET_ELEMENT ) == 0)
   {
      mbSetElement = BOS_FALSE;
   }
   /* Call forward variable - counter element.
   */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__CFV_CNT ) == 0)
   {
      mbCntCfvElement = BOS_FALSE;
   }
   /* Selective call forwarding - counter element.
   */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__SCF_CNT ) == 0)
   {
      mbCntScfElement = BOS_FALSE;
   }
   /* Dial tone pattern element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__DTPATTERN_ELEMENT ) == 0)
   {
      mbDTPatternElement = BOS_FALSE;
   }
   /* mcid (Malicious Caller ID) service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__MCIDSERVICE_ELEMENT ) == 0)
   {
      mbMcidServiceElement = BOS_FALSE;
   }
   /* no-dialling-behaviour element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__NODIALBEH_ELEMENT ) == 0)
   {
      mbNoDialBehElement = BOS_FALSE;
   }
   /* hold-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__HOLDSERVICE_ELEMENT ) == 0)
   {
      mbHoldServiceElement = BOS_FALSE;
   }
   /* toggle-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__TOGGLESERVICE_ELEMENT ) == 0)
   {
      mbToggleServiceElement = BOS_FALSE;
   }
   /* three-pty-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__THREEPTYSERVICE_ELEMENT ) == 0)
   {
      mbThreePtyServiceElement = BOS_FALSE;
   }
   /* cw-service element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__CWSERVICE_ELEMENT ) == 0)
   {
      mbCwServiceElement = BOS_FALSE;
   }
   /* Priority-line element */
   else if ( strCmpNoCase( reinterpret_cast<const char *> (pElemName),
                           CE_UAP__ELEMENT__PRIORITYLINE_ELEMENT ) == 0)
   {
      mbPriorityLineElement = BOS_FALSE;
   }
}


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerCharacterData
**
**  PURPOSE:    Callback from XML reader when character data information was
**              encountered.
**
**  PARAMETERS:
**              pcText - pointer to the text data.
**              uTextSize - the size of the data.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:      The string passed is *not* NULL terminated.
***********************************************************************************/
void CeUap::EvXmlParserHandlerCharacterData( IN const char* pcText,
                                             IN const unsigned int uTextSize )
{
   /* This should be one of the three feature we care about.
   */
   if ( mbSetElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__FEATURE_CFV,
                               strlen ( CE_UAP__FEATURE_CFV ) ) )
      {
         mbCfv = BOS_TRUE;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__FEATURE_SCF,
                                    strlen ( CE_UAP__FEATURE_SCF ) ) )
      {
         mbScf = BOS_TRUE;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__FEATURE_DND,
                                    strlen ( CE_UAP__FEATURE_DND ) ) )
      {
         mbDnd = BOS_TRUE;
      }
   }
   else if ( mbCntCfvElement || mbCntScfElement )
   {
      if ( ( uTextSize > 0 ) && isdigit ( *pcText ) )
      {
         /* Create a NULL-terminated string buffer from input text, and convert it to a 32-bit number */
         BOS_UINT32 uNum = 0;

         char cNumBuf[CCTK_STR_LEN] = { 0 };

         unsigned int uCopyLen = ( uTextSize < (unsigned int)(sizeof(cNumBuf) - 1) )
                                 ? uTextSize : (unsigned int)(sizeof(cNumBuf) - 1);

         memcpy ( cNumBuf, pcText, uCopyLen );
         cNumBuf[uCopyLen] = '\0';
         uNum = strtoul ( cNumBuf, NULL, 0 );

         if ( mbCntCfvElement )
         {
            muCfvCnt = uNum;
         }
         else if ( mbCntScfElement )
         {
            muScfCnt = uNum;
         }
      }
   }

   /* Handle elements defined in ETSI TS 183 034 v2.5.1 (2011-02) Annex A */
   if ( mbDTPatternElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__DTPATTERN_STANDARD,
                               strlen ( CE_UAP__DTPATTERN_STANDARD ) ) )
      {
         meDialTonePattern = eCCTKDTPATTERN_STANDARD;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__DTPATTERN_SPECIAL,
                                    strlen ( CE_UAP__DTPATTERN_SPECIAL ) ) )
      {
         meDialTonePattern = eCCTKDTPATTERN_SPECIAL;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__DTPATTERN_MSGWAITING,
                                    strlen ( CE_UAP__DTPATTERN_MSGWAITING ) ) )
      {
         meDialTonePattern = eCCTKDTPATTERN_MSGWAITING;
      }

      if ( meDialTonePattern != eCCTKDTPATTERN_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbMcidServiceElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__MCIDSERVICE_PROVISIONED,
                               strlen ( CE_UAP__MCIDSERVICE_PROVISIONED ) ) )
      {
         meMcidService = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__MCIDSERVICE_WITHDRAWN,
                                    strlen ( CE_UAP__MCIDSERVICE_WITHDRAWN ) ) )
      {
         meMcidService = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( meMcidService != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbNoDialBehElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__NODIALBEH_REJECT,
                               strlen ( CE_UAP__NODIALBEH_REJECT ) ) )
      {
         meNoDialBeh = eCCTKNODIALBEH_REJECT;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__NODIALBEH_IMMEDIATE,
                                    strlen ( CE_UAP__NODIALBEH_IMMEDIATE ) ) )
      {
         meNoDialBeh = eCCTKNODIALBEH_IMMEDIATE;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__NODIALBEH_DEFERRED,
                                    strlen ( CE_UAP__NODIALBEH_DEFERRED ) ) )
      {
         meNoDialBeh = eCCTKNODIALBEH_DEFERRED;
      }

      if ( meNoDialBeh != eCCTKNODIALBEH_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbHoldServiceElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__HOLDSERVICE_PROVISIONED,
                               strlen ( CE_UAP__HOLDSERVICE_PROVISIONED ) ) )
      {
         meHoldService = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__HOLDSERVICE_WITHDRAWN,
                                    strlen ( CE_UAP__HOLDSERVICE_WITHDRAWN ) ) )
      {
         meHoldService = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( meHoldService != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbToggleServiceElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__TOGGLESERVICE_PROVISIONED,
                               strlen ( CE_UAP__TOGGLESERVICE_PROVISIONED ) ) )
      {
         meToggleService = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__TOGGLESERVICE_WITHDRAWN,
                                    strlen ( CE_UAP__TOGGLESERVICE_WITHDRAWN ) ) )
      {
         meToggleService = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( meToggleService != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbThreePtyServiceElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__THREEPTYSERVICE_PROVISIONED,
                               strlen ( CE_UAP__THREEPTYSERVICE_PROVISIONED ) ) )
      {
         meThreePtyService = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__THREEPTYSERVICE_WITHDRAWN,
                                    strlen ( CE_UAP__THREEPTYSERVICE_WITHDRAWN ) ) )
      {
         meThreePtyService = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( meThreePtyService != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   if ( mbCwServiceElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__CWSERVICE_PROVISIONED,
                               strlen ( CE_UAP__CWSERVICE_PROVISIONED ) ) )
      {
         meCwService = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__CWSERVICE_WITHDRAWN,
                                    strlen ( CE_UAP__CWSERVICE_WITHDRAWN ) ) )
      {
         meCwService = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( meCwService != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }

   /* For priority-line, 'priority-line-enabled' is provisioned,
    * 'priority-line-disabled' is withdrawn.
    */
   if ( mbPriorityLineElement )
   {
      if ( !strCmpNoCaseSize ( pcText,
                               CE_UAP__PRIORITYLINE_ENABLED,
                               strlen ( CE_UAP__PRIORITYLINE_ENABLED ) ) )
      {
         mePriorityLine = eCCTKSVCSTATUS_PROVISIONED;
      }
      else if ( !strCmpNoCaseSize ( pcText,
                                    CE_UAP__PRIORITYLINE_DISABLED,
                                    strlen ( CE_UAP__PRIORITYLINE_DISABLED ) ) )
      {
         mePriorityLine = eCCTKSVCSTATUS_WITHDRAWN;
      }

      if ( mePriorityLine != eCCTKSVCSTATUS_UNKNOWN )
      {
         mbHasCallFeatInfo = BOS_TRUE;
      }
   }
}


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerComment
**
**  PURPOSE:    Callback from XML reader when comment information was encountered.
**
**  PARAMETERS:
**              pszComments - pointer to the comment data.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:
***********************************************************************************/
void CeUap::EvXmlParserHandlerComment( IN const char* pszComments )
{
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(pszComments);
}


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerDefault
**
**  PURPOSE:    Callback from XML reader when default element was encountered.
**
**  PARAMETERS:
**              uTextSize - the size of the XML buffer.
**              pcText - pointer to the XML data.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:
***********************************************************************************/
void CeUap::EvXmlParserHandlerDefault( IN const char* pcText,
                                       IN const unsigned int uTextSize )
{
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(pcText);
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(uTextSize);
}


/***********************************************************************************
**  FUNCTION:   CeUap::EvXmlParserHandlerSkippedContent
**
**  PURPOSE:    Callback from XML reader when skiped content was encountered.
**
**  PARAMETERS:
**              uSize - the size of the XML buffer.
**              pcSkippedContent - pointer to the XML data.
**
**
**  RETURNS:    Nothing.
**
**  NOTES:
***********************************************************************************/
void CeUap::EvXmlParserHandlerSkippedContent( IN const char* pcSkippedContent,
                                              IN unsigned int uSize )
{
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(pcSkippedContent);
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING(uSize);
}
