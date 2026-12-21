/**********************************************************************************
** <:copyright-BRCM:2024:proprietary:voice
** 
**    Copyright (c) 2024 Broadcom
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

/* NOTE: The code in this file was ported from the following (groups/TCAML_HT_5.04L.04_P3):
 *       - packet_processing.cpp
 *       - bstm_engine.cpp
 *       - bstm_engine.hpp
 */

#include "tflow_api.h"                   // C extern
#include "string.h"                      // memset
#include "bstorm_init.h"
#include "bstorm_operations.h"
#include "bstorm_common.h"

struct model_config
{
    struct bstorm_context_config context_config;
    struct bstorm_context* context;
    struct bstorm_bstm_precompiled_model* model;
    struct bstorm_bstm_precompiled_model_config config;
    struct bstorm_context_status status;
    struct bstorm_bstm_precompiled_model_info model_info;
};

static struct model_config _config = {};

int tflow_api_init(const char *filename)
{
   bstorm_result rc = { 0 };

   // Can only be initialized once
   if(_config.context) {
       return -__LINE__;
   }

   bstorm_context_config_Default(&_config.context_config);
   /* Enable client mode so the BSTM operations will go through the bstorm daemon.
    * The bstorm daemon is used to serialize BSTM HW access across multiple applications. */
   _config.context_config.bstm.client_mode = true;
   /* This variable is not meant to be set externally.  BSTORM core API should
    * be updated if we want to set this.
    */
   //b_storm_debug_level = b_storm_debug_level_error;
   _config.context = bstorm_context_create(&_config.context_config);
   if(!_config.context) {
       return -__LINE__;
   }

   rc = bstorm_context_get_status(_config.context, &_config.status);
   if (BSTORM_IS_ERROR(rc))
   {
      return -__LINE__;
   }
   if (!_config.status.engine.bstm.enabled) {
      return -__LINE__;
   }

   bstorm_bstm_precompiled_model_config_default(&_config.config);
   _config.config.payload_access = bstorm_bstm_payload_access_direct;

   _config.model = bstorm_bstm_precompiled_model_load(_config.context, filename, &_config.config);
   bstorm_bstm_precompiled_get_model_info(_config.model, &_config.model_info);

   return 0;
}

int tflow_api_deinit(void)
{
   if (_config.context)
   {
      bstorm_bstm_precompiled_model_release(_config.model);
      bstorm_context_destroy(_config.context);

      _config.context = nullptr;
   }

   return 0;
}

int tflow_api_run_infer(const float *farray, const int farray_size,
                        float *pPseudoMos, float *pDelay)
{
   bstorm_result rc = { 0 };

   // Ensure tflow_api has been initialized
   if (_config.context == nullptr)
   {
      return -__LINE__;
   }

   // Check inputs
   if (TFLOW_API_INPUT_ARRAY_SIZE != farray_size)
   {
      return -__LINE__;
   }

   // Fill input buffers
   float* input = (float *)_config.model_info.input.blobs[0].payload;
   if (!input)
   {
      return -__LINE__;
   }
   memset(input, 0, _config.model_info.input.blobs[0].size);
   for (int i = 0; i < TFLOW_API_INPUT_ARRAY_SIZE; i++)
   {
     input[i] = farray[i];
   }

   // Run inference
   rc = bstorm_bstm_precompiled_exec(_config.context, _config.model, nullptr);
   if (BSTORM_IS_ERROR(rc))
   {
      return -__LINE__;
   }

   // Read output buffers
   float* output = (float *)_config.model_info.output.blobs[0].payload;
   if (!output)
   {
      return -__LINE__;
   }
   *pPseudoMos = output[0];
   *pDelay = 0; // TBD: Model no longer supports delay, may add this back later
                //      if support is possible.

   return 0;
}
