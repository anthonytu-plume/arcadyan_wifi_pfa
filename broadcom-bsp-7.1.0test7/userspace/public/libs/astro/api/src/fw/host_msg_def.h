/***********************************************************************
 *
 * Copyright (c) 2026 Broadcom
 * All Rights Reserved
 *
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 * 
 *    Copyright (c) 2026 Broadcom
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
 ************************************************************************/

/*
 * host_msg_def.h
 *
 *  Created on: Mar 25, 2025
 *      Author: mp904354
 */

/* WARNING: If you add or delete a message, you will need to update the union
 *          host_msg_all_t at the end of the file. This union is used to check
 *          the overall size of the messages
 */
#include <stdint.h>

#pragma once

#define PACKED_ATTR __attribute__((packed))

/* Port Id matches the RTL index */
typedef enum{
    PortId_TxGen = 0,
    PortId_OS    = 1,
    PortId_FFED  = 2,
    PortId_FFET  = 3,
    PortId_GainOffset = 4,
    PortId_Pipe  = 5,
    PortId_FFEDErr = 11,
    PortId_FFETErr = 12,
    PortId_DFEErr  = 13,
} port_id_t;

typedef enum {
    CapTypeNoDecRoamData=0,
    CapTypeNoDecData=1,
    CapTypeNoDecRoam=2,
    CapTypeDec2Roam=3,
    CapTypeDec8Data=4,
    CapTypeDec64Data=5,
} capture_type_t;

typedef struct {
    uint8_t /* port_id_t */  probe_id;
    uint8_t  probe_type;
    uint8_t  /* capture_type_t */ cap_type;
    uint8_t  start_lane;
    uint32_t nr_samples;
} PACKED_ATTR host_msg_capture_req_t;

typedef struct {
    uint8_t /* port_id_t */ probe_id;
    uint8_t  probe_type;
    uint8_t  log2_nr_samples;
    uint8_t  is_roam;
} PACKED_ATTR host_msg_stat_req_t;

/* Maximum number of samples that can be gather.
 * This value is chosen to avoid to block the host message more than
 * roughly 30ms in OS1 and OS2. In OS5, the value is divided by 4.
 * See HP_SEQ_TIMEOUT_CAPTURE_MS = (2^(EYE_LOG2_NR_SAMPLES_MAX-2)*32*5)/(50e9/(32*1000))
 */
#define EYE_LOG2_NR_SAMPLES_MAX (20)

typedef enum {
    EyeType_Roam=0,
    EyeType_RoamMinusData = 1,
    EyeType_RoamNRZTrans = 2,
    EyeType_RoamPAM4TransPrev = 3,
    EyeType_RoamPAM4TransNext = 4,
    EyeType_Data = 8,
} eye_type_t;

typedef union{
    uint16_t all;
    struct {
      uint16_t enable_mask:1;    // bit[0]: enable masking and variable div
      uint16_t reserved_1_3:3;   // bit[1:3]
      uint16_t div:3;            // bit[4:6] div 0:6
      uint16_t reserved_7:1;     // bit[7]
      uint16_t mask:6;           // bit[8:13] value betwwen 0 and 2^(6-div)-1 representing the upper bit of the bin
      uint16_t reserved_14_15:2; // bit[14:15]
    };
} eye_mask_cfg_t;

typedef struct{
    uint8_t /* port_id_t */ probe_id; /* Output Port to connect the probe */
    uint8_t /* probe_info_t */ probe_type;
    uint8_t log2_nr_samples; /* Number of samples to gather */
    uint8_t diagram; /* eye diagram
                        If >0 contains the data symbol position plus one around which the eye diagram must be taken
                           (32 equally space sliced will be computed for an overall symbol)
                        If set to 0, the roam controller is unused */
    uint8_t sample_type; /* 0:all samples, 1:data sample, 2:edge sample */
    uint8_t /* eye_type_t */ eye_type;
    eye_mask_cfg_t eye_mask;
} capture_eye_cfg_t;

typedef struct {
    capture_eye_cfg_t cfg;
    int16_t slclev[3]; /* Slicing level, only used when cfg.eye_type==EyeType_RoamNRZTrans */
} host_msg_eye_req_t;

typedef struct {
    uint8_t  mode;
    uint8_t  reserved;
    uint16_t nr_rows;
    uint16_t down_factor;
} PACKED_ATTR host_msg_cdr_stats_req_t;

typedef enum {
    MsgFfe_InitTaps             =   0,
    MsgFfe_LmsHpSeqStart        =   1,
    MsgFfe_LmsHpSeqStop         =   2,
    MsgFfe_LmsHpSeqFFERMixStart =   3,
    MsgFfe_maxCmdId, // Must stay last
} msg_ffe_cmd_t;

typedef struct {
    uint8_t /*msg_ffe_cmd_t*/ ffe_cmd;
    uint8_t   ffe_type;
    struct{
      uint8_t is_pam4:1;
      uint8_t is_set_level:1;
      uint8_t reserved_A_2_7:6;
    };
    uint8_t   mu;
    uint8_t   leakgain;
    uint8_t   lambda;
    uint8_t   num_precursor;
    uint8_t   roam_ui_pos; /* Selected data symbol only used for FFER */
    int16_t   roam_pi_off; /* Offset in pi from data symbol only used for FFER */
    uint16_t  acc_cycles;
    uint32_t  mask_disable;
    int16_t   taps[32];
    int16_t   slclev[3];
    uint8_t   ffer_mix_acc_period; /* Acc period of the same type of symbol for FFER mix mode */
    uint8_t   reserved;
    int16_t   dlev[4];
} host_msg_ffe_req_t;

typedef enum {
    NRZ=0, PAM4,
} SymbolType_t;

typedef enum {
    OS1=0, OS2, OS4, OS5, OS20,
} OSType_t;

typedef enum {
    APD=0, MPD,
} PDType_t;

typedef union {
    uint8_t all;
    struct {
      uint8_t /* SymbolType_t */ symbol_type:1;
      uint8_t /* OSType_t */ os_type:3;
      uint8_t /* PDType_t */ pd_type:1;
      uint8_t id:3; // Various type
    };
} SerdesMode_t;

// Predefined values
static const SerdesMode_t PAM4_100G_MM = {.symbol_type=PAM4, .os_type=OS1, .pd_type=MPD};
static const SerdesMode_t PAM4_50G     = {.symbol_type=PAM4, .os_type=OS2, .pd_type=APD};
static const SerdesMode_t PAM4_50G_MM  = {.symbol_type=PAM4, .os_type=OS2, .pd_type=MPD};
static const SerdesMode_t NRZ_50G_MM   = {.symbol_type=NRZ,  .os_type=OS1, .pd_type=MPD};
static const SerdesMode_t NRZ_25G      = {.symbol_type=NRZ,  .os_type=OS2, .pd_type=APD};
static const SerdesMode_t NRZ_25G_MM   = {.symbol_type=NRZ,  .os_type=OS2, .pd_type=MPD};
static const SerdesMode_t NRZ_10G      = {.symbol_type=NRZ,  .os_type=OS5, .pd_type=APD};
static const SerdesMode_t NRZ_10G_MM   = {.symbol_type=NRZ,  .os_type=OS5, .pd_type=MPD};

typedef enum{
    PipeMode_transparent=0,
    PipeMode_MLSE,
    PipeMode_DFE,
} PipeMode_t;

typedef enum{
    VgaShape3dB=0,
    VgaShapeB6dB=1,
    VgaShapePAM4_MaxLoss=2,
    VgaShapeLast,
} vga_shape_t;

typedef union{
    uint32_t all;
    struct{
        uint32_t reserved_0_0:1;     // bit[0]
        uint32_t disable_pll:1;      // bit[1]
        uint32_t reserved_2:1;       // bit[2]
        uint32_t enable_rxchk:1;     // bit[3]
        uint32_t order_1_pll:1;      // bit[4]
        uint32_t reserved_5_5:1;     // bit[5]
        uint32_t freq_offset_est:1;  // bit[6]
        uint32_t agc_disable:1;      // bit[7]
        uint32_t enable_phase_opt:1; // bit[8]
        uint32_t disable_eq_ffet:1;  // bit[9]
        uint32_t disable_eq_ffed:1;  // bit[10]
        uint32_t disable_eq_pipe:1;  // bit[11]
        uint32_t reserved_12_26:15;  // bit[12:26]
        uint32_t cdr_lock_capture:1; // bit[27]: Provide the capture of 20us of the CDR lock (PD stability will not be computed in that case)
        uint32_t phase_int_lpbk_en:1;  // bit[28]: Enable the digital loopback using the phase interpolator
        uint32_t disable_acal:1;     // bit[29]: Disable the AFE calibration. Previous AFE parameters will be used.
        uint32_t ate_lpbk:1;         // bit[30]: Enable the ATE loopback mode. Will send 2 CW and allow analysis of them (serdes mode must be NRZ_50G)
        uint32_t dbg_mode:1;         // bit[31]: Force debug mode in bootstrap (will block after the init and wait on resume to continue)
    };
} serdes_cfg_flags_t;

typedef union{
    uint16_t all;
    struct{
        uint16_t ffed_lms:1;
        uint16_t ffet_update:1;
        uint16_t ffet_update_mode:2; // 0: Use fs/4, 1: Use fs/8, 2: Use composite
        uint16_t reserved_4_15:12;
    };
} tracking_flags_t;

typedef union {
    uint8_t all;
    struct {
        uint8_t inv_elec_pol:1; // Electric polarity 0: no inversion, 1: inversion
        uint8_t inv_opt_pol:1;  // Only in PAM4, NRZ optical polarity 0: no inversion, 1: inversion
        uint8_t gray_disable:1; // Only in PAM4, 0: PAM4 gray enable, 1: PAM4 gray disable;
        uint8_t endianess:1;    // Only in PAM4, 0: MSB bit first received, 1: LSB bit first received
    };
} rx_demap_info_t;

typedef struct {
    SerdesMode_t             serdes_mode; // Must stay first
    int8_t                   freq_offset_ppm; // Force an offset in ppm at startup
    struct{
        uint8_t /* PipeMode_t */ pipe_mode:2;
        uint8_t /* vga_shape_t */ vga_shape:3;
        uint8_t reserved_6_7:2;
    };
    int8_t                   pi_offset;    // Add a fix pi_offset to the phase optimization algorithm
    serdes_cfg_flags_t       cfg_flags;
    uint16_t                 phase_offset; // Force a phase offset before the freq estimate and locking (in pi step)
    tracking_flags_t         tracking_flags; // Can be modified at run-time with tracking_cfg message
    rx_demap_info_t          rx_demap_info;
    uint8_t                  reserved[3];
} PACKED_ATTR host_msg_serdes_enable_req_t;

typedef struct {
    uint8_t  /* port_id */ port_id; // Need a roam at the output, so only FFE-D or DspOS
    uint8_t  log2_nr_samples; // nr of samples to gather per correlation
    uint8_t  start_symbol;  // start sample position to scan (value between 0 and 31)
    uint8_t  ref_symbol;    // The data symbol nearest from the ref_sample will be taken for the correlation
    uint8_t  stop_symbol;    // end sample position to scan (value between 0 and 31)
} PACKED_ATTR host_msg_roam_corr_req_t;


typedef struct {
    tracking_flags_t tracking_flags;
} PACKED_ATTR host_msg_tracking_cfg_req_t;

typedef struct {
    uint16_t pd_offset; // Measurement of the phase will be done at +/- pd_offset
    uint16_t pd_step;   // Maximum step size to move phase offset. Step will be applied every 10 us
    uint8_t  log2_nr_samples; // Number of samples to correlate each point
    uint8_t  reserved;
} PACKED_ATTR host_msg_pd_gain_req_t;

typedef struct {
    int32_t  gain; // Gain per UI of the PD
    uint32_t data_addr; // Internal address to raw data for debug (format depends on the code)
    int16_t  n_data; // Number of data points
} PACKED_ATTR host_msg_pd_gain_rep_t;

typedef struct {
    uint8_t dbg_ctrl;
    uint8_t reservedA;
    uint16_t reservedB;
    serdes_cfg_flags_t   cfg_flags;
} PACKED_ATTR host_msg_resume_boot_req_t;

typedef union{
    uint16_t all;
    struct{
        uint16_t set_cw:1;         // bit[0]    Set the CW value in the Tx Gen
        uint16_t adc_shuffle:1;    // bit[1]    Compute the ADC shuffle values of the CW
        uint16_t adc_freq:1;       // bit[2]    Compute the ADC frequency report of the CW
        uint16_t reserved_3_14:12; // bit[3:14]
        uint16_t debug:1;          // bit[15]   To trigger debug code
    };
} ate_req_actions_t;

typedef struct {
    ate_req_actions_t  actions;
    uint16_t           cw_bin;      // Bin [0:511] of the CW, freq = cw_bin/(1<<log2_n_bin)*50GHz
    uint8_t            cw_gain;     // Gain of the CW FIXME: range ?
    uint8_t            log2_n_bin;  // Number of bin in power of 2. Used only for set_cw action. For shuffle and freq analysis, the
                                    // value is fixed to 10, i.e. 1024 bin.
    uint8_t            reserved[2];
} PACKED_ATTR host_msg_ate_req_t;

typedef struct {
    int16_t enob; // In 1/256 of bits

    int16_t sfdr;
    uint16_t sfdr_bin;

    int16_t iirm4; // fs/4-fin
    uint16_t iirm4_bin;
    int16_t iirp4; // fs/4+fin
    uint16_t iirp4_bin;

    int16_t iir81; // fs/8-fin
    uint16_t iir81_bin;
    int16_t iir82; // fs/8+fin
    uint16_t iir82_bin;
    int16_t iir83; // 3*fs/8-fin
    uint16_t iir83_bin;
    int16_t iir84; // 3*fs/8+fin
    uint16_t iir84_bin;

    int16_t hd2; // 2*fin
    uint16_t hd2_bin;
    int16_t hd3; // 3*fin
    uint16_t hd3_bin;
    int16_t hd4; // 4*fin
    uint16_t hd4_bin;
    int16_t hd5; // 5*fin
    uint16_t hd5_bin;

    int16_t fs_div4;
    int16_t fs_div8;

    int16_t thd;
    int16_t thd23;

    uint16_t irr2_bin;
    int16_t irr2;
} PACKED_ATTR adc_freq_res_t;

typedef struct {
    uint16_t max_abs_err;
    int16_t  max_err_code;
} PACKED_ATTR adc_shuffle_res_t;

typedef struct {
    adc_shuffle_res_t adc_shuffle;
    adc_freq_res_t    adc_freq_res;
} PACKED_ATTR host_msg_ate_rep_t;

typedef struct {
    uint8_t /* port_id_t */ probe_id;
    uint8_t  log2_nr_samples;
    uint8_t  prbs;    /* Tx data PRBS type */
    uint8_t  diagram; /* If set to 0:  BER of the data samples
                         If set to >0: bathtub of the roam samples at 32 roam position around UI centered
                         on nth data symbols (n=diagram). Only meaningful at DspOS, FFE-T and FFE-D output */
} PACKED_ATTR host_msg_bathtub_req_t;

typedef enum {
    CorrFFEDsliceFFED = 0,
    CorrFFEDsliceAna  = 1,
    CorrAnaAna        = 2,
} corr_data_type_t;

typedef struct {
    uint8_t /* corr_type_t */ corr_type;
    uint8_t  log2_nr_samples; /* Number of slice samples or analog samples that will be correlated.
                                 It counts also samples that will be filtered out by lane_selection
                                 if enabled */
    int8_t   min_delay; // -32:95
    int8_t   max_delay; // -32:95
    uint8_t  step_delay;
    uint32_t first32_lanes;  //  Bit map with the ADC lane to correlated (first  32).
    uint32_t next32_lanes;  //  Bit map with the ADC lane to correlated (first  32).
} PACKED_ATTR host_msg_data_corr_req_t;

typedef enum {
    CdrMsgTypeRead = 0,
    CdrMsgTypeWrite = 1,
    CdrMsgTypeScurve = 2,
} cdr_msg_type_t;

typedef struct{
    int16_t pgain_mult;
    int16_t igain_mult;
    int8_t pgain_sh;
    int8_t igain_sh;
    int8_t sumval_sh;
    int8_t reserved;
} cdr_cfg_t;

typedef struct {
    uint8_t  msg_type;
    uint8_t  reserved[3];
    cdr_cfg_t cdr_cfg;
}  host_msg_cdr_msg_req_t;

typedef struct {
    cdr_cfg_t cdr_cfg;
}  host_msg_cdr_msg_rep_t;

typedef enum {
    BerMsgStart,
    BerMsgStop,
    BerMsgGetCounters,
} ber_msg_type_t;

typedef struct {
    uint8_t msg_type;
    uint8_t probe_id;
    uint8_t prbs;
    uint8_t reserved;
} host_msg_ber_msg_req_t;

typedef struct {
    uint8_t  is_lock; // Indicate if the system is still lock or lock has been lost.
    uint8_t  reserved[7];
    uint64_t n_bits;
    uint64_t n_errors;
} host_msg_ber_msg_rep_t;

// Array used to define the overall size of messages. It needs to include all messages and replies.

typedef union {
    // Request messages
    host_msg_capture_req_t       capture_req;
    host_msg_stat_req_t          stat_req;
    host_msg_eye_req_t           eye_req;
    host_msg_cdr_stats_req_t     cdr_stats_req;
    host_msg_ffe_req_t           ffed_req;
    host_msg_serdes_enable_req_t serdes_enable_req;
    host_msg_roam_corr_req_t     roam_corr_req;
    host_msg_tracking_cfg_req_t  tracking_cfg_req;
    host_msg_pd_gain_req_t       pd_gain_req;
    host_msg_resume_boot_req_t   resume_boot_req;
    host_msg_ate_req_t           ate_req;
    host_msg_bathtub_req_t       bathtub_req;
    host_msg_cdr_msg_req_t       cdr_msg_req;
    host_msg_ber_msg_req_t           ber_msg_req;

    // Reply messages
    host_msg_pd_gain_rep_t       pd_gain_rep;
    host_msg_ate_rep_t           ate_rep;
    host_msg_cdr_msg_rep_t       cdr_msg_rep;
    host_msg_ber_msg_rep_t       ber_msg_rep;
} PACKED_ATTR host_msg_all_t;
