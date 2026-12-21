/***********************************************************************
<:copyright-BRCM:2020:proprietary:voice

   Copyright (c) 2020 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
************************************************************************/
#include <stdio.h>
#include <string.h>
#include <bcm_zbus_intf.h>
#include "uci.h"
#include "bcm_ulog.h"
#include "cms.h"
#include "cms_mem.h"
#include "cms_log.h"
#include "cms_strconv.h"
#include "ucimdm.h"
#include "uci_intf.h"


extern struct voice_info *g_metadata;

/* check the string, if string is NULL or contains only white space,
 * '\n', '\r', '\t' characters, it returns NULL, otherwise return the
 * pointer to the first non-white-space character(strip leading spaces)
 */
static char *is_empty_string( const char *vin )
{
    int i, len;

    bcmuLog_debug( "Enter ===>>" );
    if( vin == NULL )
        return NULL;

    len = strlen( vin );
    if( len <= 0 )
        return NULL;

    for( i = 0; i < len; i++ )
    {
        if( !isspace(vin[i]) )
        {
            return (char *)&(vin[i]);
        }
    }

    return NULL;
}

/*
 * function: uci_ipfamily_cvt
 *
 * convert uci option voice.@global[0].ipfamily value into mdm
 * parameter VoiceService.{i}.X_BROADCOM_COM_IpAddressFamily
 *
 * return: -1 failed
 *          0 success
 */
int uci_ipfamily_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( !strcasecmp( vin, "ipv4") )
    {
        sprintf(vout, "IPv4");
    }
    else if(! strcasecmp( vin, "ipv6"))
    {
        sprintf( vout, "IPv6");
    }
    else
    {
        sprintf( vout, "%s", vin );
    }

    return 0;
}

/*
 * function: mdm_ipfamily_cvt
 *
 * convert mdm parameter VoiceService.{i}.X_BROADCOM_COM_IpAddressFamily
 * into uci option voice.@global[0].ipfamily value
 *
 * return: -1 failed
 *          0 success
 */
int mdm_ipfamily_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( !strcasecmp( vin, "IPv4") )
    {
        sprintf(vout, "ipv4");
    }
    else if(! strcasecmp( vin, "IPv6"))
    {
        sprintf( vout, "ipv6");
    }
    else
    {
        sprintf( vout, "%s", vin );
    }

    return 0;
}

/*
 * function: uci_generic_string_cvt
 *
 * strip out string that contains only whitespace, mdm parameter
 * accept NULL string but not whitespace only string.
 *
 * return: -1 failed
 *          0 success
 */
int uci_generic_string_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( is_empty_string( vin ) != NULL )
    {
        sprintf(vout, "%s", vin);
    }

    /*strip out the empty white space string */

    return 0;
}

/*
 * function: uci_dtmf_relay_cvt
 *
 * convert uci option voice.@service[0].dtmf_relay value into mdm
 * parameter CodecProfile.{i}.DTMFMethod value
 *
 * return: -1 failed
 *          0 success
 */
int uci_dtmf_relay_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( is_empty_string( vin ) == NULL )
    {
        sprintf(vout, "InBand");
    }
    else if( !strcasecmp(vin, "rfc4733"))
    {
        sprintf(vout, "RFC4733");
    }
    else if( !strcasecmp(vin, "sipinfo"))
    {
        sprintf(vout, "SIPInfo");
    }
    else
    {
        sprintf(vout, "InBand");
    }

    return 0;
}

/*
 * function: mdm_dtmf_relay_cvt
 *
 * convert mdm parameter CodecProfile.{i}.DTMFMethod value into uci
 * option voice.@service[0].dtmf_relay value
 *
 * return: -1 failed
 *          0 success
 */
int mdm_dtmf_relay_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( !strcasecmp(vin, "RFC4733"))
    {
        sprintf(vout, "rfc4733");
    }
    else if( !strcasecmp(vin, "SIPInfo"))
    {
        sprintf(vout, "sipinfo");
    }
    else
    {
        sprintf(vout, "inband");
    }

    return 0;
}

/*
 * function: uci_generic_status_cvt
 *
 * convert uci option boolean value into mdm boolean value
 *
 * convert string "enable" "yes" "on" "true" into '1'
 * convert string "disable" "no" "off" "false" into '0'
 *
 * return: -1 failed
 *          0 success
 */
int uci_generic_status_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if( vin == NULL || vout == NULL )
        return -1;

    if(!strcasecmp( vin, "enable") || 
       !strcasecmp( vin, "yes") || 
       !strcasecmp( vin, "on") || 
       !strcasecmp( vin, "true"))
    {
        sprintf(vout, "1");
    }
    else if(!strcasecmp( vin, "disable") ||
            !strcasecmp( vin, "no") ||
            !strcasecmp( vin, "off") ||
            !strcasecmp( vin, "false"))
    {
        sprintf(vout, "0");
    }
    return 0;
}

/*
 * function: mdm_active_status_cvt
 *
 * convert mdm parameter SIP.Client.{i}.Enable into
 * uci option voice.@service[0].active_status
 *
 * convert string '1' or '0' into 'enable', 'disable'
 *
 * return: -1 failed
 *          0 success
 */
int mdm_active_status_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if(!strcasecmp( vin, "1"))
    {
        sprintf(vout, "enable");
    }
    else
    {
        sprintf(vout, "disable");
    }
    return 0;
}


/*
 * function: mdm_vad_cvt
 *
 * convert mdm parameter CodecProfile.{i}.SileneceSuppression into
 * uci option voice.@service[0].vad
 *
 * convert string '1' or '0' into 'on', 'off'
 *
 * return: -1 failed
 *          0 success
 */
int mdm_vad_cvt( int idx, const char *vin, char *vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if(!strcasecmp( vin, "1"))
    {
        sprintf(vout, "on");
    }
    else
    {
        sprintf(vout, "off");
    }
    return 0;
}


/* function: uci_codeclist_cvt
 *
 * convert uci option voice.@service[0].codec='g711a' 'g711u' 'g729' 
 * into list of mdm CodecProfile.{i}, each codec profile points to
 * corresponding codec path.
 *
 * vout: list of sip codec profile path in the format of TR104v2,
 * separate by ','
 *
 * return: -1 failed
 *          0 success
 */
int uci_codeclist_cvt( int idx, const char *vin, char *vout)
{
    char *tmp = NULL;
    char *codec = NULL;
    char *p = NULL;

    if( vin == NULL || vout == NULL )
        return -1;
    if( g_metadata == NULL )
        return -1;
    if( g_metadata->codec_table == NULL )
        return -1;
    if( g_metadata->numCodec <= 0)
        return -1;
    if( strlen(vin) <= 0 )
        return -1;

    tmp = strdup(vin);
    if( tmp == NULL)
        return -1;

    bcmuLog_debug( "Enter ===>>" );

    codec = tmp; 
    p = strchr( codec, ',');
    /* the uci value string is like "g711a,g729,arm,g711u"; we
     * will need to parse it into standard TR104v2 codec pointer
     * string: for example:
     * "Device.Services.VoiceService.1.CodecProfile.7,
     * Device.Services.VoiceService.1.CodecProfile.5,
     * Device.Services.VoiceService.1.CodecProfile.9,
     * Device.Services.VoiceService.1.CodecProfile.3"
     */
    while(p != NULL)
    {
        *p = 0;
        for( int i = 0; i < g_metadata->numCodec; i++)
        {
            /* don't need check empty string of uci_codec_name, the
             * table shouldn't include codec which didn't has proper
             * code_name.
             */
            if(!strcasecmp(codec, g_metadata->codec_table[i].uci_codec_name) && 
                is_empty_string(g_metadata->codec_table[i].mdm_codecprofile_fullpath) != NULL)
            {
                /* if the uci codec didn't has corresponding mdm codec
                 * profile pointer path, ignore it.
                 *
                 * For example: mdm can have 8 avaiable codecs, but
                 * only 4 codec profile which connect to 4 codecs.
                 * In this case, only these 4 codecs allowed to be
                 * configured from uci
                 *
                 */
                strcat(vout, g_metadata->codec_table[i].mdm_codecprofile_fullpath);
            }
        }
        strcat(vout, ",");
        codec = p+1;
        p = strchr( codec, ',' );
    }

    for( int i = 0; i < g_metadata->numCodec; i++)
    {
        if(!strcasecmp(codec, g_metadata->codec_table[i].uci_codec_name) && 
            is_empty_string(g_metadata->codec_table[i].mdm_codecprofile_fullpath) != NULL)
        {
            /* if the uci codec didn't has corresponding codec profile
             * pointer path, ignore it
             */
            strcat(vout, g_metadata->codec_table[i].mdm_codecprofile_fullpath);
        }
    }

    free(tmp);
    return 0;
}

/* function: mdm_ptime_cvt
 *
 * convert mdm parameter CodecProfile.{i}.PacketizationPeriod
 * into uci option voice.@service[0].ptime value. 
 *
 * vout: the first ptime value from mdm parameter
 *
 * return: -1 failed
 *          0 success
 */
int mdm_ptime_cvt( int idx, const char *vin, char *vout)
{
    char *tmp = NULL;
    char *ptime = NULL;
    char *p = NULL;

    if( vin == NULL || vout == NULL )
        return -1;

    if(( tmp = is_empty_string( vin )) == NULL )
    {
        bcmuLog_error("mdm ptime setting is empty");
        return -1;
    }

    ptime = strdup(tmp);
    if( ptime == NULL)
        return -1;

    ptime = ptime; 
    p = strchr( ptime, ',');
    if(p != NULL)
    {
        *p = 0;
    }

    /* only take the first ptime value ignore the rest */
    strcpy( vout, ptime );

    free( ptime );

    return 0;
}

/* function: uci_codeclist_cvt
 *
 * convert uci option voice.@service[0].codec='g711a' 'g711u' 'g729' 
 * into list of mdm SIP.CodecProfile.{i}, each codec profile points to
 * corresponding codec path.
 *
 * vout: list of sip codec profile path in the form of TR104v2
 * fullpath, separate by ','
 *
 * return: -1 failed
 *          0 success
 */
int mdm_codeclist_cvt( int idx, const char *vin, char *vout)
{
    char *tmp = NULL;
    char *codec = NULL;
    char *p = NULL;

    if( vin == NULL || vout == NULL )
        return -1;
    if( g_metadata == NULL )
        return -1;
    if( g_metadata->codec_table == NULL )
        return -1;
    if( g_metadata->numCodec <= 0)
        return -1;
    if( strlen(vin) <= 0 )
        return -1;

    bcmuLog_debug("Enter==>>");
    tmp = strdup(vin);
    if( tmp == NULL)
        return -1;

    codec = tmp; 
    bcmuLog_debug("[%s]", codec);
    p = strchr( codec, ',');
    while(p != NULL)
    {
        *p = 0;

        bcmuLog_debug("lookup codec profile path [%s]", codec);
        for( int i = 0; i < g_metadata->numCodec; i++)
        {
            if(is_empty_string(g_metadata->codec_table[i].mdm_codecprofile_fullpath) == NULL)
            {
                /* ignore empty codec profile path */
                continue;
            }

            if(!strcasecmp(codec, g_metadata->codec_table[i].mdm_codecprofile_fullpath))
            {
                strcat(vout, g_metadata->codec_table[i].uci_codec_name);
            }
        }
        strcat(vout, ",");
        codec = p+1;
        p = strchr( codec, ',' );
    }

    bcmuLog_debug("lookup codec profile path [%s]", codec);
    for( int i = 0; i < g_metadata->numCodec; i++)
    {
        if(is_empty_string(g_metadata->codec_table[i].mdm_codecprofile_fullpath) == NULL)
        {
            /* ignore empty codec profile path */
            continue;
        }

        if(!strcasecmp(codec, g_metadata->codec_table[i].mdm_codecprofile_fullpath))
        {
            strcat(vout, g_metadata->codec_table[i].uci_codec_name);
        }
    }

    bcmuLog_notice("final codeclist [%s]", vout);

    free(tmp);
    return 0;
}

/* function: mdm_codec_name_cvt
 *
 * convert mdm parameter Codec.{i}.Codec into generic codec name:
 *
 *  "G.711Alaw"  ==> "g711a"
 *  "G.711Mulaw" ==> "g711u"
 *  "G.729"      ==> "g729"
 *  "G.726"      ==> "g726"
 *  "G.729.1"    ==> "g729"
 *  "G.729a"     ==> "g729"
 *  "G.729e"     ==> "g729"
 *  "G.722"      ==> "g722"
 *  "G.722.1"    ==> "g722.1"
 *  "iLBC"       ==> "ilbc" 
 *  "AMR"        ==> "amr"
 *
 * vout: generic codec name used in codec mapping table
 *
 * return: -1 failed
 *          0 success
 */
int mdm_codec_name_cvt(int idx, const char* vin, char* vout)
{
    if( vin == NULL || vout == NULL )
        return -1;

    if(!cmsUtl_strcasecmp(vin, "G.711Alaw"))
    {
        sprintf(vout, "g711a");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.711Mulaw"))
    {
        sprintf(vout, "g711u");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.729"))
    {
        sprintf(vout, "g729");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.726"))
    {
        sprintf(vout, "g726");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.729.1"))
    {
        sprintf(vout, "g729");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.729a"))
    {
        sprintf(vout, "g729");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.729e"))
    {
        sprintf(vout, "g729");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.722"))
    {
        sprintf(vout, "g722");
    }
    else if(!cmsUtl_strcasecmp(vin, "G.722.1"))
    {
        sprintf(vout, "g722.1");
    }
    else if(!cmsUtl_strcasecmp(vin, "iLBC"))
    {
        sprintf(vout, "ilbc");
    }
    else if(!cmsUtl_strcasecmp(vin, "AMR"))
    {
        sprintf(vout, "amr");
    }
    else
    {
        bcmuLog_error("unknown codec %s", vin);
        return -1;
    }
    return 0;
}
