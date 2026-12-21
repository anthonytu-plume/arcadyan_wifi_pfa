/**********************************************************************************
** <:copyright-BRCM:2023:proprietary:voice
** 
**    Copyright (c) 2023 Broadcom 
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
**      This file contains the API for the Tensorflow/BStorm wrapper functions.
**
***********************************************************************************/

#ifndef __TFLOW_API__H__INCLUDED__
#define __TFLOW_API__H__INCLUDED__

// This is the size of the input array for our model.
#define TFLOW_API_INPUT_ARRAY_SIZE 427
#define TFLOW_API_INPUT_ARRAY_ROWS 7

#if defined(__cplusplus)
extern "C"
{
#endif

/*****************************************************************************
** FUNCTION:   tflow_api_init
**
** PURPOSE:    Initialize the tensorflow/bstorm library.
**
** PARAMETERS: filename - String of the filename and path to the tensorflow
**                        lite or bstorm model to be used.
**
** RETURNS:    0 if successful, otherwise failure.  The specific error code is
**             the negative of the failure line number.
**
** NOTES:      The model can only be loaded once.  It is not possible to
**             change the model once it has been loaded.
**
*****************************************************************************/
int tflow_api_init(const char *filename);

/*****************************************************************************
** FUNCTION:   tflow_api_deinit
**
** PURPOSE:    Deinitialize the tensorflow/bstorm library.
**
** PARAMETERS: None
**
** RETURNS:    0 if successful, otherwise failure.  The specific error code is
**             the negative of the failure line number.
**
** NOTES:      None
**
*****************************************************************************/
int tflow_api_deinit(void);

/*****************************************************************************
** FUNCTION:   tflow_api_run_infer
**
** PURPOSE:    Run an inference using the model.
**
** PARAMETERS: farray      - Array of floating point numbers
**             farray_size - Size of floating point array
**             pPseudoMos  - Inferred Pseudo MOS score
**             pDelay      - Inferred One-way Delay
**
** RETURNS:    0 if successful, otherwise failure.  The specific error code is
**             the negative of the failure line number.
**
** NOTES:      None
**
*****************************************************************************/
int tflow_api_run_infer(const float *farray, const int farray_size,
                        float *pPseudoMos, float *pDelay);

#if defined( __cplusplus )
}
#endif

#endif /* __TFLOW_API__H__INCLUDED__ */
