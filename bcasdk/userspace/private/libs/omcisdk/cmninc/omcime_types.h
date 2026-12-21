/***********************************************************************
 *
 *  Copyright (c) 2026 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI ME type definitions and constants.
*      This file contains the fundamental types and constants used by OMCI ME
*      definitions. It is included by omcime_defs_generated.inc.
*
*****************************************************************************/

#ifndef OMCI_ME_TYPES_H
#define OMCI_ME_TYPES_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_ME_FLAG_ONU        0x0001 /* ME instance created by ONU. */
#define OMCI_ME_FLAG_DYNAMIC    0x0002 /* Obsolete. */
#define OMCI_ME_FLAG_MIB_UPLOAD 0x0004 /* Obsolete. */
#define OMCI_ME_FLAG_STATIC     0x0008 /* Obsolete. */

#define OMCI_ME_SOFTWARE_IMAGE  0x0007 /* ME class ID for Software Image */

#define OMCI_ME_ATTRIB_ALL      0xFFFF /* Indicates all ME attributes should
                                          be returned in mibload */
#define OMCI_ME_ATTRIB_NONE     0x0000 /* Indicates no ME attributes should
                                          be returned in mibload */
#define OMCI_ME_ATTRIB_BC       0xFFFF /* Indicates all ME attributes are
                                          backward compatible */
#define OMCI_ME_ATTRIB_1        0x8000 /* Bit mask for attribute 1 */
#define OMCI_ME_ATTRIB_2        0x4000 /* Bit mask for attribute 2 */
#define OMCI_ME_ATTRIB_3        0x2000 /* Bit mask for attribute 3 */
#define OMCI_ME_ATTRIB_4        0x1000 /* Bit mask for attribute 4 */
#define OMCI_ME_ATTRIB_5        0x0800 /* Bit mask for attribute 5 */
#define OMCI_ME_ATTRIB_6        0x0400 /* Bit mask for attribute 6 */
#define OMCI_ME_ATTRIB_7        0x0200 /* Bit mask for attribute 7 */
#define OMCI_ME_ATTRIB_8        0x0100 /* Bit mask for attribute 8 */
#define OMCI_ME_ATTRIB_9        0x0080 /* Bit mask for attribute 9 */
#define OMCI_ME_ATTRIB_10       0x0040 /* Bit mask for attribute 10 */
#define OMCI_ME_ATTRIB_11       0x0020 /* Bit mask for attribute 11 */
#define OMCI_ME_ATTRIB_12       0x0010 /* Bit mask for attribute 12 */
#define OMCI_ME_ATTRIB_13       0x0008 /* Bit mask for attribute 13 */
#define OMCI_ME_ATTRIB_14       0x0004 /* Bit mask for attribute 14 */
#define OMCI_ME_ATTRIB_15       0x0002 /* Bit mask for attribute 15 */
#define OMCI_ME_ATTRIB_16       0x0001 /* Bit mask for attribute 16 */

/*
 * The "Interval end time" attribute is not part of the control block
 * and is therefore excluded from the MIB upload.
 */
#define OMCI_ME_PM_THRES_ATTRIB OMCI_ME_ATTRIB_2
#define OMCI_ME_PM_RO_ATTRIB    0xBFFF

typedef struct
{
    char  *name;
    UINT16 mdmOid;
    UINT16 parentMdmOid;
    UINT16 flags;

    /*
     * Whether this ME is included in MIB upload.
     * TRUE = included in MIB upload, FALSE = excluded from MIB upload.
     */
    UBOOL8 includedInMibUpload;

    /*
     * Note that the Managed Entity identifier, which is an attribute of each
     * managed entity, has no corresponding bit in the Set by Create attribute
     * mask. Thus, the attributes are counted starting from the most
     * significant bit of this mask, which corresponds to the first attribute
     * after the Managed Entity identifier.
     */
    UINT16 setByCreateMask;

    /*
     * 16-bit mask of ME attributes to include in the mib upload.
     * Mask shall be 0xffff in all MEs except those that do not
     * upload all attributes by default. For MEs that are flagged
     * to be included in mib upload the mask shall be interpreted.
     * 0xffff shall mean "upload all attributes" while other non 0
     * values shall be interpreted to mean "selectively upload
     * nth attributes based on position (1-16) in mask. A value of
     * 0x8000 shall cause only the first attribute to be uploaded,
     * while a value of 0x8888 would result in the 1st, 5th, 9th
     * and 13th attributes to be uploaded if all existed.
     */
    UINT16 mibUploadAttributeList;

    /*
     * Backward Compatibility attribute list for the OLT implementations that
     * are not up to date and do not work with the ONU implementations
     * supporting later OMCC versions. By default, the field is defined to be
     * backward compatible to OMCC version 0x86, G.984.4 AMD2(2009).
     */
    UINT16 mibUploadBcAttriList;
    UINT16 tableAttrMask; /* Table attribute mask. */

    /*
     * Read-only attribute mask for OMCI Set operations. An attribute
     * with (R, set-by-create) is treated as read-only.
     */
    UINT16 roAttrMask;
    UINT16 supportedMask; /* supported attribute mask */
    UINT16 optionalMask; /* optional attribute mask */
} omciMeInfo_t;

typedef struct
{
    UINT16 meOid;       /* Parent ME oid. */
    UINT16 attrMask;    /* Table attribute bitmask. */
    UINT16 attrSize;    /* Table attribute entry size as defined in G.988. */
    UINT32 attrOid;     /* Table attribute oid. */
} OmciTableAttrInfo_t;

typedef struct
{
    UINT16 oid;         /* ME group oid. */
    char  *name;        /* ME group name. */
} OmciMeGroupInfo_t;

/*
 * OmciTableAttrOpcodeInfo - Opcode injection information for table attributes.
 *
 * Some OMCI table attributes have explicit opcode fields that control the
 * operation (SET, ADD, DELETE, etc.). During MIB persistence restoration,
 * the opcode field needs to be set to OPCODE_SET (0x1) to ensure proper
 * restoration.
 *
 * This structure defines where the opcode field is located within each
 * table attribute's entry format.
 *
 * Fields:
 *   tableAttrOid - The table attribute OID (e.g., MDMOID_*_TABLE).
 *   byteOffset   - Byte offset of the opcode field (0-based).
 *   bitShift     - Right shift to extract opcode (0, 6, etc.).
 *   opcodeMask   - Mask to apply before shifting (0x03, 0xC0, etc.)
 *
 * Note: Tables not listed in this table use pattern-based detection
 * (e.g., all-zeros = delete) and do not require opcode injection.
 */
typedef struct
{
    UINT16 tableAttrOid;
    UINT8 byteOffset;
    UINT8 bitShift;
    UINT8 opcodeMask;
} OmciTableAttrOpcodeInfo;

/*
 * G.988 MIB upload: Latch a snapshot (i.e. copy) of the current MIB. Not every
 * managed entity or every attribute is included in a MIB upload:
 * - Non-control block attributes of PM history data MEs are excluded;
 * - Table attributes are excluded;
 * - Other MEs and attributes, such as the PPTP for the local craft terminal,
 *   are excluded as documented in their specific definitions;
 * - OMCI ME is excluded;
 * - Managed Entity ME is excluded;
 * - Attribute ME is excluded;
 */

/*
 * OMCI_ME_CLASS_MAX that is defined in omcicust_defs.h specifies max number
 * of class id in OMCI_ME_INFO struct.
 */


#endif /* OMCI_ME_TYPES_H */
