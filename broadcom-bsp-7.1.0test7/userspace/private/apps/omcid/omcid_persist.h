/***********************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:omcid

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
*      OMCI MIB Persistence API.
*
*      This module provides functionality to save and restore OMCI MIB delta
*      (OLT-provisioned changes) to/from non-volatile storage. This allows
*      the ONU to avoid reprovisioning after reboot.
*
*      Design principles:
*        - Save only delta (OLT-provisioned changes), not entire MIB.
*        - Use binary format with CRC32 for integrity.
*        - Track modifications at attribute-level granularity.
*        - Support both OLT-created and ONU-created MEs.
*        - Support table attributes (e.g., VLAN tagging rules).
*        - OMCI MIB data structure agnostic (uses mibWrapper APIs only).
*
*      Two-phase operation:
*
*      Phase 1: tracking (during OMCI message handling)
*        - Track WHICH MEs and attributes were modified.
*        - Store only metadata (oid, meId, attribute masks).
*        - Do NOT store attribute values.
*        - Lightweight and fast.
*
*      Phase 2: saving (when triggered by omcid timer)
*        - Traverse all tracked MEs.
*        - For each ME, read current values from OMCI MIB.
*        - Serialize only the tracked attributes.
*        - Write to persistent storage with atomic rename.
*
*      This ensures:
*        - MIB is the single source of truth.
*        - No duplicate storage of values.
*        - Multiple modifications to same attribute save only final value.
*        - Saved data always reflects current MIB state.
*
*      Restoration order:
*        MEs are restored in sorted order by (OID, ME ID) to satisfy pointer
*        dependencies. The XML schema must assign OIDs such that pointed-to
*        MEs have lower OIDs than pointing MEs. Table attributes are restored
*        after the ME is committed to the MIB.
*
*****************************************************************************/

/*****************************************************************************
*
*  OMCI MIB Persistence File Format Specification
*
*  This section documents the binary file format used for persisting
*  OMCI MIB delta (OLT-provisioned changes). This format is
*  platform-independent and uses network byte order (big-endian) for
*  all multi-byte values.
*
*  File structure overview:
*  ------------------------
*
*  +-----------------------------------------------------------------+
*  |  File Header (OmciMibPersistHeader_t)                           |
*  +-----------------------------------------------------------------+
*  |  ME Entry #1:                                                   |
*  |    +---------------------------------------------------------+  |
*  |    | Entry Header (OmciMePersistEntry_t)                     |  |
*  |    +---------------------------------------------------------+  |
*  |    | Serialized Attribute Data             Variable          |  |
*  |    +---------------------------------------------------------+  |
*  |    | Table Attribute #1 (if numTableAttrs > 0)               |  |
*  |    |   - OmciTableAttrPersistEntry_t                         |  |
*  |    |   - Table Data                        Variable          |  |
*  |    +---------------------------------------------------------+  |
*  |    | Table Attribute #2 (if applicable)                      |  |
*  |    |   - OmciTableAttrPersistEntry_t                         |  |
*  |    |   - Table Data                        Variable          |  |
*  |    +---------------------------------------------------------+  |
*  +-----------------------------------------------------------------+
*  |  ME Entry #2:                                                   |
*  |    ...                                                          |
*  +-----------------------------------------------------------------+
*
*  Attribute serialization format:
*  -------------------------------
*
*  Attributes are serialized in MSB-first order (attribute 1 first,
*  then 2, etc.)
*
*  Basic types:
*    - BOOLEAN:  1 byte  (0x00 = false, 0x01 = true)
*    - UINT8:    1 byte  (raw value)
*    - UINT16:   2 bytes (network byte order)
*    - UINT32:   4 bytes (network byte order)
*    - UINT64:   8 bytes (network byte order)
*    - SINT:     Same as UINT (1, 2, or 4 bytes, network order)
*
*  String types (length-prefixed):
*    - STRING:     [2-byte length (network order)][data bytes...]
*    - HEXBINARY:  [2-byte length (network order)][data bytes...]
*
*  Examples:
*    - String "Hello":  0x00 0x05 'H' 'e' 'l' 'l' 'o'  (7 bytes)
*    - Empty string:    0x00 0x00                      (2 bytes)
*    - UINT16 1000:     0x03 0xE8                      (2 bytes)
*    - UINT32 100000:   0x00 0x01 0x86 0xA0            (4 bytes)
*
*  Table data is stored in binary format (raw bytes from MIB).
*  All fields are in network byte order (big-endian).
*
*****************************************************************************/

#ifndef _OMCID_PERSIST_H_
#define _OMCID_PERSIST_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omcime_defs.h"
#ifdef DMP_X_VDSP_OMCI_1
#include "omcime_defs_vdsp.h"
#endif /* DMP_X_VDSP_OMCI_1 */
#include "omci_msg.h"
#include "genutil_rbtree.h"  /* For rbnode_t in MeTrackNode_t. */


/* ---- Constants and Types ----------------------------------------------- */

/* Magic number for persist file header. */
#define MIB_PERSIST_MAGIC       0xDEADBEEF

/* ME creator type. */
typedef enum
{
    CREATOR_OLT = 0,            /* ME created by OLT. */
    CREATOR_ONU_MODIFIED = 1    /* ONU-created ME modified by OLT. */
} MeCreator_e;

/* Key for ME tracking node (OID + ME ID). */
typedef struct
{
    UINT16 oid;
    UINT16 meId;
} MeTrackKey_t;

/* Forward declaration for rbnode_t (from genutil_rbtree.h). */
typedef struct rbnode_t rbnode_t;

/*****************************************************************************
 * Node structure for tracking modified MEs in a binary tree.
 *
 *   node               - MUST be first member for rbtree.
 *   key                - Key (oid, meId).
 *   oltSetByCreateMask - Attrs in CREATE command.
 *   oltModifiedMask    - Attrs modified by SET.
 *   tableAttrMask      - Modified table attrs (bitmask).
 *   creator            - CREATOR_OLT or ONU_MODIFIED.
 *****************************************************************************/
typedef struct MeTrackNode
{
    rbnode_t node;
    MeTrackKey_t key;
    UINT16 oltSetByCreateMask;
    UINT16 oltModifiedMask;
    UINT16 tableAttrMask;
    MeCreator_e creator;
} MeTrackNode_t;

/*****************************************************************************
 * File Header Structure.
 *
 * This structure appears once at the beginning of the persist file.
 * All fields are in network byte order (big-endian).
 *
 *   magic          - Magic number. Used to identify file format.
 *   version        - OMCI SDK version encoded as UINT32:
 *                    (major << 16) | (minor << 8) | patch
 *                    Derived from OMCISDK_VERSION at save time.
 *                    Must match running version for restore to succeed (to
 *                    ensure the persist file always matches the running
 *                    OMCI SDK version).
 *                    Example: "6.4.0" = 0x00060400
 *   crc32          - CRC32 checksum of entire file (excluding this field).
 *                    Used for integrity verification.
 *   mibDataSync    - ONU_DATA.mibDataSync value at save time (1 byte, 0-255).
 *                    Per G.988 specification, this is a 1-byte attribute.
 *                    Can be used to detect MIB reset scenarios.
 *   padding        - Explicit padding to maintain 32-byte header alignment.
 *                    Must be zero.
 *   numEntries     - Number of ME entries in file. Used to pre-allocate
 *                    memory during restore.
 *   reserved[3]    - Reserved for future use (must be zero).
 *****************************************************************************/
typedef struct
{
    UINT32 magic;
    UINT32 version;
    UINT32 crc32;
    UINT8  mibDataSync;
    UINT8  padding[3];
    UINT32 numEntries;
    UINT32 reserved[3];
} OmciMibPersistHeader_t;

/*****************************************************************************
 * ME Entry Header Structure.
 *
 * This structure appears before each ME's serialized data.
 * All fields are in network byte order (big-endian).
 *	
 *   oid            - ME oid.
 *   meId           - ME instance ID (0-65535).
 *   creator        - MeCreator_e.
 *   createAttrMask - Bitmask of regular attributes set by OLT CREATE command.
 *                      Does NOT include table attribute bits.
 *                      Bit 15 (MSB) = Attribute 1
 *                      Bit 14       = Attribute 2
 *                      ...
 *                      Bit 0  (LSB) = Attribute 16
 *                      Example: 0xA800 = attrs 1, 3, 5.
 *                      For CREATOR_ONU_MODIFIED MEs, this is always 0.
 *   setAttrMask    - Bitmask of regular attributes set by OLT SET command.
 *                      Does NOT include table attribute bits.
 *                      Uses same bit encoding as createAttrMask.
 *                      For CREATOR_OLT MEs, this tracks subsequent SET ops.
 *                      For CREATOR_ONU_MODIFIED MEs, this is the only mask.
 *   dataLen        - Length of serialized attribute data (bytes).
 *                      Contains ONLY regular attributes (NOT table attrs).
 *                      Does NOT include table attribute data.
 *   numTableAttrs  - Number of table attribute entries following. Each table
 *                      attr has OmciTableAttrPersistEntry_t + data.
 *                      Table attributes are stored separately after the
 *                      regular attribute data.
 *   reserved       - Padding for alignment (must be zero).
 *
 *****************************************************************************/
typedef struct
{
    UINT16 oid;
    UINT16 meId;
    UINT8 creator;
    UINT16 createAttrMask;
    UINT16 setAttrMask;
    UINT16 dataLen;
    UINT16 numTableAttrs;
    UINT16 reserved;
} OmciMePersistEntry_t;

/*****************************************************************************
 * Table Attribute Entry Header Structure.
 *
 * This structure appears for each table attribute, immediately after
 * the ME's regular attribute data. The table data follows this header.
 * All fields are in network byte order (big-endian).
 *
 *   tableAttrOid   - Table attribute OID.
 *   tableSize      - Size of table data in bytes. The table data (binary
 *                    format) immediately follows this header.
 *****************************************************************************/
typedef struct
{
    UINT16 tableAttrOid;
    UINT32 tableSize;
    /* Followed by table data (binary format, tableSize bytes). */
} OmciTableAttrPersistEntry_t;

typedef UBOOL8 (*MeCollectFunc)(UINT16 oid, UINT16 meId, UINT16 attrMask,
  MeCreator_e creator, void *ctxP);


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

BcmRet mibPersist_init(void);
void mibPersist_cleanup(void);
void mibPersist_traverseTrackedMes(MeCollectFunc collectFunc, void *ctxP);

/* Tracking APIs. */
BcmRet mibPersist_trackMeCreated(UINT16 oid, UINT16 meId,
  UINT16 setByCreateMask);
BcmRet mibPersist_trackMeSet(UINT16 oid, UINT16 meId,
  UINT16 setAttrMask);
BcmRet mibPersist_untrackMe(UINT16 oid, UINT16 meId);
BcmRet mibPersist_trackTableAttrModified(UINT16 oid, UINT16 meId,
  UINT16 attrBit);
void mibPersist_markDirty(void);
void mibPersist_clearDirty(void);
UBOOL8 mibPersist_isDirty(void);

/* Save/Restore APIs. */
BcmRet mibPersist_saveMibDelta(void);
BcmRet mibPersist_restoreMibDelta(void);
void mibPersist_clearSavedMib(void);
void mibPersist_clearTrackTree(void);

/* Debug APIs. */
void mibPersist_dumpTrackingTable(void);
void mibPersist_dumpPersistFile(void);


#endif /* _OMCID_PERSIST_H_ */
