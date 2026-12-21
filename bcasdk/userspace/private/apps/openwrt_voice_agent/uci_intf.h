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

#ifndef __UCI_INTF_H
#define __UCI_INTF_H

#define VOICE_CONFIG_PATH "/etc/config/voice"

struct uci_mdm_mapping_table
{
    char  *uci_path;
    char  *uci_value;
    BcmGenericParamInfo *mdm_path_value;
    int   altNotifyFlag;
};

struct uci_mdm_codec_mapping_table
{
    char  *uci_codec_name;
    char  *mdm_codecprofile_fullpath;
    char  *mdm_codec_fullpath;
};

struct voice_info
{
    int numVoiceService;
    int numSipNetwork;
    int numSipClient;
    int numVoipProfile;
    int numCodecProfile;
    int numCodec;
    int numParams;
    int uci_mdm_table_size;

    char *voiceServiceFullpath;

    struct uci_mdm_mapping_table        *uci_mdm_table;
    struct uci_mdm_codec_mapping_table  *codec_table;
};

/* debug printout */
void show_pkg_config(char *pkg_name);

/* function: uci_cfg_init
 *
 * uci pkg structure initilization,
 *
 * input:  pkg_name: the configuration file to read
 *         pkg:  uci configureion structure init by uci
 *         configuration file
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_init(struct uci_package **pkg, char *pkg_name);

/* function: uci_cfg_init
 *
 * uci pkg structure deinitilization, free the memory 
 *
 * input:  pkg: initialized uci package structure
 *
 */
void uci_cfg_deinit(struct uci_package *pkg);

/* function: uci_cfg_get
 *
 * read value of specified uci option from uci pkg structure, 
 *
 * input:  pkg: uci package structure
 *         section: uci section name
 *         option: uci option name
 *         value: uci option value return from uci pkg
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_get(struct uci_package *pkg, char *section, char *option, char *value, int len);

/* function: uci_cfg_set
 *
 * set specified uci option in uci pkg structure, 
 *
 * input:  pkg: uci package structure
 *         section: uci section name
 *         option: uci option name
 *         value: uci option value to be set 
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_set(struct uci_package *pkg, char *section, char *option, char *value);

/* function: uci_cfg_commit
 *
 * commit uci changes into configuration file 
 *
 * input:  pkg: uci package structure that holding optino changes
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_commit(struct uci_package **pkg);

/* function: uci_cfg_clear
 *
 * clear uci configuration file, initialize it with basic sections:
 *  global, service, account
 *
 * input:  none
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_clear(void );

/* function: uci_cfg_import
 *
 * import mdm parameters stored in g_metadata structure into uci
 * configuration file 
 *
 * input:  pkg: uci package structure that will holding mdm value
 *
 * return:  -1 failed
 *           0 success
 */
int uci_cfg_import( struct uci_package *pkg);

/* function: uci_reset_section_list
 *
 * reset section idx, empty all section names, this function need to
 * be called before uci section name output, and after all sections
 * output done, to free the memory
 */
void uci_reset_section_list(void);

/* function: uci_option_to_name_value
 *
 * convert uci option structure to its name and value pair
 * 
 * for example: name: voice.@service[0].proxy 
 *              value: '192.168.1.1'
 *
 * input:  none
 *
 * return:  -1 failed
 *           0 success
 */
int uci_option_to_name_value(struct uci_option *o, char *name, char *value);

/* function: uci_section_to_string
 *
 * convert uci section structure to string, the string contains
 * section name and its idx.
 *
 * must call reset_section_list before get proper section string
 * 
 * for example: section string voice.@service[0]
 *
 * input:  s: uci section structure
 *
 * return:  NULL failed
 *          section name string when success
 */
char *uci_section_to_string(struct uci_section *s);

#endif /* __UCI_INTF_H */

