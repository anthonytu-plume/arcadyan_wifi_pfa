/*
 * Required functions exported by the wlc_pdrssi.c
 * to common driver code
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
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wlc_ftmmthd.h 872007 2026-05-06 12:08:24Z $
 */

#ifndef _wlc_ftmmthd_h
#define _wlc_ftmmthd_h

/****************************************************
 * Assumption is that we can use the same interface for different
 * methods. We will start with rssi based proximity method.
 * The state machine is as follows.
*****************************************************
*/
typedef struct pdmthd_interface  pdmthd_if_t;

/****************************************************
 * Function Type:
 * int (*pdm_configure) (pdmthd_if_t *svcif);
 * Purpose:
 * Configures the initialization parameters of any proximity detection
 * methods. The configmsgs_t  is a union that contains configufation
 * messages for many methods.
 * Return value:
*****************************************************
 */
typedef int (*pdm_configure)(pdmthd_if_t *svcif, uint8 mode, wlc_bsscfg_t *bsscfg);

/****************************************************
 * Function Type:
 * int (*pdm_start)(pdmthd_if_t *svcif, bool start);
 * Purpose:
 * Starts the state machine of the proximity method.
 * Return value:
*****************************************************
 */
typedef int (*pdm_start)(pdmthd_if_t *svcif, bool start);

/****************************************************************
 * Function Type:
 * int (*pdm_pushaf)(pdmthd_if_t *  svcif, struct ether_addr *sa,
 * struct ether_addr *da, wlc_d11rxhdr_t *wrxh, uint8 *body, int body_len);
 * Purpose:
 * The upper layer pushes the action frames from WLC to proximity detection method.
 * Returnvalue:
*****************************************************************
 */
typedef int (*pdm_pushaf)(pdmthd_if_t *  svcif, struct ether_addr *sa,
    struct ether_addr *da, wlc_d11rxhdr_t *wrxh, uint8 *body, int body_len, uint32 rspec);

/********************************************************
 * Function Type:
 * int (*pdm_status)(pdmthd_if_t *svcif, bool *is_active, wl_proxd_status_iovar_t *iovp);
 * Purpose:
 * This interface get the proximity detection status.
 * Return value:
***********************************************************
 */
typedef int (*pdm_status)(pdmthd_if_t *svcif, bool *is_active, wl_proxd_status_iovar_t *iovp);

/********************************************************
 * Function Type:
 * int (*pdm_release)(pdmthd_if_t *  svcif);
 * Purpose:
 * This interface releases all memory associated with this particular
 * method. Upper layer should not call any further access to proximity
 * detection methods.
 * Returnvalue:
**********************************************************
 */
typedef int (*pdm_release)(pdmthd_if_t *  svcif);

/****************************************************
 * Function Type:
 * int (*pdm_monitor) (pdmthd_if_t *svcif, struct ether_addr *peer);
 * Purpose:
 * Start the monitor mode of state machine of the proximity method.
 * Return value:
*****************************************************
 */
typedef int (*pdm_monitor)(pdmthd_if_t *svcif, struct ether_addr *peer);

/****************************************************
 * Function Type:
 * typedef int (*pdm_rw_params)(void *params, len, bool write);
	read/write module parameters
*****************************************************
 */
typedef int (*pdm_rw_params)(pdmthd_if_t *svcif, void *pbuf, int len, bool write);

/****************************************************
 * Function Type:
 * typedef int (*pdm_collect)(void *params, ...);
	read module collecting data
*****************************************************
 */
typedef int (*pdm_collect)(pdmthd_if_t *svcif, wl_proxd_collect_query_t *quety,
	void *buff, int len, uint16 *reqLen);

/****************************************************
 * Function Type:
 * typedef int (*pdm_offload_result)(void *params, ...);
	Get results from the offload processing
*****************************************************
 */
typedef int (*pdm_offload_result)(pdmthd_if_t *svcif, struct pdsvc_offload_results *res);

/* structure declaration for function interfaces */
/* function calls for proximity detection method */
struct pdmthd_interface {
	pdm_configure			mconfig;	/* config function */
	pdm_start			mstart;		/* for start & stop */
	pdm_pushaf			mpushaf;	/* process rxed action frame */
	pdm_status			mstatus;	/* get status */
	pdm_release			mrelease;	/* release the method */
	pdm_monitor			mmonitor;	/* monitor the state */
	pdm_rw_params			rw_params;	/* get parameters */
	pdm_collect			collect;	/* get collect data */
	wl_proxd_params_common_t	*params_ptr;	/* points to methods params */
	pdm_offload_result		offload_result;	/* get the measurement results
							 * from offload processor
							 */
};

/* Params required for post processings */
typedef struct tof_rtd_adj_params {
	int         bw;         /* bandwidth */
	uint16      subband;    /* subband */
	int32       *H;         /* channel freq response */
	uint16      nfft;       /* Size of the FFT */
	uint8       log2_nfft;	/* log2 value of nfft */
	uint16      h_ts;       /* Sampling time, in q3 format */
	int         thresh_log2[2]; /* log2 number of simple threshold crossing */
	int         thresh_scale[2]; /* scale number of simple threshold crossing */
	int         w_len;      /* search window length */
	int         w_offset;   /* search window offset */
	bool        gd_shift;   /* center window using gd */
	int32       gd;         /* gd in samples */
	int32       gd_ns;      /* gd in ns */
	int32       adj_ns;     /* RX time adjustment */
	int32       *p_A;       /* RSSI refine */
	uint16      bitflip_thresh; /* bit flip threshold */
	uint16      snr_thresh; /* SNR flip threshold */
	int32       *w_ext;     /* hardware channel smoothing data */
	bool        tdcs_en;    /* Read from TDCS memory */
	uint16      buf_len;    /* Length of buffer allocated for post-processing */
	uint16      buf_len_extra; /* If any extra buffer needs to be allocated */
} tof_rtd_adj_params_t;

/*
 * proximity service (pdsvc.c) keeps all methods .create calls in an array of fn[] ptrs
 * of this type, the array is initialized in pdsvc ATTACH function
 * so all method's create fn must follow this prototype ( e.g TOF cr method)
 */
typedef pdmthd_if_t* (*proxd_method_create)(wlc_info_t *wlc, uint16 mode,
	pdsvc_funcs_t* funcsp, struct ether_addr *selfmac, pdsvc_payload_t *payloadp);

extern int32 wlc_ftm_average(int32 *arr, int n);
extern uint32 wlc_ftm_deviation(int32 *arr, int32 mean, int n, uint8 decimaldigits);
#ifdef WL_PROXD_OUTLIER_FILTERING
extern void wlc_ftm_sortasc(int32 *arr, uint16 arr_size);
extern int32 wlc_ftm_median(int32 *arr, uint16 arr_size);
#endif /* WL_PROXD_OUTLIER_FILTERING */
extern uint32 wlc_ftm_sqrt(uint32 x);

extern int wlc_tof_rtd_adj(wlc_info_t *wlc, tof_rtd_adj_params_t *params,
	int32 *chan_data, uint32 *chan_data_len);

#endif /* _wlc_ftmmthd_h */
