/*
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
 */
#ifndef USER_TA_HEADER_DEFINES_H
#define USER_TA_HEADER_DEFINES_H

#include <ta_pqc.h>

#define TA_UUID TA_PQC_UUID

#define TA_FLAGS ( TA_FLAG_EXEC_DDR | TA_FLAG_MULTI_SESSION)
#define TA_STACK_SIZE (8 * 1024)
/*
 * ML-DSA-87's key generation and signing each make one single-shot
 * allocation for a (k*l)-polynomial NTT-domain matrix (crypto/ml_dsa/
 * ml_dsa_key.c, ml_dsa_sign.c), 1KB/polynomial: k=8, l=7 means 71KB for
 * keygen and 80KB for sign, before the key's own s1/s2/t0/t1 vectors
 * (another ~31KB) or anything else on the heap. The previous 64KB was
 * too small even for ML-DSA-44's sign step; this leaves headroom over the
 * ~116KB ML-DSA-87 sign needs at minimum.
 */
#define TA_DATA_SIZE (256 * 1024)

#define TA_DESCRIPTION "PQC (ML-KEM) trusted application"

#endif /*USER_TA_HEADER_DEFINES_H*/
