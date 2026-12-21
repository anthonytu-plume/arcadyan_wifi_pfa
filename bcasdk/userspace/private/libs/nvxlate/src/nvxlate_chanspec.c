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

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "bcm_ulog.h"

#include "nvxlate_chanspec.h"

/************************************************************************
 * Chanspec ASCII Format
 * In general, the chanspec ASCII format specifies the band, primary channel,
 * bandwidth. Additionally, for 40 MHz channels in the 2 GHz band, the primary
 * sub-band is specified. BCA supports 80+80Mhz in contiguous mode only.
 *
 * The syntax is:
 *
 * [ <band> 'g' ] <channel> [ '/' <bandwidth> [ <primary-sideband> / <scheme> ]
 *
 * <band>(optional) 2, 4, 5, 6 for 2.4GHz, 4GHz, 5GHz, and 6GHz respectively.
 * Default value is 2g if channel <= 14, otherwise 5g.
 *
 * <channel>primary 20 MHz channel of 20 Mhz, 40MHz, 80MHz, 160MHz, or 80+80MHz channels.
 *
 * <bandwidth>(optional) 20, 40, 80, 160, 320 or 80+80. Default value is 20.
 *
 * <primary-sideband>'u' or 'l' (only for 2.4GHz band 40MHz) For 2.4GHz band
 * 40MHz channels, the same primary channel may be the upper sideband for one
 * 40MHz channel, and the lower sideband for an overlapping 40MHz channel.
 * The {u: upper, l: lower} primary sideband indication disambiguates which
 * 40MHz channel is being specified. For 40MHz in the 5GHz or 6GHz band and all
 * channel bandwidths greater than 40MHz, the U/L specificaion is not necessary
 * or allowed since the channels are non-overlapping and the primary 20MHz channel
 * position is derived from its position in the wide bandwidth channel.
 *
 * <scheme>'-1' or '-2' (only for 6GHz 320MHz) For 6GHz band 320MHz channels, there
 * are two 'schemes, 320-1 and 320-2 and some primary channels fall into both schemes
 * (e.g. 6g33/320). The -1 or -2 suffix may be used to specified the intended scheme.
 * The { -1, -2 } scheme indication disambiguates which 320MHz channel is being specified.
 * If no indication is given, SW will default to the lowest possible channel
 * (meaning 320-1 if available, and 320-2 otherwise).
 *
 *
 * In its simplest form, the ASCII chanspec is a 20MHz channel number, with the
 * implied band of 2.4GHz if channel number is 14 or less, and 5GHz otherwise.
 *
 * To allow for backward compatibility with scripts, the old form for 40MHz channels
 * will be used to print out and accepted for input:
 *
 * <channel><sideband>
 *
 * <channel>primary channel of 40MHz, channel <= 14 is 2GHz, otherwise 5GHz
 *
 * <sideband>"U" for upper, "L" for lower (or lower case "u" "l")
 **************************************************************************/

/* Bandwidth string array */
static const char *bw_str[] = {
    "5",      /* 5MHz */
    "10",     /* 10MHz */
    "20",     /* 20MHz */
    "40",     /* 40MHz */
    "80",     /* 80MHz */
    "160",    /* 160MHz */
    "80+80",  /* 80+80MHz */
    "320"     /* 320MHz */
};

/* Sideband mapper tables */
static const char *sb_mapper_40MHZ[] = { "lower", "upper" };
enum
{
    SB_MAPPER_40MHZ_SIZE = sizeof(sb_mapper_40MHZ) / sizeof(sb_mapper_40MHZ[0])
};

static const char *sb_mapper_80MHZ[] = { "ll", "lu", "ul", "uu" };
enum
{
    SB_MAPPER_80MHZ_SIZE = sizeof(sb_mapper_80MHZ) / sizeof(sb_mapper_80MHZ[0])
};

static const char *sb_mapper_160MHZ[] = {
    "lll", "llu", "lul", "luu", "ull", "ulu", "uul", "uuu"
};
enum
{
    SB_MAPPER_160MHZ_SIZE = sizeof(sb_mapper_160MHZ) / sizeof(sb_mapper_160MHZ[0])
};

static const char *sb_mapper_320MHZ[] = {
    "lllll", "llllu", "lllul", "llluu", "llull", "llulu", "lluul", "lluuu",
    "lulll", "lullu", "lulul", "luluu", "luull", "luulu", "luuul", "luuuu"
};
enum
{
    SB_MAPPER_320MHZ_SIZE = sizeof(sb_mapper_320MHZ) / sizeof(sb_mapper_320MHZ[0])
};

/* 5GHz center channel tables */
static const unsigned int wf_5g_40m_chans[] = {38, 46, 54, 62, 102, 110, 118, 126, 134, 142, 151, 159, 167, 175};
enum
{
    WF_NUM_5G_40M_CHANS = sizeof(wf_5g_40m_chans) / sizeof(unsigned int)
};

static const unsigned int wf_5g_80m_chans[] = {42, 58, 106, 122, 138, 155, 171};
enum
{
    WF_NUM_5G_80M_CHANS = sizeof(wf_5g_80m_chans) / sizeof(unsigned int)
};

static const unsigned int wf_5g_160m_chans[] = {50, 114, 163};
enum
{
    WF_NUM_5G_160M_CHANS = sizeof(wf_5g_160m_chans) / sizeof(unsigned int)
};

static const unsigned int wf_6g_320_chans[] = {31, 63, 95, 127, 159, 191};
enum
{
    WF_NUM_6G_320M_CHANS = sizeof(wf_6g_320_chans) / sizeof(unsigned int)
};


/**
 * @brief Calculate lowest 20MHz sub-channel
 *
 * @param center_ch Center channel of the wide channel
 * @param bw_mhz    Bandwidth in MHz
 * @return Lowest 20MHz sub-channel number
 *
 * Example: For 80MHz channel 42, low edge is 42 - 6 = 36.
 */
static unsigned int channel_low_edge(unsigned int center_ch, unsigned int bw_mhz)
{
    unsigned int offset_to_edge;
    /* Logic to calculate the channel offset from the center of the wide channel to the
     * center of the lowest 20MHz sub-channel.
     * 1. (bw_mhz / 2): Distance from center to physical edge of wide channel.
     * 2. (20 / 2) = 10: Distance from center of 20MHz sub-channel to its edge.
     * 3. Difference = (bw_mhz/2) - 10 = (bw_mhz - 20) / 2.
     * 4. Convert MHz to channel units (5MHz per channel): / 5.
     *
     * Example (80MHz): ((80 - 20) / 2) / 5 = 30 / 5 = 6 channels.
     */
    offset_to_edge = (unsigned int)(((bw_mhz - 20) / 2) / 5);
    return (center_ch - offset_to_edge);
}

/**
 * @brief Calculate sideband index from center and control channel
 *
 * Determines which 20MHz sub-channel (sideband) the control channel corresponds to.
 *
 * @param center_ch Center channel of the wide channel
 * @param ctrl_ch   Control channel number
 * @param bw_mhz    Bandwidth in MHz
 * @return Sideband index (0-based), or -1 if invalid
 *
 * Example: For 80MHz center 42, if control is 36, returns 0 ("ll").
 *          If control is 40, returns 1 ("lu").
 */
static int channel_to_sb(unsigned int center_ch, unsigned int ctrl_ch, unsigned int bw_mhz)
{
    unsigned int lowest = channel_low_edge(center_ch, bw_mhz);
    unsigned int sb;

    /* Control channel must be >= lowest channel */
    if (ctrl_ch < lowest)
    {
        return -1;
    }

    if ((ctrl_ch - lowest) % 4)
    {
        /* Bad control channel - not multiple of 4 gaps (20MHz) from lowest */
        return -1;
    }

    sb = ((ctrl_ch - lowest) / 4);

    /* sb must be an index to a 20MHz channel in range */
    if (sb >= (bw_mhz / 20))
    {
        /* ctrl_ch must have been too high for the center_ch */
        return -1;
    }

    return (int)sb;
}


/**
 * @brief Find 5GHz center channel for given control channel and bandwidth
 *
 * Iterates through valid 5GHz center channels to find one that contains the
 * given control channel.
 *
 * @param ctrl_ch Control channel
 * @param bw_mhz  Bandwidth in MHz
 * @param sb_out  Output: sideband index (optional)
 * @return Center channel, or 0 if not found
 *
 * Example: ctrl_ch=36, bw=80 -> returns 42 (sb_out=0).
 */
static unsigned int find_5g_center_chan(unsigned int ctrl_ch, unsigned int bw_mhz, int *sb_out)
{
    const unsigned int *center_ch_table = NULL;
    unsigned int num_ch = 0;
    unsigned int i;
    int sb;

    switch (bw_mhz)
    {
        case 40:
            center_ch_table = wf_5g_40m_chans;
            num_ch = WF_NUM_5G_40M_CHANS;
            break;
        case 80:
            center_ch_table = wf_5g_80m_chans;
            num_ch = WF_NUM_5G_80M_CHANS;
            break;
        case 160:
            center_ch_table = wf_5g_160m_chans;
            num_ch = WF_NUM_5G_160M_CHANS;
            break;
        default:
            return 0;
    }

    for (i = 0; i < num_ch; i++)
    {
        sb = channel_to_sb(center_ch_table[i], ctrl_ch, bw_mhz);
        if (sb >= 0)
        {
            if (sb_out)
                *sb_out = sb;
            return center_ch_table[i];
        }
    }

    return 0;
}

/**
 * @brief Find 6GHz center channel for given control channel and bandwidth
 *
 * Iterates through valid 6GHz center channels to find one that contains the
 * given control channel.
 *
 * @param ctrl_ch Control channel
 * @param bw_mhz  Bandwidth in MHz
 * @param sb_out  Output: sideband index (optional)
 * @return Center channel, or 0 if not found
 *
 * Example: ctrl_ch=1, bw=320 -> returns 31 (sb_out=0).
 */
static unsigned int find_6g_center_chan(unsigned int ctrl_ch, unsigned int bw_mhz, int *sb_out)
{
    unsigned int min_ch;
    unsigned int ch_interval;
    unsigned int center_ch;
    int sb;

    switch (bw_mhz)
    {
        case 40:
            min_ch = NVXLATE_CH_MIN_6G_40M;
            ch_interval = NVXLATE_CH_40MHZ_APART;
            break;
        case 80:
            min_ch = NVXLATE_CH_MIN_6G_80M;
            ch_interval = NVXLATE_CH_80MHZ_APART;
            break;
        case 160:
            min_ch = NVXLATE_CH_MIN_6G_160M;
            ch_interval = NVXLATE_CH_160MHZ_APART;
            break;
        case 320:
            min_ch = NVXLATE_CH_MIN_6G_320M;
            ch_interval = NVXLATE_CH_320MHZ_APART;
            break;
        default:
            return 0;
    }

    center_ch = min_ch;
    while (center_ch < NVXLATE_CH_MAX_6G)
    {
        sb = channel_to_sb(center_ch, ctrl_ch, bw_mhz);
        if (sb >= 0)
        {
            if (sb_out)
                *sb_out = sb;
            return center_ch;
        }
        center_ch += ch_interval;
    }

    return 0;
}

/**
 * @brief Get sideband string from index and bandwidth
 *
 * @param sb_index Sideband index (0-based)
 * @param bw_mhz   Bandwidth in MHz
 * @return Sideband string (e.g., "lower", "ll"), or NULL if invalid
 *
 * Example: sb_index=0, bw=80 -> returns "ll".
 */
const char *nvxlate_sb_to_string(unsigned int sb_index, NvxlateBandwidth bandwidth)
{
    switch (bandwidth)
    {
        case NVXLATE_BW_40:
            if (sb_index < SB_MAPPER_40MHZ_SIZE)
                return sb_mapper_40MHZ[sb_index];
            break;

        case NVXLATE_BW_80:
            if (sb_index < SB_MAPPER_80MHZ_SIZE)
                return sb_mapper_80MHZ[sb_index];
            break;

        case NVXLATE_BW_160:
        case NVXLATE_BW_8080:
            if (sb_index < SB_MAPPER_160MHZ_SIZE)
                return sb_mapper_160MHZ[sb_index];
            break;

        case NVXLATE_BW_320:
            if (sb_index < SB_MAPPER_320MHZ_SIZE)
                return sb_mapper_320MHZ[sb_index];
            break;

        default:
            break;
    }
    return NULL;
}

/**
 * @brief Get sideband index from string and bandwidth
 *
 * @param nval   Sideband string (e.g., "lower", "ll")
 * @param bw_mhz Bandwidth in MHz
 * @return Sideband index (0-based), or -1 if not found
 *
 * Example: nval="ll", bw=80 -> returns 0.
 */
int nvxlate_string_to_sb(const char *nval, NvxlateBandwidth bandwidth)
{
    const char **table = NULL;
    unsigned int table_size = 0;
    unsigned int i;

    if (!nval || nval[0] == '\0')
        return 0;

    switch (bandwidth)
    {
        case NVXLATE_BW_40:
            table = sb_mapper_40MHZ;
            table_size = SB_MAPPER_40MHZ_SIZE;
            break;
        case NVXLATE_BW_80:
            table = sb_mapper_80MHZ;
            table_size = SB_MAPPER_80MHZ_SIZE;
            break;
        case NVXLATE_BW_160:
        case NVXLATE_BW_8080:
            table = sb_mapper_160MHZ;
            table_size = SB_MAPPER_160MHZ_SIZE;
            break;
        case NVXLATE_BW_320:
            table = sb_mapper_320MHZ;
            table_size = SB_MAPPER_320MHZ_SIZE;
            break;
        default:
            return -1;
    }

    for (i = 0; i < table_size; i++)
    {
        if (strcmp(table[i], nval) == 0)
            return (int)i;
    }

    return -1;
}

/**
 * @brief Convert bandwidth MHz to enum
 *
 * @param bw_mhz Bandwidth in MHz
 * @return Bandwidth enum
 *
 * Example: 80 -> NVXLATE_BW_80.
 */
NvxlateBandwidth nvxlate_mhz_to_bw(unsigned int bw_mhz)
{
    switch (bw_mhz)
    {
        case 5:   return NVXLATE_BW_5;
        case 10:  return NVXLATE_BW_10;
        case 20:  return NVXLATE_BW_20;
        case 40:  return NVXLATE_BW_40;
        case 80:  return NVXLATE_BW_80;
        case 160: return NVXLATE_BW_160;
        case 320: return NVXLATE_BW_320;
        default:  return NVXLATE_BW_20;
    }
}

/**
 * @brief Convert bandwidth enum to MHz
 *
 * @param bw Bandwidth enum
 * @return Bandwidth in MHz
 *
 * Example: NVXLATE_BW_80 -> 80.
 */
unsigned int nvxlate_bw_to_mhz(NvxlateBandwidth bw)
{
    switch (bw)
    {
        case NVXLATE_BW_5:    return 5;
        case NVXLATE_BW_10:   return 10;
        case NVXLATE_BW_20:   return 20;
        case NVXLATE_BW_40:   return 40;
        case NVXLATE_BW_80:   return 80;
        case NVXLATE_BW_160:  return 160;
        case NVXLATE_BW_8080: return 160;
        case NVXLATE_BW_320:  return 320;
        default:             return 20;
    }
}

/**
 * @brief Get bandwidth string from MHz
 *
 * @param bw_mhz Bandwidth in MHz
 * @return Bandwidth string
 *
 * Example: 80 -> "80".
 */
const char *nvxlate_bw_to_string(NvxlateBandwidth bw)
{
    switch (bw)
    {
        case NVXLATE_BW_5:    return bw_str[0];
        case NVXLATE_BW_10:   return bw_str[1];
        case NVXLATE_BW_20:   return bw_str[2];
        case NVXLATE_BW_40:   return bw_str[3];
        case NVXLATE_BW_80:   return bw_str[4];
        case NVXLATE_BW_160:  return bw_str[5];
        case NVXLATE_BW_8080: return bw_str[6];
        case NVXLATE_BW_320:  return bw_str[7];
        default:              return bw_str[2];
    }
}

/**
 * @brief Get default maximum bandwidth for a given band
 *
 * @param band Band enum
 * @return Default maximum bandwidth enum
 */
NvxlateBandwidth nvxlate_get_default_bw(NvxlateBand band)
{
    switch (band)
    {
        case NVXLATE_BAND_2G: return NVXLATE_BW_40;
        case NVXLATE_BAND_5G: return NVXLATE_BW_160;
        case NVXLATE_BAND_6G: return NVXLATE_BW_320;
        default:              return NVXLATE_BW_20;
    }
}

/**
 * @brief Set chanspec's center channel from control channel
 * @param chanspec Chanspec structure
 * @param ctrl_ch Control (primary) channel number
 */
void nvxlate_chanspec_set_ctrl_channel(NvxlateChanspec *chanspec, unsigned int ctrl_ch)
{
    unsigned int center_ch = ctrl_ch;

    switch (chanspec->bandwidth) {
        case NVXLATE_BW_320:
            /* Calculate the lowest channel number */
            center_ch -= chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            /* Then use bw to calculate the center channel */
            center_ch = center_ch + NVXLATE_CH_160MHZ_APART - NVXLATE_CH_10MHZ_APART;
            break;

        case NVXLATE_BW_160:
            /* Calculate the lowest channel number */
            center_ch -= chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            /* Then use bw to calculate the center channel */
            center_ch = center_ch + NVXLATE_CH_80MHZ_APART - NVXLATE_CH_10MHZ_APART;
            break;

        case NVXLATE_BW_80:
            /* Adjust the lowest channel from center channel */
            center_ch -= chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            /* Then use bw to calculate the center channel */
            center_ch = center_ch + NVXLATE_CH_40MHZ_APART - NVXLATE_CH_10MHZ_APART;
            break;

        case NVXLATE_BW_40:
            /* Adjust the lowest channel from center channel */
            center_ch -= chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            /* Then use bw to calculate the center channel */
            center_ch = center_ch + NVXLATE_CH_20MHZ_APART - NVXLATE_CH_10MHZ_APART;
            break;

        default:
            /* 20MHz and others: control channel is center channel */
            break;
    }

    chanspec->channel = center_ch;
}

/**
 * @brief Get control channel from chanspec's center channel
 * @param chanspec Chanspec structure
 * @return Control (primary) channel number
 */
unsigned int nvxlate_chanspec_get_ctrl_channel(const NvxlateChanspec *chanspec)
{
    unsigned int ctrl_ch = chanspec->channel;

    switch (chanspec->bandwidth) {
        case NVXLATE_BW_320:
            /* Reverse: control_channel -= ctlsb_index * CH_20MHZ_APART; control_channel += CH_160MHZ_APART - CH_10MHZ_APART; */
            ctrl_ch -= NVXLATE_CH_160MHZ_APART - NVXLATE_CH_10MHZ_APART;
            ctrl_ch += chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            break;
        case NVXLATE_BW_160:
            ctrl_ch -= NVXLATE_CH_80MHZ_APART - NVXLATE_CH_10MHZ_APART;
            ctrl_ch += chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            break;
        case NVXLATE_BW_80:
            ctrl_ch -= NVXLATE_CH_40MHZ_APART - NVXLATE_CH_10MHZ_APART;
            ctrl_ch += chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            break;
        case NVXLATE_BW_40:
            ctrl_ch -= NVXLATE_CH_20MHZ_APART - NVXLATE_CH_10MHZ_APART;
            ctrl_ch += chanspec->ctlsb_index * NVXLATE_CH_20MHZ_APART;
            break;
        default:
            /* 20MHz: control channel is center channel */
            break;
    }

    return ctrl_ch;
}

/**
 * @brief Infer band from channel number
 *
 * @param channel Channel number
 * @return Band enum, or -1 if ambiguous
 *
 * Example: 36 -> NVXLATE_BAND_5G.
 */
int nvxlate_infer_band(unsigned int channel)
{
    if (channel >= NVXLATE_CH_MIN_2G && channel <= NVXLATE_CH_MAX_2G)
    {
        return NVXLATE_BAND_2G;
    }
    else if (channel >= NVXLATE_CH_MIN_5G)
    {
        return NVXLATE_BAND_5G;
    }
    return -1;  /* Ambiguous */
}

/**
 * @brief Convert band enum to string
 *
 * @param band Band enum
 * @return Band string ("2g", "5g", "6g")
 *
 * Example: NVXLATE_BAND_5G -> "5g".
 */
const char *nvxlate_band_to_string(NvxlateBand band)
{
    switch (band)
    {
        case NVXLATE_BAND_2G: return "2g";
        case NVXLATE_BAND_5G: return "5g";
        case NVXLATE_BAND_6G: return "6g";
        default: return NULL;
    }
}

/**
 * @brief Convert band string to enum
 *
 * @param band_str Band string
 * @return Band enum
 *
 * Example: "5g" -> NVXLATE_BAND_5G.
 */
NvxlateBand nvxlate_string_to_band(const char *band_str)
{
    if (!band_str || band_str[0] == '\0')
    {
        return NVXLATE_BAND_5G;  /* Default */
    }

    /* Case-insensitive substring search for band identification */
    if (strcasestr(band_str, "2.4g") != NULL || strcasestr(band_str, "2g") != NULL)
    {
        return NVXLATE_BAND_2G;
    }
    if (strcasestr(band_str, "5g") != NULL)
    {
        return NVXLATE_BAND_5G;
    }
    if (strcasestr(band_str, "6g") != NULL)
    {
        return NVXLATE_BAND_6G;
    }

    return NVXLATE_BAND_5G;  /* Default */
}

/**
 * @brief Get band prefix string for chanspec output
 *
 * @param band    Band enum
 * @param channel Channel number
 * @return Band prefix string
 *
 * Example: NVXLATE_BAND_6G, 1 -> "6g".
 */
static const char *get_band_prefix(NvxlateBand band, unsigned int channel)
{
    /* 6GHz: Always include "6g" prefix */
    if (band == NVXLATE_BAND_6G)
    {
        return "6g";
    }

    /* Check for ambiguous cases where band prefix is needed */
    if (band == NVXLATE_BAND_2G)
    {
        /* 2.4GHz: Include prefix only if channel > 14 (ambiguous) */
        if (channel > NVXLATE_CH_MAX_2G)
        {
            return "2g";
        }
        return "";
    }
    else if (band == NVXLATE_BAND_5G)
    {
        /* 5GHz: Include prefix only if channel <= 14 (ambiguous) */
        if (channel <= NVXLATE_CH_MAX_2G)
        {
            return "5g";
        }
        return "";
    }

    return "";
}

static int channel_80mhz_to_index(unsigned int ch)
{
    unsigned int i;
    for (i = 0; i < WF_NUM_5G_80M_CHANS; i++)
    {
        if (ch == wf_5g_80m_chans[i])
            return i;
    }
    return -1;
}
/*=============================================================================
 * Chanspec Parsing
 *============================================================================*/

typedef enum {
    STATE_START,
    STATE_BAND,
    STATE_CHANNEL,
    STATE_BANDWIDTH,
    STATE_DONE
} ParseState;

static int read_uint(const char **p, unsigned int *num)
{
    unsigned long val;
    char *endp = NULL;

    if (!p || !*p)
    {
        return -1;
    }

    val = strtoul(*p, &endp, 10);
    if (endp == *p)
    {
        return -1;
    }

    *p = endp;
    *num = (unsigned int) val;
    return 0;
}

static int read_char(const char **p, char *c)
{
    if (!p || !*p || !**p)
    {
        return -1;
    }
    *c = **p;
    (*p)++;
    return 0;
}

static char peek_next(const char *p)
{
    if (p && *p)
    {
        return *p;
    }
    return '\0';
}

static const char *consume_char(const char *p)
{
    if (p && *p)
    {
        return p + 1;
    }
    return NULL;
}

static const char *consume_string(const char *p, const char *str)
{
    size_t len = strlen(str);
    if (strncmp(p, str, len) == 0)
    {
        return p + len;
    }
    return NULL;
}

/**
 * @brief Parse chanspec string into structure
 *
 * @param str      Chanspec string
 * @param chanspec Output structure
 * @return NVXLATE_OK on success
 *
 * Examples:
 * - "36" -> 20MHz, Primary Ch 36 (2.4G if <=14, else 5G)
 * - "6l" -> 40MHz, 2.4GHz Primary Ch 6, Lower sideband
 * - "36/80" -> 80MHz, 5GHz Primary Ch 36
 * - "6g1/320-1" -> 6GHz 320MHz, Primary Ch 1, Scheme 1
 *
 */
NvxlateRet nvxlate_chanspec_parse(const char *str, NvxlateChanspec *chanspec)
{
    unsigned int chspec_ch = 0, chspec_chan1_index = 0, chspec_chan2_index = 0, chspec_sb = 0;
    NvxlateBand chspec_band = NVXLATE_BAND_5G;
    NvxlateBandwidth chspec_bw = NVXLATE_BW_20;
    unsigned int num, bw = 20, ctrl_ch = 0, bandscheme = 0;
    unsigned int ch1 = 0, ch2 = 0;
    char c, sb_ul = '\0';
    ParseState state;
    const char *a = str;
    int band_set = 0;

    if (!str || !chanspec)
    {
        return NVXLATE_INVALID_PARAM;
    }

    memset(chanspec, 0, sizeof(NvxlateChanspec));

    /* Handle auto channel */
    if (strcmp(str, "0") == 0)
    {
        chanspec->channel = 0;
        chanspec->bandwidth = NVXLATE_BW_20;
        return NVXLATE_OK;
    }

    state = STATE_START;

    while (state != STATE_DONE)
    {
        switch (state)
        {
            case STATE_START:
                /* parse channel num or band */
                if (read_uint(&a, &num) == -1)
                {
                    bcmuLog_error("Failed to parse chanspec '%s': missing channel or band number", str);
                    return NVXLATE_PARSE_ERROR;
                }

                if ('g' == peek_next(a))
                {
                    state = STATE_BAND;
                }
                else
                {
                    state = STATE_CHANNEL;
                }
                break;

            case STATE_BAND:
                /*Consume 'g' */
                a = consume_char(a);
                /* band must be "2", "5" or "6" */
                switch (num) {
                case 2:
                    chspec_band = NVXLATE_BAND_2G;
                    break;
                case 5:
                    chspec_band = NVXLATE_BAND_5G;
                    break;
                case 6:
                    chspec_band = NVXLATE_BAND_6G;
                    break;
                default:
                    bcmuLog_error("Failed to parse chanspec '%s': invalid band %u", str, num);
                    return NVXLATE_PARSE_ERROR;
                }
                band_set = 1;

                if (read_uint(&a, &num) == -1)
                {
                    bcmuLog_error("Failed to parse chanspec '%s': missing channel number after band", str);
                    return NVXLATE_PARSE_ERROR;
                }
                state = STATE_CHANNEL;
                break;

            case STATE_CHANNEL:
                ctrl_ch = num;
                if (!band_set)
                {
                    int inferred = nvxlate_infer_band(ctrl_ch);
                    if (inferred >= 0)
                    {
                        chspec_band = (NvxlateBand)inferred;
                    }
                    else
                    {
                        chspec_band = NVXLATE_BAND_5G; /* Default */
                    }
                }

                if (read_char(&a, &c) == -1)
                {
                    chspec_bw = NVXLATE_BW_20;
                    state = STATE_DONE;
                }
                else
                {
                    if ((c == 'u') || (c == 'l') || (c == 'U') || (c == 'L'))
                    {
                        sb_ul = tolower((unsigned char)c);
                        if (chspec_band != NVXLATE_BAND_2G)
                        {
                            bcmuLog_error("Failed to parse chanspec '%s': sideband suffix '%c' only valid for 2.4GHz", str, c);
                            return NVXLATE_PARSE_ERROR;
                        }
                        chspec_bw = NVXLATE_BW_40;
                        bw = 40;
                        state = STATE_DONE;
                    }
                    else if (c == '/')
                    {
                        if (read_uint(&a, &bw) == -1)
                        {
                            bcmuLog_error("Failed to parse chanspec '%s': missing bandwidth after '/'", str);
                            return NVXLATE_PARSE_ERROR;
                        }
                        state = STATE_BANDWIDTH;
                    }
                    else
                    {
                        bcmuLog_error("Failed to parse chanspec '%s': unexpected character '%c' after channel", str, c);
                        return NVXLATE_PARSE_ERROR;
                    }
                }
                break;

            case STATE_BANDWIDTH:
                chspec_bw = nvxlate_mhz_to_bw(bw);
                if (chspec_bw == NVXLATE_BW_20 && bw != 20)
                {
                    bcmuLog_error("Failed to parse chanspec '%s': invalid bandwidth %u", str, bw);
                    return NVXLATE_PARSE_ERROR;
                }

                c = peek_next(a);
                if (c == '\0')
                {
                    state = STATE_DONE;
                }
                else if (c == 'u' || c == 'l' || c == 'U' || c == 'L')
                {
                    a = consume_char(a);
                    sb_ul = tolower((unsigned char)c);
                    if ((chspec_band == NVXLATE_BAND_2G) && (bw == 40))
                    {
                        state = STATE_DONE;
                    }
                    else
                    {
                        bcmuLog_error("Failed to parse chanspec '%s': sideband suffix '%c' only valid for 2.4GHz 40MHz", str, c);
                        return NVXLATE_PARSE_ERROR;
                    }
                }
                else if (c == '+')
                {
                    /* 80+80 Bandwidth, so we are not done yet. */
                    const char plus80[] = "+80/";

                    chspec_bw = NVXLATE_BW_8080;
                    bw = 160; /* Treat as 160MHz for center channel calculation */

                    a = consume_string(a, plus80);
                    if (a == NULL) {
                        bcmuLog_error("Failed to parse chanspec '%s': expected '+80/' for 80+80MHz", str);
                        return NVXLATE_PARSE_ERROR;
                    }

                    /* read primary 80MHz channel */
                    if (read_uint(&a, &ch1) == -1) {
                        bcmuLog_error("Failed to parse chanspec '%s': missing primary 80MHz channel", str);
                        return NVXLATE_PARSE_ERROR;
                    }

                    /* must followed by '-' */
                    c = peek_next(a);
                    if (c != '-')
                    {
                        bcmuLog_error("Failed to parse chanspec '%s': expected '-' between 80+80MHz channels", str);
                        return NVXLATE_PARSE_ERROR;
                    }

                    a = consume_char(a);
                    /* read secondary 80MHz channel */
                    if (read_uint(&a, &ch2) == -1)
                    {
                        bcmuLog_error("Failed to parse chanspec '%s': missing secondary 80MHz channel", str);
                        return NVXLATE_PARSE_ERROR;
                    }
                    state = STATE_DONE;
                }
                else if (c == '-') // parse band schema for 6g,320MHz
                {
                   /*Consume '-' */
                   a = consume_char(a);
                   if (read_uint(&a, &bandscheme) == -1)
                   {
                        bcmuLog_error("Failed to parse chanspec '%s': missing bandscheme after '-'", str);
                        return NVXLATE_PARSE_ERROR;
                   }
                   state = STATE_DONE;
                }
                else
                {
                   bcmuLog_error("Failed to parse chanspec '%s': unexpected character '%c' after bandwidth", str, c);
                   return NVXLATE_PARSE_ERROR;
                }
                break;

            default:
                break;
        }
    }

    /* Now we have the chanspec string parsed, and have below data:
     * chspec_band, ctrl_ch, chspec_bw, sb_ul, ch1, ch2.
     * chspec_band and chspec_bw are chanspec values.
     * Need to convert ctrl_ch, sb_ul, ch1 and ch2 into
     * a center channel (or two) and sideband.
     */

    /* if a sb u/l string was given, just use that,
     * guaranteed to be bw = 40 by sting parse.
     */
    if (sb_ul != '\0')
    {
        if (sb_ul == 'l')
        {
            chspec_ch = ctrl_ch + NVXLATE_CH_10MHZ_APART;
            chspec_sb = 0; /* lower */
        }
        else if (sb_ul == 'u')
        {
            chspec_ch = ctrl_ch - NVXLATE_CH_10MHZ_APART;
            chspec_sb = 1; /* upper */
        }
    }
    /* if the bw is 20, center and sideband are trivial */
    else if (chspec_bw == NVXLATE_BW_20)
    {
        chspec_ch = ctrl_ch;
        chspec_sb = 0;
    }
    /* if the bw is 40/80/160/320, not 80+80, a single method
     * can be used to to find the center and sideband
     */
    else if (chspec_bw != NVXLATE_BW_8080)
    {
        int sb = -1;
        unsigned int center_ch = 0;

        if (chspec_band == NVXLATE_BAND_6G)
        {
            center_ch = find_6g_center_chan(ctrl_ch, bw, &sb);
        }
        else if (chspec_band == NVXLATE_BAND_5G || ctrl_ch >= NVXLATE_CH_MIN_5G)
        {
            center_ch = find_5g_center_chan(ctrl_ch, bw, &sb);
        }

        if (sb >= 0 && center_ch > 0)
        {
            chspec_ch = center_ch;
            chspec_sb = sb;
        }
        else
        {
            bcmuLog_error("Failed to parse chanspec '%s': could not find valid center channel/sideband for ctrl_ch=%u, bw=%u", str, ctrl_ch, bw);
            return NVXLATE_PARSE_ERROR;
        }
    }
    /* Otherwise, bw is 80+80. Figure out channel pair and sb */
    else
    {
        int ch1_id = 0, ch2_id = 0;
        int sb;

        chspec_ch = ctrl_ch;
        /* look up the channel ID for the specified channel numbers */
        ch1_id = channel_80mhz_to_index(ch1);
        ch2_id = channel_80mhz_to_index(ch2);

        /* validate channels */
        if (ch1_id < 0 || ch2_id < 0) {
            bcmuLog_error("Failed to parse chanspec '%s': invalid 80+80MHz channel IDs (ch1=%u, ch2=%u)", str, ch1, ch2);
            return NVXLATE_PARSE_ERROR;
        }

        /* combine 2 channel IDs in channel field of chspec */
        chspec_chan1_index = ch1_id;
        chspec_chan2_index = ch2_id;

        /* figure out primary 20 MHz sideband */

        /* is the primary channel contained in the 1st 80MHz channel? */
        sb = channel_to_sb(ch1, ctrl_ch, 80);
        if (sb < 0)
        {
            bcmuLog_error("Failed to parse chanspec '%s': primary channel %u not in first 80MHz segment %u", str, ctrl_ch, ch1);
            /* no match for primary channel 'ctrl_ch' in segment0 80MHz channel */
            return NVXLATE_PARSE_ERROR;
        }

        chspec_sb = sb;
    }

    chanspec->band = chspec_band;
    chanspec->bandwidth = chspec_bw;
    chanspec->ctlsb_index = chspec_sb;
    chanspec->channel = chspec_ch;
    chanspec->chan1_index = chspec_chan1_index;
    chanspec->chan2_index = chspec_chan2_index;
    chanspec->bandscheme = bandscheme;

    if (!nvxlate_chanspec_is_valid(chanspec))
    {
        bcmuLog_error("Failed to parse chanspec '%s': resulting chanspec is invalid", str);
        return NVXLATE_PARSE_ERROR;
    }

    return NVXLATE_OK;
}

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
NvxlateRet nvxlate_chanspec_get_8080_segments(const NvxlateChanspec *chanspec, unsigned int *seg0, unsigned int *seg1)
{
    if (!chanspec || !seg0 || !seg1)
    {
        return NVXLATE_INVALID_PARAM;
    }

    if (chanspec->bandwidth != NVXLATE_BW_8080)
    {
        return NVXLATE_INVALID_PARAM;
    }

    if (chanspec->band == NVXLATE_BAND_5G)
    {
        if (chanspec->chan1_index >= WF_NUM_5G_80M_CHANS || chanspec->chan2_index >= WF_NUM_5G_80M_CHANS)
        {
            return NVXLATE_INVALID_PARAM;
        }

        *seg0 = wf_5g_80m_chans[chanspec->chan1_index];
        *seg1 = wf_5g_80m_chans[chanspec->chan2_index];
        return NVXLATE_OK;
    }

    /* 80+80 is currently only supported/defined for 5GHz in this implementation */
    return NVXLATE_INVALID_PARAM;
}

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
NvxlateRet nvxlate_chanspec_set_8080_segments(NvxlateChanspec *chanspec, unsigned int seg0, unsigned int seg1)
{
    int idx0, idx1;

    if (!chanspec)
    {
        return NVXLATE_INVALID_PARAM;
    }

    if (chanspec->bandwidth != NVXLATE_BW_8080)
    {
        return NVXLATE_INVALID_PARAM;
    }

    if (chanspec->band == NVXLATE_BAND_5G)
    {
        idx0 = channel_80mhz_to_index(seg0);
        idx1 = channel_80mhz_to_index(seg1);

        if (idx0 < 0 || idx1 < 0)
        {
            return NVXLATE_INVALID_PARAM;
        }

        chanspec->chan1_index = (unsigned int)idx0;
        chanspec->chan2_index = (unsigned int)idx1;
        return NVXLATE_OK;
    }

    return NVXLATE_INVALID_PARAM;
}

/**
 * @brief Convert chanspec structure to string
 *
 * Uses control channel (not center channel) for consistent WiFi representation.
 * Provides complete information for all bandwidth cases including 80+80.
 * Validates input chanspec and dumps debug info for invalid chanspecs.
 *
 * @param chanspec Input structure
 * @param buf      Output buffer
 * @param size     Buffer size
 * @return NVXLATE_OK on success, NVXLATE_INVALID_PARAM if chanspec is invalid
 *
 * Examples:
 * - 20MHz, Control Ch 36 -> "36"
 * - 80MHz, Control Ch 36 -> "36/80"
 * - 80+80MHz, Control Ch 36, Seg 42+155 -> "36/80+80/42-155"
 * - 6GHz, 320MHz, Control Ch 31, Scheme 1 -> "6g31/320-1"

 */

NvxlateRet nvxlate_chanspec_to_string(const NvxlateChanspec *chanspec,
                                       char *buf,
                                       size_t size)
{
    const char *band_prefix;
    const char *bw_string;
    unsigned int ctl_chan;
    int written;

    if (!chanspec || !buf || size == 0)
    {
        return NVXLATE_INVALID_PARAM;
    }

    /* Validate chanspec structure */
    if (!nvxlate_chanspec_is_valid(chanspec))
    {
        nvxlate_chanspec_dump(chanspec, "ERROR: Invalid chanspec - ");
        return NVXLATE_INVALID_PARAM;
    }

    /* Handle auto channel */
    if (chanspec->channel == 0)
    {
        snprintf(buf, size, "0");
        return NVXLATE_OK;
    }

    band_prefix = get_band_prefix(chanspec->band, chanspec->channel);
    /* Get control channel for string representation */
    ctl_chan = nvxlate_chanspec_get_ctrl_channel(chanspec);

    /* Format based on bandwidth and band */
    if (chanspec->bandwidth == NVXLATE_BW_20 || chanspec->bandwidth == NVXLATE_BW_AUTO)
    {
        /* 20MHz: "band + control_channel" format */
        written = snprintf(buf, size, "%s%u", band_prefix, ctl_chan);
    }
    else if (chanspec->bandwidth == NVXLATE_BW_8080)
    {
        /* 80+80: "control/80+80/seg1-seg2" format */
        unsigned int chan1 = (chanspec->chan1_index < WF_NUM_5G_80M_CHANS) ?
                             wf_5g_80m_chans[chanspec->chan1_index] : 0;
        unsigned int chan2 = (chanspec->chan2_index < WF_NUM_5G_80M_CHANS) ?
                             wf_5g_80m_chans[chanspec->chan2_index] : 0;

        written = snprintf(buf, size, "%s%u/80+80/%u-%u", band_prefix, ctl_chan, chan1, chan2);
    }
    else
    {
        bw_string = nvxlate_bw_to_string(chanspec->bandwidth);
        if (chanspec->bandwidth == NVXLATE_BW_40 && chanspec->band == NVXLATE_BAND_2G)
        {
            /* 40MHz (2.4GHz only): "band + control_channel + sideband" format - per spec */
            char sb_char = (chanspec->ctlsb_index == 0) ? 'l' : 'u';
            written = snprintf(buf, size, "%s%u%c", band_prefix, ctl_chan, sb_char);
        }
        else if (chanspec->band == NVXLATE_BAND_6G && chanspec->bandscheme > 0)
        {
            /* 6GHz with band scheme: "6g + control_channel + / + bandwidth + - + scheme" */
            written = snprintf(buf, size, "%s%u/%s-%u",
                           band_prefix, ctl_chan, bw_string, chanspec->bandscheme);
        }
        else
        {
            /* Other bandwidths: "band + control_channel + / + bandwidth" format */
            written = snprintf(buf, size, "%s%u/%s", band_prefix, ctl_chan, bw_string);
        }
    }

    if (written < 0 || (size_t)written >= size)
    {
        return NVXLATE_BUFFER_TOO_SMALL;
    }

    return NVXLATE_OK;
}

/**
 * @brief Validate chanspec structure
 *
 * @param chanspec Structure to validate
 * @return true if valid, false otherwise
 */
bool nvxlate_chanspec_is_valid(const NvxlateChanspec *chanspec)
{
    if (!chanspec)
        return false;

    /* Check channel is non-zero (unless auto) */
    if (chanspec->channel == 0)
        return true;  /* Auto is valid */

    /* Check band-specific channel ranges */
    switch (chanspec->band)
    {
        case NVXLATE_BAND_2G:
            if (chanspec->channel < NVXLATE_CH_MIN_2G ||
                chanspec->channel > NVXLATE_CH_MAX_2G)
                return false;
            break;
        case NVXLATE_BAND_5G:
            if (chanspec->channel < NVXLATE_CH_MIN_5G)
                return false;
            break;
        case NVXLATE_BAND_6G:
            if (chanspec->channel < NVXLATE_CH_MIN_6G ||
                chanspec->channel > NVXLATE_CH_MAX_6G)
                return false;
            break;
        default:
            return false;
    }

    /* Check sideband index is within range for bandwidth */
    unsigned int bw_mhz = nvxlate_bw_to_mhz(chanspec->bandwidth);
    unsigned int max_sb = bw_mhz / 20;
    if (chanspec->ctlsb_index >= max_sb)
        return false;

    return true;
}

void nvxlate_chanspec_dump(const NvxlateChanspec *chanspec, const char *prefix)
{
    const char *pfx = prefix ? prefix : "";
    const char *band_str;
    const char *bw_str;
    const char *sb_str;
    unsigned int bw_mhz;
    unsigned int ctrl_chan;

    if (!chanspec) {
        printf("%sNvxlateChanspec: <NULL>\n", pfx);
        return;
    }

    /* Get string representations */
    band_str = nvxlate_band_to_string(chanspec->band);
    bw_str = nvxlate_bw_to_string(chanspec->bandwidth);
    bw_mhz = nvxlate_bw_to_mhz(chanspec->bandwidth);
    sb_str = nvxlate_sb_to_string(chanspec->ctlsb_index, chanspec->bandwidth);
    ctrl_chan = nvxlate_chanspec_get_ctrl_channel(chanspec);

    printf("%sNvxlateChanspec dump:\n", pfx);
    printf("%s  band:         %s (%d)\n", pfx, band_str ? band_str : "unknown", (int)chanspec->band);
    printf("%s  bandwidth:    %s (%u MHz, enum=%d)\n", pfx, bw_str ? bw_str : "unknown", bw_mhz, (int)chanspec->bandwidth);
    printf("%s  center_ch:    %u\n", pfx, chanspec->channel);
    printf("%s  control_ch:   %u\n", pfx, ctrl_chan);
    printf("%s  ctlsb_index:  %u (%s)\n", pfx, chanspec->ctlsb_index, sb_str ? sb_str : "none");

    /* Additional fields for specific cases */
    if (chanspec->bandwidth == NVXLATE_BW_8080) {
        printf("%s  80+80 seg1:   %u\n", pfx, chanspec->chan1_index);
        printf("%s  80+80 seg2:   %u\n", pfx, chanspec->chan2_index);
    }

    if (chanspec->bandwidth == NVXLATE_BW_320 && chanspec->band == NVXLATE_BAND_6G) {
        printf("%s  6G bandscheme: %u\n", pfx, chanspec->bandscheme);
    }

    /* Validation status */
    if (nvxlate_chanspec_is_valid(chanspec)) {
        printf("%s  status:       VALID\n", pfx);
    } else {
        printf("%s  status:       INVALID\n", pfx);
    }
}
