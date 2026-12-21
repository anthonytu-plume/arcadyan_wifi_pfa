/****************************************************************************
*
* <:copyright-BRCM:2014:DUAL/GPL:voice
* 
*    Copyright (c) 2014 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*
****************************************************************************
*
*    Filename: vrgEndpt.h
*
****************************************************************************
*    Description:
*
*      Voice Residential Gateway (VRG) Endpoint abstraction layer.
*
****************************************************************************/

#ifndef VRG_ENDPT_H
#define VRG_ENDPT_H

#include <endpt.h>


/*
*****************************************************************************
** EXTERNAL FUNCTION PROTOTYPES
*****************************************************************************
*/


/*
*****************************************************************************
** FUNCTION:   vrgEndptGetNumEndPoints
**
** PURPOSE:    Retrieve the number of endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of endpoints
**
*****************************************************************************
*/
unsigned int vrgEndptGetNumEndpoints( void );


/*
*****************************************************************************
** FUNCTION:   vrgEndptGetNumFxsEndpoints
**
** PURPOSE:    Retrieve the number of FXS endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of FXS endpoints
**
*****************************************************************************
*/
unsigned int vrgEndptGetNumFxsEndpoints( void );


/*
*****************************************************************************
** FUNCTION:   vrgEndptGetNumFxoEndpoints
**
** PURPOSE:    Retrieve the number of FXO endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of FXO endpoints
**
*****************************************************************************
*/
unsigned int vrgEndptGetNumFxoEndpoints( void );


/*
*****************************************************************************
** FUNCTION:   vrgEndptGetNumDectEndpoints
**
** PURPOSE:    Retrieve the number of DECT endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of DECT endpoints
**
*****************************************************************************
*/
unsigned int vrgEndptGetNumDectEndpoints( void );

#ifdef PSTN_LIFE_LINE_SUPPORT
/*
*****************************************************************************
** FUNCTION:   vrgEndptIsPstnLifeLineSupported
**
** PURPOSE:    Determines whether pstn life line is supported
**
** PARAMETERS: None
**
** RETURNS:    true if supported; false otherwise
**
*****************************************************************************
*/
VRG_BOOL vrgEndptIsPstnLifeLineSupported( void );
#endif 

/*
*****************************************************************************
** FUNCTION:   vrgCodecTableInit
**
** PURPOSE:    Initialize codec table to reflect the simultaneous support
**
** PARAMETERS: none
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgCodecTableInit( void );


/*
*****************************************************************************
** FUNCTION:   vrgCodecTableRetrieveRow
**
** PURPOSE:    Return a single row from the codec table
**
** PARAMETERS: index        - row index to return (0-indexed)
**             pNumOfCodecs - pointer to the location for storing the
**                            retrieved row
**
** RETURNS:    none
**
** NOTE:
*****************************************************************************
*/
void vrgCodecTableRetrieveRow( int index, VRG_CODEC_TABLE_ROW *pNumOfCodecs );

/*
*****************************************************************************
** FUNCTION:   vrgEndptGetEndptOperStatus
**
** PURPOSE:    Get endpt operation status.  An endpt becomes un-operational
**             if any of the vhds associated with the endpt is pending a reset
**
** PARAMETERS: lineId - line Id
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgEndptGetEndptOperStatus( int lineId );

#endif  /* VRG_ENDPT_H  */
