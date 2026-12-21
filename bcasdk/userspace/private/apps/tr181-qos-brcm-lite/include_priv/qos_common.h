/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

#ifndef __QOS_COMMON_H__
#define __QOS_COMMON_H__

/**
 * @brief Simple debug log to file (for boards without syslog)
 *
 * @param fmt Format string (printf-style)
 * @param ... Variable arguments
 */
void qos_log(const char* fmt, ...);

/**
 * @brief Execute QoS command
 *
 * Executes a shell command (ebtables, nftables, etc.) and logs it.
 *
 * @param cmd Command string to execute
 * @return Command exit status (0 on success)
 */
int exec_qos_cmd(const char* cmd);

/*
 * Temporary workaround: syslog is not available yet, so we redirect
 * SAH_TRACEZ_INFO/SAH_TRACEZ_ERROR to qos_log.
 * TODO: Remove this section when syslog becomes available,
 *       and use <debug/sahtrace.h> directly.
 */
#ifdef SAH_TRACEZ_INFO
#undef SAH_TRACEZ_INFO
#endif
#ifdef SAH_TRACEZ_ERROR
#undef SAH_TRACEZ_ERROR
#endif
#ifdef SAH_TRACEZ_WARNING
#undef SAH_TRACEZ_WARNING
#endif

#define SAH_TRACEZ_INFO(zone, fmt, ...)    qos_log("[%-10s] " fmt, zone, ##__VA_ARGS__)
#define SAH_TRACEZ_ERROR(zone, fmt, ...)   qos_log("[%-10s] ERROR: " fmt, zone, ##__VA_ARGS__)
#define SAH_TRACEZ_WARNING(zone, fmt, ...) qos_log("[%-10s] WARNING: " fmt, zone, ##__VA_ARGS__)

#endif /* __QOS_COMMON_H__ */
