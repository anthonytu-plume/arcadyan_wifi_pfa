/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 * :>
 *
 ************************************************************************/

#ifndef __NVXLATE_CHANSPEC_H__
#define __NVXLATE_CHANSPEC_H__

/**
 * @file nvxlate_chanspec.h
 * @brief Chanspec parsing and generation utilities
 *
 * This module provides functions for parsing and generating chanspec strings
 * following Broadcom's chanspec format convention.
 *
 * Chanspec string format:
 *   [<band>'g']<channel>['/'<bandwidth>[<primary-sideband>]['/'<1st80ch>'-'<2nd80ch>]]
 *
 * Examples:
 *   "52"          - 20MHz, 5GHz (inferred), channel 52
 *   "6g1"         - 20MHz, 6GHz, channel 1
 *   "52/80"       - 80MHz
 *   "6g1/160"     - 6GHz 160MHz
 *   "6g1/320-1"   - 6GHz 320MHz with band scheme
 */

#include <stddef.h>
#include <stdbool.h>
#include "nvxlate_ret.h"
#include "nvxlate_types.h"

#define NVXLATE_CHANSPEC_STR_LEN    24

/*=============================================================================
 * Channel Constants
 *============================================================================*/

/* Band boundaries */
#define NVXLATE_CH_MIN_2G           1
#define NVXLATE_CH_MAX_2G           14
#define NVXLATE_CH_MIN_5G           36
#define NVXLATE_CH_MIN_6G           1
#define NVXLATE_CH_MAX_6G           233

/* 6GHz center channel minimums */
#define NVXLATE_CH_MIN_6G_40M       3
#define NVXLATE_CH_MIN_6G_80M       7
#define NVXLATE_CH_MIN_6G_160M      15
#define NVXLATE_CH_MIN_6G_320M      31

/* Channel spacing */
#define NVXLATE_CH_5MHZ_APART       1
#define NVXLATE_CH_10MHZ_APART      2
#define NVXLATE_CH_20MHZ_APART      4
#define NVXLATE_CH_40MHZ_APART      8
#define NVXLATE_CH_80MHZ_APART      16
#define NVXLATE_CH_160MHZ_APART     32
#define NVXLATE_CH_320MHZ_APART     64

/* Maximum channel number */
#define NVXLATE_MAXCHANNEL          224

/**
 * @brief Wireless band enumeration
 */
typedef enum {
    NVXLATE_BAND_2G = 0,
    NVXLATE_BAND_5G = 2,
    NVXLATE_BAND_6G = 3
} NvxlateBand;

/**
 * @brief Channel bandwidth enumeration
 */
typedef enum {
    NVXLATE_BW_5 = 0,
    NVXLATE_BW_10 = 1,
    NVXLATE_BW_20 = 2,
    NVXLATE_BW_40 = 3,
    NVXLATE_BW_80 = 4,
    NVXLATE_BW_160 = 5,
    NVXLATE_BW_8080 = 6,
    NVXLATE_BW_320 = 7,
    NVXLATE_BW_AUTO = 255
} NvxlateBandwidth;

/**
 * @brief Chanspec structure representing channel specification
 *
 * This structure holds all components of a channel specification including
 * band, bandwidth, control sideband, and center channel information.
 */
typedef struct {
    NvxlateBand band;            /**< Wireless band (2G, 5G, 6G) */
    NvxlateBandwidth bandwidth;  /**< Channel bandwidth */
    unsigned int ctlsb_index;    /**< Control sideband index (0-based) */
    unsigned int channel;        /**< Center channel number */
    unsigned int chan1_index;    /**< For 80+80: first 80MHz segment index */
    unsigned int chan2_index;    /**< For 80+80: second 80MHz segment index */
    unsigned int bandscheme;     /**< 6GHz 320MHz band scheme (1 or 2) */
} NvxlateChanspec;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get sideband string from index and bandwidth
 *
 * Returns:
 * - 40MHz:  "lower", "upper"
 * - 80MHz:  "ll", "lu", "ul", "uu"
 * - 160MHz: "lll", "llu", "lul", "luu", "ull", "ulu", "uul", "uuu"
 * - 320MHz: "lllll", ... "luuuu"
 *
 * @param sb_index Sideband index (0-based)
 * @param bandwidth Bandwidth enum
 * @return Sideband string, or NULL if invalid
 */
const char *nvxlate_sb_to_string(unsigned int sb_index, NvxlateBandwidth bandwidth);

/**
 * @brief Get sideband index from string and bandwidth
 * @param nval   Sideband string (e.g., "lower", "ll")
 * @param bandwidth Bandwidth enum
 * @return Sideband index (0-based), or -1 if not found
 */
int nvxlate_string_to_sb(const char *nval, NvxlateBandwidth bandwidth);

/**
 * @brief Convert bandwidth MHz to enum
 * @param bw_mhz Bandwidth in MHz
 * @return Bandwidth enum value
 */
NvxlateBandwidth nvxlate_mhz_to_bw(unsigned int bw_mhz);

/**
 * @brief Convert bandwidth enum to MHz
 * @param bw Bandwidth enum
 * @return Bandwidth in MHz
 */
unsigned int nvxlate_bw_to_mhz(NvxlateBandwidth bw);

/**
 * @brief Get bandwidth string from enum
 * @param bw Bandwidth enum
 * @return Bandwidth string ("20", "40", "80", "160", "80+80", "320", etc.)
 */
const char *nvxlate_bw_to_string(NvxlateBandwidth bw);

/**
 * @brief Get default maximum bandwidth for a given band
 * @param band Band enum
 * @return Default maximum bandwidth enum
 */
NvxlateBandwidth nvxlate_get_default_bw(NvxlateBand band);

/**
 * @brief Update chanspec with control channel
 * @param chanspec Chanspec structure
 * @param ctrl_ch Control (primary) channel number
 */
void nvxlate_chanspec_set_ctrl_channel(NvxlateChanspec *chanspec, unsigned int ctrl_ch);

/**
 * @brief Get control channel from chanspec
 * @param chanspec Chanspec structure
 * @return Control (primary) channel number
 */
unsigned int nvxlate_chanspec_get_ctrl_channel(const NvxlateChanspec *chanspec);

/**
 * @brief Get default maximum bandwidth for a given band
 *
 * @param band Band enum
 * @return Default maximum bandwidth enum
 */
NvxlateBandwidth nvxlate_get_default_bw(NvxlateBand band);

/**
 * @brief Parse chanspec string into structure
 *
 * Supported formats:
 * - "52"           - 20MHz, band inferred from channel
 * - "6g1"          - 6GHz, channel 1, 20MHz
 * - "36l", "40u"   - 40MHz with sideband suffix
 * - "52/80"        - 80MHz
 * - "6g1/160"      - 6GHz 160MHz
 * - "6g1/320-1"    - 6GHz 320MHz with band scheme
 *
 * @param str      Chanspec string to parse
 * @param chanspec Output structure
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_chanspec_parse(const char *str, NvxlateChanspec *chanspec);

/**
 * @brief Get center channels for 80+80MHz segments
 *
 * Extracts the actual center channel frequencies for both segments of an 80+80MHz
 * channel specification.
 *
 * @param chanspec Input structure (must be 80+80MHz)
 * @param seg0     Pointer to store the first segment's center channel
 * @param seg1     Pointer to store the second segment's center channel
 * @return NVXLATE_OK on success, NVXLATE_INVALID_PARAM if not 80+80MHz or invalid
 */
NvxlateRet nvxlate_chanspec_get_8080_segments(const NvxlateChanspec *chanspec, unsigned int *seg0, unsigned int *seg1);

/**
 * @brief Set center channels for 80+80MHz segments
 *
 * Sets the actual center channel frequencies for both segments of an 80+80MHz
 * channel specification.
 *
 * @param chanspec Input structure (must be 80+80MHz)
 * @param seg0     The first segment's center channel
 * @param seg1     The second segment's center channel
 * @return NVXLATE_OK on success, NVXLATE_INVALID_PARAM if not 80+80MHz or invalid channels
 */
NvxlateRet nvxlate_chanspec_set_8080_segments(NvxlateChanspec *chanspec, unsigned int seg0, unsigned int seg1);

/**
 * @brief Convert chanspec structure to string
 * @param chanspec Input structure
 * @param buf      Output buffer
 * @param size     Buffer size
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_chanspec_to_string(const NvxlateChanspec *chanspec,
                                       char *buf,
                                       size_t size);

/**
 * @brief Validate chanspec structure
 * @param chanspec Structure to validate
 * @return true if valid, false otherwise
 */
bool nvxlate_chanspec_is_valid(const NvxlateChanspec *chanspec);

/**
 * @brief Debug dump of chanspec structure
 * 
 * Prints a human-readable representation of the chanspec structure
 * to stdout, showing all fields and their interpreted values.
 * 
 * Example usage:
 *   NvxlateChanspec chanspec;
 *   nvxlate_chanspec_parse("42/80", &chanspec);
 *   nvxlate_chanspec_dump(&chanspec, "DEBUG: ");
 * 
 * Output:
 *   DEBUG: NvxlateChanspec dump:
 *   DEBUG:   band:         5g (2)
 *   DEBUG:   bandwidth:    80 (80 MHz, enum=4)
 *   DEBUG:   center_ch:    42
 *   DEBUG:   control_ch:   36
 *   DEBUG:   ctlsb_index:  0 (ll)
 *   DEBUG:   status:       VALID
 * 
 * @param chanspec Structure to dump
 * @param prefix   Optional prefix string for each line (may be NULL)
 */
void nvxlate_chanspec_dump(const NvxlateChanspec *chanspec, const char *prefix);

/**
 * @brief Infer band from channel number
 *
 * Note: Only infers 2.4GHz and 5GHz. 6GHz requires explicit prefix.
 *
 * @param channel Channel number
 * @return Band enum, or -1 if ambiguous
 */
int nvxlate_infer_band(unsigned int channel);

/**
 * @brief Convert band enum to string
 *
 * @param band Band enum value
 * @return Band string ("2g", "5g", "6g"), or NULL if invalid
 */
const char *nvxlate_band_to_string(NvxlateBand band);

/**
 * @brief Convert band string to enum
 *
 * @param band_str Band string ("2g", "5g", "6g")
 * @return Band enum value, or NVXLATE_BAND_5G as default if NULL/empty/invalid
 */
NvxlateBand nvxlate_string_to_band(const char *band_str);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_CHANSPEC_H__ */
