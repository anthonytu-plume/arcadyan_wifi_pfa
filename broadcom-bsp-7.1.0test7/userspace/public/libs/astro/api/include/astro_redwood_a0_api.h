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

/**
 * @file astro_redwood_a0_api.h
 * @author Ben Bradshaw
 * @brief API (version: 2.5.1) for interaction with astro microprocessor
 */

#include <stdint.h>

#pragma once

#ifndef ASTRO_REDWOOD_A0_API_H
#define ASTRO_REDWOOD_A0_API_H

/**
 * @brief Serdes modes supported by astro firmware.
 */
typedef enum
{
    ASTRO_PAM4_100G_MM =  0, /**< PAM4 100GS/s mueller and muller */
    ASTRO_PAM4_50G,          /**< PAM4 50GS/s                     */
    ASTRO_PAM4_50G_MM,       /**< PAM4 50GS/s mueller and muller  */
    ASTRO_NRZ_50G_MM,        /**< NRZ 50GS/s mueller and muller   */
    ASTRO_NRZ_25G,           /**< NRZ 25GS/s                      */
    ASTRO_NRZ_25G_MM,        /**< NRZ 25GS/s mueller and muller   */
    ASTRO_NRZ_10G,           /**< NRZ 10GS/s                      */
    ASTRO_NRZ_10G_MM,        /**< NRZ 10GS/s mueller and muller   */
    ASTRO_NUM_MODES,
    ASTRO_MODE_UNSET = ASTRO_NUM_MODES
} astro_serdes_mode_t;

/**
 * @brief Serdes port IDs supported by astro_redwood_a0_get_eye.
 */
typedef enum
{
    ASTRO_DSPOS      = 1,    /**< DspOs port         */
    ASTRO_FFED       = 2,    /**< FFED port          */
    ASTRO_FFET       = 3,    /**< FFET port          */
    ASTRO_MLSE       = 5,    /**< MLSE port          */
    ASTRO_NUM_PORTS
} astro_port_id_t;

/**
 * @brief Lane states of astro.
 */
typedef enum
{
    ASTRO_LANE_IDLE =  0,   /**< Lane idle */
    ASTRO_LANE_AFE_CALIB,   /**< Lane in afe calibration process */
    ASTRO_LANE_BOOT,        /**< Lane entering boot process      */
    ASTRO_LANE_BOOTSTRAP,   /**< Lane in bootstrap process       */
    ASTRO_LANE_TRACKING,    /**< Lane in tracking mode           */
    ASTRO_LANE_WARM_RELOCK, /**< Lane in warm relock process     */
    ASTRO_LANE_WARM_REBOOT, /**< Lane in warm reboot process     */
    ASTRO_LANE_ATE,         /**< Lane performing ATE process     */
    ASTRO_NUM_STATES
} astro_lane_state_t;

/**
 * @brief Bootstrap substates for astro.
 */
typedef enum
{
    ASTRO_BOOTSTRAP_INIT = 0,    /**< Init state                   */
    ASTRO_BOOTSTRAP_AGC,         /**< Adaptive gain control        */
    ASTRO_BOOTSTRAP_CDR,         /**< Clock and data recovery      */
    ASTRO_BOOTSTRAP_FFET,        /**< FFET tuning                  */
    ASTRO_BOOTSTRAP_FFED,        /**< FFED tuning                  */
    ASTRO_BOOTSTRAP_PIPE,        /**< MLSE LMS pipe stage          */
    ASTRO_BOOTSTRAP_RXCHECK,     /**< Check stage                  */
    ASTRO_BOOTSTRAP_END,         /**< End state                    */
    ASTRO_BOOTSTRAP_NUM_STATES
} astro_bootstrap_substate_t;

typedef enum
{
    ASTRO_RENDER_PRINTS_UNSET = 0, /**< Render prints option not set ormat        */
    ASTRO_RENDER_PRINTS_ENABLE,    /**< Render prints into readable format        */
    ASTRO_RENDER_PRINTS_DISABLE,   /**< Do not render prints into readable format */
} astro_render_prints_t;

/**
 * @brief Tracking substates for astro.
 */
typedef enum
{
    ASTRO_TRACK_INIT = 0,
} astro_track_substate_t;

/**
 * @brief PRBS options for astro.
 */
typedef enum
{
    ASTRO_PRBS31 = 5,
    ASTRO_PRBS23 = 4,
    ASTRO_PRBS15 = 3,
    ASTRO_PRBS11 = 2,
    ASTRO_PRBS9  = 1,
    ASTRO_PRBS7  = 0,
    ASTRO_PRBS58 = 6,
    ASTRO_PRBS49 = 7,
    ASTRO_PRBS10 = 8,
    ASTRO_PRBS20 = 9,
    ASTRO_PRBS13 = 10,
} astro_prbs_t;

/**
 * @brief Polarity option
 */
typedef enum
{
    ASTRO_NON_INVERTED_POLARITY = 0,
    ASTRO_INVERTED_POLARITY     = 1,
} astro_polarity_option_t;

#define ASTRO_EYE_NUM_SLICES           32
#define ASTRO_EYE_SAMPLES_PER_SLICES   64
#define ASTRO_EYE_NUM_BER_LEVELS       13

/**
 * @brief Release version of this API
 * @return Returns string representation of api version
 */
const char *astro_redwood_a0_get_api_version_str(void);

/**
 * @brief Download ucode into astro.
 * @param elf_file Elf file location on host filesystem
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_ucode_download(const char* elf_file);

/**
 * @brief Download ucode into astro.
 * @param elf_data Pointer to elf data
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_ucode_binary_download(const uint8_t* elf_data);

/**
 * @brief Get lane state and substate.
 * @param[out] state State of lane
 * @param[out] substate Substate of lane
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_lane_state(astro_lane_state_t *state, uint8_t *substate);

/**
 * @brief Return string of current lane state.
 * @param state Lane state
 * @return Returns string representation of current lane state.
 */
const char *astro_redwood_a0_get_lane_state_str(astro_lane_state_t state);

/**
 * @brief Return string of current bootstrap state (assumes lane state is ASTRO_LANE_BOOTSTRAP)
 * @param state Bootstrap state
 * @return Returns string representation of current bootstrap state.
 */
const char *astro_redwood_a0_get_bootstrap_state_str(astro_bootstrap_substate_t state);

/**
 * @brief Stop astro core. Halts all processing on the core and stops the core
 * such that a new download of ucode can be undertaken. If this isn't called
 * download is very likely to fail. This can be called on a core that is already
 * stopped.
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_stop_core(uint32_t host_msg_timeout_msecs);

/**
 * @brief Detect if astro core has crashed. If core has crashed then extract
 * dump information.
 * @param[out] crashed 1: core has crashed, 0: core has not crashed
 * @param[out] dump    Dump information
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_crashed(uint32_t *crashed, uint32_t dump[8]);

/**
 * @brief BER start checker
 * @param[out] is_lock 1: is in lock, 0: is not in lock
 * @param prbs PRBS type
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_ber_start(uint8_t *is_lock, astro_prbs_t prbs, uint32_t timeout_msecs);

/**
 * @brief BER stop checker
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_ber_stop(uint32_t timeout_msecs);

/**
 * @brief BER get counters from checker
 * @param[out] is_lock 1: PRBS was locked for entire measurement, 0: PRBS lost lock during measurement
 * @param[out] n_bits - number of bits received
 * @param[out] n_errors - number of errors detected during measurement
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_ber_get_counters(uint8_t *is_lock, uint64_t *n_bits, uint64_t *n_errors, uint32_t timeout_msecs);

/**
 * @brief Get build version of astro ucode, this will be the release version if the api
 * is from a numbered release and 0.0.0 otherwise.
 * @param[out] major Major version number
 * @param[out] minor Minor version number
 * @param[out] rev   Revision version number
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_build_version(uint8_t *major, uint8_t *minor, uint8_t *rev);

/**
 * @brief Get build author of astro ucode, this will be the result of 'whoami' at the point
 * the ucode was built.
 * @param[out] author The author
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_build_author(char *author);

/**
 * @brief Get git commit sha at the point the ucode was built/released.
 * @param[out] git_commit SHA of git commit
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_build_git_commit(uint32_t *git_commit);

/**
 * @brief Get date/time information at the point the ucode was built
 * @param[out] year Year (without century) at build time
 * @param[out] month Month at build time
 * @param[out] day Day of month at build time
 * @param[out] hour Hour at build time
 * @param[out] minute Minute at build time
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_build_date_time(uint32_t *year,uint32_t *month,uint32_t *day,
                                         uint32_t *hour,uint32_t *minute);

/**
 * @brief Get build ID at the point the ucode was built. This ID is a random
 * 32 bit number generated at build time.
 * @param[out] id Build ID
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_build_id(uint32_t *id);

/**
 * @brief Enable serdes in chosen mode. This will start the bootstrap code
 * internally on the astro in the mode supplied.
 * @param serdes_mode Serdes mode to enable
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_enable_serdes(astro_serdes_mode_t serdes_mode, uint32_t host_msg_timeout_msecs);

/**
 * @brief Disable serdes.
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_disable_serdes(uint32_t host_msg_timeout_msecs);

/**
 * @brief Perform CDR relock
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_cdr_relock(void);

/**
 * @brief Get current serdes mode.
 * @param[out] serdes_mode Serdes mode currently in use on astro.
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_serdes_mode(astro_serdes_mode_t *serdes_mode);

/**
 * @brief Return string of current serdes mode.
 * @param[out] serdes_mode Serdes mode
 * @return Returns string representation of current serdes mode.
 */
const char *astro_redwood_a0_get_serdes_mode_str(astro_serdes_mode_t serdes_mode);

/**
 * @brief Get eye data from specified port
 * @details Get eye data, note that the slices parameter must point to a
 * previously allocated array of floats, array size
 * ASTRO_EYE_NUM_SLICES * ASTRO_EYE_SAMPLES_PER_SLICES
 * @param[out] slices eye data slices
 * @param port_id Point in system at which to take the eye diagram
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_eye(float *slices,
                             astro_port_id_t port_id,
                             uint32_t host_msg_timeout_msecs);

/**
 * @brief Get eye ber data from specified port.
 * @details Get eye ber data, note that the ber parameter must point to a previously
 * allocated array of floats, array size:
 * ASTRO_EYE_NUM_SLICES * ASTRO_EYE_NUM_BER_LEVELS
 * @param[out] ber eye ber data
 * @param port_id Point in system at which to take the eye ber data
 * @param host_msg_timeout_msecs Timeout for host message interaction with astro
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_get_eye_ber( float* ber,
                                  astro_port_id_t port_id,
                                  uint32_t host_msg_timeout_msecs);

/**
 * @brief Initialise print mgr that extracts astro debug print data
 * @details Print mgr uses elf_file to locate strings
 * @param render_option Indicates whether to render the print data into strings or not
 * @param elf_file Elf file location on host filesystem
 * @param print_file Location on host filesystem for the print data (either rendered strings or binary data depending
 *        on render_option). If set to NULL render option must be set to ASTRO_RENDER_PRINTS_DISABLE in which case the
 *        rendered prints will be directed to stdout.
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_print_mgr_ucode_init(astro_render_prints_t render_option, const char *elf_file,
                                          char *print_file);

/**
 * @brief Initialise print mgr that extracts astro debug print data
 * @details Print mgr uses elf_data array to locate strings
 * @param render_option Indicates whether to render the print data into strings or not
 * @param elf_data Pointer to elf data
 * @param print_file Location on host filesystem for the print data (either rendered strings or binary data depending
 *        on render_option). If set to NULL render option must be set to ASTRO_RENDER_PRINTS_DISABLE in which case the
 *        rendered prints will be directed to stdout.
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_print_mgr_ucode_binary_init(astro_render_prints_t render_option, const uint8_t *elf_data,
                                                 char *print_file);

/**
 * @brief Extract astro debug prints
 * @details Prints either rendered strings or data to a file (or stdout) dependent on init call
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_print_mgr_handler(void);

/**
 * @brief Shutsdown astro print mgr object
 */
void astro_redwood_a0_print_mgr_shutdown(void);

/**
 * @brief Set astro msecs polling delay, default value is 50
 * @param msecs_poll_delay Delay used in msecs when interacting with astro
 */
void astro_redwood_a0_set_poll_delay_msecs(uint32_t msecs_poll_delay);

/**
 * @brief Retrieve print mgr statistics
 * @param[out] msgs_received Number of debug print messages received
 * @param[out] msgs_dropped Number of debug print messages dropped
 */
void astro_redwood_a0_print_mgr_statistics(int *msgs_received, int *msgs_dropped);

/**
 * @brief Return string representation of last firmware error
 * @details Allocation of returned string done internally.
 * @return String representation of last firmware error.
 */
const char *astro_redwood_a0_get_error_str(void);

/**
 * @brief Clear previous firmware error
 */
void astro_redwood_a0_clear_error(void);

/**
 * @brief Sets electrical rx polarity
 * @details This must be called prior to enabling serdes (will return error if this is not the case)
 * @param polarity Sets electrical polarity to non-inverted or inverted
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_serdes_config_set_electrical_rx_polarity(const astro_polarity_option_t polarity);

/**
 * @brief Gets electrical rx polarity
 * @param[out] Returns configured polarity (non-inverted or inverted)
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_serdes_config_get_electrical_rx_polarity(astro_polarity_option_t *polarity);

#endif
