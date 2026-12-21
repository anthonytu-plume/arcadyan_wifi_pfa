/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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
 *
************************************************************************/

#ifndef __COMMON_UTIL__
#define __COMMON_UTIL__

#include <stdbool.h>
#include "instance_mapping.h"


/* Returns the nearest subtree of the given path. For example
 *
 * input: "wfa-dataelements.Network.SSID.{i}.SSID"
 * output: "wfa-dataelements.Network.SSID.{i}."
 *
 * input: "A.B.{i}.C.D.{i}.E.F.G"
 * output: "A.B.{i}.C.D.{i}."
 *
 * input: "A.B.C."
 * output: NULL
 *
 * Return value:
 * the allocated subtree path.
 * The caller must free the returned buffer after the usage.
 */
char* get_subtree_path(const char *generic_path);

/* do in-place subtree path modification based on instanceIdStack's depth.
 * For example:
 * input: subtree="A.B.{i}.C.{i}.", depth=1
 * output: subtree="A.B.{i}."
 *
 * input: subtree="A.B.{i}.C.{i}.", depth=2
 * output: subtree="A.B.{i}.C.{i}."
 *
 * input: subtree="A.B.C.", depth=1
 * output: subtree="A.B.C."
 *
 * when depth is less then 1 (0 or negative number), the function returns -1.
 * Otherwise the function returns 0.
 */
int trim_subtree_to_depth(char *subtree, UINT32 depth);

/* compare two InstanceIdStack. The stack depth and each level of instance
 * id must be equal for this function to return 0.
 * Otherwise this function returns -1.
 */
int compare_iidStack(const InstanceIdStack *s1, const InstanceIdStack *s2);

/* Initialize a KeyParamValue data based on KeyParamInfo data and the data domain. */
void initialize_key_value(KeyParamValue *key_param_value,
						  const KeyParamInfo *key_info,
						  DataDomain domain);

/* Free the dynamiclly allocated buffer in a KeyParamValue data. */
void free_key_value(KeyParamValue *key_param_value);

const char *get_generic_param_value_string(const GenericParamValue *val);

void free_generic_param_value(GenericParamValue *val);

/* Returns the nearest parent of the given path. For example
 *
 * input: "wfa-dataelements.Network.SSID.{i}.SSID"
 * output: parent = "wfa-dataelements.Network.SSID.{i}."
 *         key = "SSID"
 *
 * input: "A.B.{i}.C.D.{i}.E.F.G"
 * output: parent = "A.B.{i}.C.D.{i}.E.F."
 *         key = "G"
 *
 * input: "A.B.C.{i}."
 * output: parent = "A.B."
 *         key = "C"
 *
 * The caller must free the returned buffers (parent, key) after the usage.
 */
int get_parent_obj(const char *generic_path, char **parent, char **key);

bool is_wfa_fake_list(const char *generic_path);

bool is_instance_node(const char *generic_path);

#endif /* __TRAVERSAL_CONTEXT__ */
