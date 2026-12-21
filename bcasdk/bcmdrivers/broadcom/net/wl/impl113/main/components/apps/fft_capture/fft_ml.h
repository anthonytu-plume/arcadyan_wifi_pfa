/*
 * FFT Machine Learning interface
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 * $Id: $
 */

#ifndef __FFT_ML_H__
#define __FFT_ML_H__

#define ML_MAX_TENSOR_RANK 4

typedef enum ml_model_quant {
	QUANT_INVALID = 0,
	QUANT_UINT8,
	QUANT_UINT32,
	QUANT_FLOAT32
} ml_model_quant_t;

typedef struct ml_tensor_dim {
	ml_model_quant_t quant;
	unsigned int     byte_count;
	unsigned int     rank; // 1 to ML_MAX_TENSOR_RANK
	unsigned int     dimensions[ML_MAX_TENSOR_RANK];
} ml_tensor_dim_t;

#define ML_MAX_FILENAME_LEN 128
typedef struct ml_model_spec {
	char             filename[ML_MAX_FILENAME_LEN];
	ml_tensor_dim_t  input_dimensions;
	ml_tensor_dim_t  output_dimensions;
	bool             accelerate;
} ml_model_spec_t;

typedef struct ml_tensor {
	ml_tensor_dim_t  dimensions;
	void *           data;       // tensor array
} ml_tensor_t;

#if defined(__cplusplus)
extern "C"
{
#endif
	void *ml_init(ml_model_spec_t *spec);
	void ml_deinit(void *ml);
	int ml_infer(void *ml, ml_tensor_t *in, ml_tensor_t *out);
	void ml_print_model_info(void *ml);
#if defined(__cplusplus)
}
#endif

#endif /*__FFT_ML_H__ */
