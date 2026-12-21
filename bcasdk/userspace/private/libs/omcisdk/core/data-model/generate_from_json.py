#!/usr/bin/env python3
"""
Generate C header file and schema data from OMCI ME JSON schema

Generates omcime_defs.h-style C code and schema data structures from JSON schema files.

Portions of this code may have been modified by generative ai.

OFFSET CALCULATION:
===================
This script generates offsetInMe (OMCI ME Attribute Offset) for each OMCI attribute:
   - Byte offset in OMCI ME structure (as defined in G.988 specification)
   - Cumulative sum of attribute sizes (attrSize field from G.988 spec)
   - Example: UINT16(2 bytes) + UINT8(1 byte) → offsetInMe: 0, 2, 3

IMPORTANT NOTES:
================
- ManagedEntityId is automatically injected as first attribute (not in JSON)
- offsetInObject (memory struct offset) is calculated at C compile time in omci_schema_init.c
- This ensures correct pointer sizes for both 32-bit and 64-bit userspace applications
"""

import json
import sys
import os
import re
import glob
import logging
from typing import Dict, List, Any, Optional, Union
from collections import OrderedDict

# Configure logging
logging.basicConfig(level=logging.INFO, format='%(levelname)s: %(message)s')
logger = logging.getLogger(__name__)

def parse_int_value(value: Union[int, str]) -> int:
    """Parse integer value that can be decimal int or hex string.

    Args:
        value: Integer value as int or hex string (e.g., 255, "0xFF", "0xFFFF")

    Returns:
        Integer value

    Examples:
        >>> parse_int_value(255)
        255
        >>> parse_int_value("0xFF")
        255
        >>> parse_int_value("0xFFFF")
        65535
    """
    if isinstance(value, str):
        # Hex string format (e.g., "0xFF", "0xFFFF")
        return int(value, 16)
    else:
        # Already an integer
        return value

# ============================================================================
# Constants
# ============================================================================

# OMCI Protocol Constants
MAX_OMCI_ATTRIBUTES = 16
MANAGED_ENTITY_ID_INDEX = 0
MANAGED_ENTITY_ID_SIZE = 2  # Size in bytes
MAX_UINT16 = 65535
MAX_UINT32 = 0xFFFFFFFF

# Default OID and ME Class Values
BASE_OID_DEFAULT = 2100  # Default base OID for MDMOID_ITU_T_ORG
VENDOR_ME_CLASS_START_DEFAULT = 65528  # Default starting ME class for vendor MEs
FAKE_PARENT_OID = 65535  # MDMOID_FAKE_PARENT

# Table Object Constants
TABLE_OBJECT_TOTAL_PARAMS = 2  # ManagedEntityId + Entry attribute

# Documentation Path Prefix
# Note: G.988 (OMCI) uses ITU-T namespace, not InternetGatewayDevice (which is TR-069/TR-181).
# InternetGatewayDevice is a legacy naming artifact that has no technical relevance to OMCI.
PATH_PREFIX = "ITU_T"

# Sentinel for param default: when schema has "defaultValue": null for a string attribute,
# we store this in default_value_map so the generator emits .defaultValue = NULL in C.
DEFAULT_PTR_NULL = "NULL"

# Attribute bit masks. JSON attributes array does NOT include ManagedEntityId;
# array index 0 = first attribute = OMCI_ME_ATTRIB_1 (0x8000), index 1 = OMCI_ME_ATTRIB_2, etc.
# Mask for index i: 0x8000 >> i (i in 0..15).
OMCI_ME_ATTRIB_MASKS = {
    0: 0x8000,   # first attribute (OMCI_ME_ATTRIB_1 in C)
    1: 0x4000,   # OMCI_ME_ATTRIB_2
    2: 0x2000,   # OMCI_ME_ATTRIB_3
    3: 0x1000,   # OMCI_ME_ATTRIB_4
    4: 0x0800,   # OMCI_ME_ATTRIB_5
    5: 0x0400,   # OMCI_ME_ATTRIB_6
    6: 0x0200,   # OMCI_ME_ATTRIB_7
    7: 0x0100,   # OMCI_ME_ATTRIB_8
    8: 0x0080,   # OMCI_ME_ATTRIB_9
    9: 0x0040,   # OMCI_ME_ATTRIB_10
    10: 0x0020,  # OMCI_ME_ATTRIB_11
    11: 0x0010,  # OMCI_ME_ATTRIB_12
    12: 0x0008,  # OMCI_ME_ATTRIB_13
    13: 0x0004,  # OMCI_ME_ATTRIB_14
    14: 0x0002,  # OMCI_ME_ATTRIB_15
    15: 0x0001,  # OMCI_ME_ATTRIB_16
}

# Flag mappings
FLAG_MAP = {
    "ONU": "OMCI_ME_FLAG_ONU",
    "OLT": "OMCI_ME_FLAG_OLT",
}

# ============================================================================
# Utility Functions
# ============================================================================

def pascal_to_snake_case(name: str) -> str:
    """Convert PascalCase to snake_case.

    Args:
        name: PascalCase string (e.g., "EquipmentManagement", "OnuG")

    Returns:
        snake_case string (e.g., "equipment_management", "onu_g")

    Examples:
        >>> pascal_to_snake_case("EquipmentManagement")
        'equipment_management'
        >>> pascal_to_snake_case("OnuG")
        'onu_g'
        >>> pascal_to_snake_case("IPv6Host")
        'i_pv6_host'
    """
    # Insert underscore before uppercase letters that follow lowercase letters
    s1 = re.sub('(.)([A-Z][a-z]+)', r'\1_\2', name)
    # Insert underscore before uppercase letters that follow lowercase or digits
    s2 = re.sub('([a-z0-9])([A-Z])', r'\1_\2', s1)
    return s2.lower()

def escape_c_string(value: str) -> str:
    """Escape a string for use in C string literal.

    Args:
        value: String to escape

    Returns:
        Escaped string safe for C string literal

    Examples:
        >>> escape_c_string('hello"world')
        'hello\\\\"world'
        >>> escape_c_string('path\\\\to\\\\file')
        'path\\\\\\\\to\\\\\\\\file'
    """
    return value.replace('\\', '\\\\').replace('"', '\\"')

def clamp_to_uint32(value: int) -> int:
    """Clamp a value to UINT32_MAX range.

    This is needed because C schema data structures use UINT32 for min/max values,
    but JSON schema may contain larger values (e.g., UINT64 max values).

    Args:
        value: Integer value to clamp

    Returns:
        Value clamped to UINT32_MAX (0xFFFFFFFF) if it exceeds that limit

    Examples:
        >>> clamp_to_uint32(100)
        100
        >>> clamp_to_uint32(0xFFFFFFFF)
        4294967295
        >>> clamp_to_uint32(0x1FFFFFFFF)
        4294967295
    """
    return min(value, MAX_UINT32)

def sanitize_c_identifier(name: str) -> str:
    """Sanitize a string to be a valid C identifier.

    Args:
        name: String to sanitize

    Returns:
        Valid C identifier (alphanumeric and underscore only)

    Examples:
        >>> sanitize_c_identifier("My Variable Name")
        'My_Variable_Name'
        >>> sanitize_c_identifier("attr-name.value")
        'attr_name_value'
    """
    # Replace spaces with underscores
    name = name.replace(" ", "_")
    # Replace any non-alphanumeric characters (except underscore) with underscore
    name = re.sub(r'[^a-zA-Z0-9_]', '_', name)
    return name

# ============================================================================
# MDMOID Conversion Functions
# ============================================================================

def parent_name_to_mdmoid(parent_name: str) -> str:
    """Convert parent category name to MDMOID constant name.

    Args:
        parent_name: Parent category name (e.g., "EquipmentManagement")

    Returns:
        MDMOID constant name (e.g., "MDMOID_EQUIPMENT_MANAGEMENT")
    """
    return "MDMOID_" + pascal_to_snake_case(parent_name).upper()

def get_me_code_name(me: Dict[str, Any]) -> str:
    """Return the name used for C identifiers (MDMOID, struct).

    When the ME has optional \"shortName\" in JSON, that is used for generated
    code; otherwise the G.988 \"name\" is used. This keeps the schema aligned
    with G.988 while allowing abbreviated C names.
    """
    return me.get("shortName") or me["name"]

def me_name_to_mdmoid(me_name: str) -> str:
    """Convert ME name to MDMOID constant name.

    Args:
        me_name: Managed Entity name from JSON schema

    Returns:
        MDMOID constant name (e.g., "MDMOID_ONU_G")
    """
    # Short/abbreviated names are supplied via optional "shortName" in JSON (see get_me_code_name).
    # Default: Convert PascalCase to UPPER_SNAKE_CASE
    # e.g., "MulticastOperationsProfile" -> "MDMOID_MULTICAST_OPERATIONS_PROFILE"
    return "MDMOID_" + pascal_to_snake_case(me_name).upper()

def calculate_masks(attributes: List[Dict[str, Any]]) -> Dict[str, int]:
    """Calculate attribute masks for an ME.

    Args:
        attributes: List of attribute dictionaries from JSON

    Returns:
        Dictionary with mask values and list of table attribute indices
    """
    set_by_create_mask = 0
    table_attr_mask = 0
    ro_attr_mask = 0
    supported_mask = 0
    optional_mask = 0

    for idx, attr in enumerate(attributes):
        if idx >= MAX_OMCI_ATTRIBUTES:
            break

        # JSON array index 0 = first attribute = OMCI_ME_ATTRIB_1 (0x8000)
        bit_mask = OMCI_ME_ATTRIB_MASKS.get(idx, 0)

        if attr.get("setByCreate", False):
            set_by_create_mask |= bit_mask

        if attr.get("isTable", False):
            table_attr_mask |= bit_mask

        if attr.get("supportLevel") == "ReadOnly":
            ro_attr_mask |= bit_mask

        if attr.get("supported", True):
            supported_mask |= bit_mask

        if attr.get("mo") == "optional":
            optional_mask |= bit_mask

    return {
        "setByCreateMask": set_by_create_mask,
        "tableAttrMask": table_attr_mask,
        "roAttrMask": ro_attr_mask,
        "supportedMask": supported_mask,
        "optionalMask": optional_mask
    }

def extract_table_objects(mes: List[Dict]) -> List[Dict]:
    """Extract all table objects from MEs.

    Args:
        mes: List of Managed Entity dictionaries

    Returns:
        List of table object dictionaries with context:
        {
            "parentMeName": str,
            "parentMeClass": int,
            "tableAttrName": str,
            "parentAttr": dict,  # The parent table attribute for property inheritance
            "tableObject": dict  # The table object definition from JSON
        }
    """
    table_objects = []

    for me in mes:
        for attr in me.get("attributes", []):
            if attr.get("isTable"):
                table_obj = attr.get("tableObject")
                if table_obj:
                    # Add parent context for MDMOID generation and property inheritance
                    table_objects.append({
                        "parentMeName": me["name"],
                        "parentCodeName": get_me_code_name(me),  # For parentOid constant (MDMOID_*)
                        "parentMeClass": me["meClass"],
                        "parentCategory": me.get("category", ""),
                        "tableAttrName": attr["name"],
                        "parentAttr": attr,  # Keep reference to inherit properties
                        "tableObject": table_obj
                    })

    return table_objects


def get_table_objects_for_me(me: Dict, table_objects: List[Dict]) -> List[Dict]:
    """Return table objects for this ME in the order they appear in me['attributes'].

    Args:
        me: Managed Entity dict with attributes
        table_objects: List from extract_table_objects(mes)

    Returns:
        List of table object dicts for this ME, in attribute order
    """
    by_key = {(t["parentMeName"], t["tableAttrName"]): t for t in table_objects}
    result = []
    for attr in me.get("attributes", []):
        if attr.get("isTable") and attr.get("name"):
            key = (me["name"], attr["name"])
            if key in by_key:
                result.append(by_key[key])
    return result


def table_object_to_mdmoid(table_obj: Dict[str, Any]) -> str:
    """Convert table object definition to MDMOID constant name.

    Uses the tableObject.name field (minus "Object" suffix) to generate the MDMOID.

    Args:
        table_obj: Table object dictionary containing tableObject.name

    Returns:
        MDMOID constant name (e.g., "MDMOID_GEM_IW_TP_MCAST_ADDR_TABLE")

    Examples:
        >>> table_obj = {"tableObject": {"name": "GemIwTpMcastAddrTableObject"}}
        >>> table_object_to_mdmoid(table_obj)
        'MDMOID_GEM_IW_TP_MCAST_ADDR_TABLE'

        >>> table_obj = {"tableObject": {"name": "Ipv6CurrentAddressTableObject"}}
        >>> table_object_to_mdmoid(table_obj)
        'MDMOID_IPV6_CURRENT_ADDRESS_TABLE'
    """
    table_obj_def = table_obj.get("tableObject", {})
    table_obj_name = table_obj_def.get("name", "")

    # Remove "Object" suffix
    if table_obj_name.endswith("Object"):
        table_obj_name = table_obj_name[:-6]  # Remove "Object"

    # Convert PascalCase to UPPER_SNAKE_CASE
    s1 = re.sub('(.)([A-Z][a-z]+)', r'\1_\2', table_obj_name)
    s2 = re.sub('([a-z0-9])([A-Z])', r'\1_\2', s1)
    return "MDMOID_" + s2.upper()

def generate_table_object_path(parent_me_name: str, table_attr_name: str) -> str:
    """Generate full object path for table object (for comment).

    Args:
        parent_me_name: Parent ME name
        table_attr_name: Table attribute name

    Returns:
        Path like "...ExtendedVlanTaggingOperationConfigurationData.{i}.RxFrameVlanTagOperTable.{i}."
    """
    return f"...{parent_me_name}.{{i}}.{table_attr_name}.{{i}}."

def flags_to_c(flags: List[str]) -> str:
    """Convert flags array to C expression.

    Args:
        flags: List of flag names

    Returns:
        C expression string (e.g., "OMCI_ME_FLAG_ONU")
    """
    if not flags:
        return "0"
    flag_exprs = [FLAG_MAP.get(f, f) for f in flags]
    return "(" + " | ".join(flag_exprs) + ")"

def generate_me_info(me: Dict[str, Any], category: str = "", is_vendor: bool = False,
                     vendor_me_class_start: int = 65528) -> str:
    """Generate C code for one ME definition.

    Args:
        me: Managed Entity dictionary from JSON
        category: Category name from JSON file (e.g., "AniManagement", "EquipmentManagement")
        is_vendor: True if this is a vendor-specific ME (uses adjusted array indexing)
        vendor_me_class_start: Vendor ME array indexing base (default 65528, matches OMCI_ME_VEN_CLASS_START)

    Returns:
        Multi-line C code string for ME_INFO entry
    """
    me_class = me["meClass"]
    name = me["name"]
    code_name = get_me_code_name(me)

    # For vendor MEs, use adjusted index (ME class - vendor_me_class_start)
    # Standard MEs use ME class directly as index
    if is_vendor:
        array_index = me_class - vendor_me_class_start
    else:
        array_index = me_class

    # Build flags list from boolean fields (no longer include MIB_UPLOAD)
    flags = []

    # Derive ONU flag from createdByOnu boolean
    created_by_onu = me.get("createdByOnu", False)  # Default false
    if created_by_onu:
        flags.append("ONU")

    # Read includedInMibUpload boolean for generated header
    included_in_mib = me.get("includedInMibUpload", True)  # Default true for backward compatibility
    included_in_mib_c = "TRUE" if included_in_mib else "FALSE"

    attributes = me.get("attributes", [])

    # Calculate masks
    masks = calculate_masks(attributes)

    # Get MDMOID constants (use code name for C identifier; name stays G.988 for docs)
    mdm_oid = me_name_to_mdmoid(code_name)
    # Use category (from JSON file) for parentMdmOid, not ME's parent field
    parent_mdm_oid = parent_name_to_mdmoid(category) if category else "0"

    # Generate flags
    flags_expr = flags_to_c(flags)

    # Calculate mibUploadAttributeList based on rules:
    # 1. If includedInMibUpload == false: OMCI_ME_ATTRIB_NONE (ME excluded from MIB upload)
    # 2. If PM ME: OMCI_ME_PM_THRES_ATTRIB (only attribute 2, threshold data pointer)
    # 3. If ME has table attributes:
    #    - If ALL attributes (except ManagedEntityId) are table: OMCI_ME_ATTRIB_NONE
    #    - Otherwise: All attributes except table attributes (~tableAttrMask)
    # 4. Otherwise: OMCI_ME_ATTRIB_ALL

    set_by_create = f"0x{masks['setByCreateMask']:04X}"

    if not included_in_mib:
        # Rule 1: ME excluded from MIB upload
        mib_upload_list = "OMCI_ME_ATTRIB_NONE"
    elif ("PmHistoryData" in name or "PmHd" in name or
          name == "EthernetFrameExtendedPM" or
          name == "EthernetFrameExtendedPM64Bit"):
        # Rule 2: PM MEs - only include attribute 2 (threshold data pointer)
        mib_upload_list = "OMCI_ME_PM_THRES_ATTRIB"
    elif masks['tableAttrMask'] != 0:
        # Rule 3: ME has table attributes
        # Check if ALL attributes in JSON are table attributes
        # Note: ManagedEntityId is implicit and not in the JSON attributes array
        all_table = len(attributes) > 0 and all(
            attr.get("isTable", False) for attr in attributes
        )

        if all_table:
            # All attributes are tables - exclude everything from MIB upload
            mib_upload_list = "OMCI_ME_ATTRIB_NONE"
        else:
            # Exclude table attributes: ~tableAttrMask
            # Format as (UINT16)~(OMCI_ME_ATTRIB_X | OMCI_ME_ATTRIB_Y | ...)
            # JSON index 0 = first attribute = OMCI_ME_ATTRIB_1 in C
            excluded_attrs = []
            for idx, attr in enumerate(attributes):
                if idx >= MAX_OMCI_ATTRIBUTES:
                    break
                if attr.get("isTable", False):
                    excluded_attrs.append(f"OMCI_ME_ATTRIB_{idx + 1}")

            if len(excluded_attrs) == 1:
                # Match manual format: ~(OMCI_ME_ATTRIB_X) for single attribute
                mib_upload_list = f"~({excluded_attrs[0]})"
            elif len(excluded_attrs) > 1:
                mib_upload_list = f"(UINT16)~({' | '.join(excluded_attrs)})"
            else:
                # Fallback to hex format
                excluded_mask = (~masks['tableAttrMask']) & 0xFFFF
                mib_upload_list = f"(UINT16)0x{excluded_mask:04X}"
    else:
        # Rule 4: Default - all attributes
        mib_upload_list = "OMCI_ME_ATTRIB_ALL"

    # Calculate mibUploadBcAttriList:
    # - If mibUploadBcAttribMask is explicitly defined in JSON, use it directly
    # - Otherwise, default to 0xFFFF (OMCI_ME_ATTRIB_BC) which is ANDed with actual attribute mask
    #   For example: ME with 2 attributes has mask 0xC000, result = 0xFFFF & 0xC000 = 0xC000
    if "mibUploadBcAttribMask" in me:
        # Explicit mask provided in JSON (as hex string like "0xF000")
        explicit_mask = me["mibUploadBcAttribMask"]
        if isinstance(explicit_mask, str):
            # Hex string format (e.g., "0xF000")
            mib_upload_bc = explicit_mask
        else:
            # Legacy integer format (for backward compatibility)
            mib_upload_bc = f"0x{explicit_mask:04X}"
    else:
        # Default: OMCI_ME_ATTRIB_BC (0xFFFF)
        mib_upload_bc = "OMCI_ME_ATTRIB_BC"

    table_attr_mask = f"0x{masks['tableAttrMask']:04X}"
    ro_attr_mask = f"0x{masks['roAttrMask']:04X}"
    supported_mask = f"0x{masks['supportedMask']:04X}"
    optional_mask = f"0x{masks['optionalMask']:04X}"

    lines = [
        f"  [{array_index}] = {{.name = \"{name}\",  /* ME class: {me_class} */",
        f"           .mdmOid = {mdm_oid},",
        f"           .parentMdmOid = {parent_mdm_oid},",
        f"           .flags = {flags_expr},",
        f"           .includedInMibUpload = {included_in_mib_c},",
        f"           .setByCreateMask = {set_by_create},",
        f"           .mibUploadAttributeList = {mib_upload_list},",
        f"           .mibUploadBcAttriList = {mib_upload_bc},",
        f"           .tableAttrMask = {table_attr_mask},",
        f"           .roAttrMask = {ro_attr_mask},",
        f"           .supportedMask = {supported_mask},",
        f"           .optionalMask = {optional_mask}}},"
    ]

    return "\\\n".join(lines)


def generate_table_attr_info(me: Dict[str, Any]) -> List[Dict[str, Any]]:
    """Generate C code for table attribute info entries.

    Args:
        me: Managed Entity dictionary from JSON

    Returns:
        List of table attribute entry dictionaries
    """
    me_class = me["meClass"]
    name = me["name"]
    attributes = me.get("attributes", [])

    entries = []
    me_oid = me_name_to_mdmoid(get_me_code_name(me))

    for idx, attr in enumerate(attributes):
        if idx >= MAX_OMCI_ATTRIBUTES:
            break
        # Generate for all table attributes regardless of supported flag
        if (attr.get("isTable") and
            attr.get("tableObject")):
            # JSON index 0 = first attribute = OMCI_ME_ATTRIB_1 in C
            attr_mask = OMCI_ME_ATTRIB_MASKS.get(idx, 0)
            attr_size = attr.get("size", 0)
            table_attr_name = attr["name"]
            # Create table object structure for MDMOID generation
            tbl_obj = {"tableObject": attr.get("tableObject", {})}
            table_oid = table_object_to_mdmoid(tbl_obj)
            entries.append({
                "meOid": me_oid,
                "attrMask": f"OMCI_ME_ATTRIB_{idx + 1}",
                "attrSize": attr_size,
                "attrOid": table_oid,
                "comment": f"{name} - {table_attr_name}"
            })

    return entries

# ============================================================================
# Schema Data Structures Generation Functions
# ============================================================================

# JSON type string to C OmciAttrType constant name mapping
# Maps directly from JSON schema types to C enum constant names
# This avoids hardcoding enum values that must match omcimib_dts.h
JSON_TYPE_TO_OMCI_ATTR_TYPE_NAME = {
    "string": "OMCI_ATTR_TYPE_STRING",
    "int": "OMCI_ATTR_TYPE_SINT",
    "unsignedInt": "OMCI_ATTR_TYPE_UINT",
    "boolean": "OMCI_ATTR_TYPE_BOOLEAN",
    "hexBinary": "OMCI_ATTR_TYPE_HEXBINARY",
    "unsignedLong": "OMCI_ATTR_TYPE_UINT64",
}

def map_json_type_to_omci_attr_type_name(json_type: str) -> str:
    """Map JSON type string to C OmciAttrType constant name.

    Args:
        json_type: Type string from JSON (e.g., "unsignedInt", "boolean")

    Returns:
        C constant name string (e.g., "OMCI_ATTR_TYPE_UINT")
    """
    return JSON_TYPE_TO_OMCI_ATTR_TYPE_NAME.get(json_type, "OMCI_ATTR_TYPE_STRING")

def calculate_attr_size(_oid_mdmoid: str, size_from_json: int) -> int:
    """Get attribute size from JSON (which comes from G.988 specification).

    Args:
        _oid_mdmoid: ME OID (unused, kept for call-site compatibility)
        size_from_json: Size field from JSON (from G.988 spec)

    Returns:
        Attribute size in bytes
    """
    return size_from_json

def calculate_offset_in_me(attributes_with_sizes: List[Dict[str, Any]]) -> List[int]:
    """Calculate offsetInMe for each attribute (cumulative attrSize).

    Args:
        attributes_with_sizes: List of attribute dicts with attrSize field

    Returns:
        List of offset values (one per attribute)
    """
    offsets = []
    offset = 0

    for attr in attributes_with_sizes:
        offsets.append(offset)
        offset += attr['attrSize']

    return offsets

def prepare_attributes_for_schema(me: Dict[str, Any]) -> List[Dict[str, Any]]:
    """
    Prepare attributes with all calculated fields for schema generation.
    Returns list of attribute dicts with: omciTypeName, attrSize, offsetInMe

    IMPORTANT: ManagedEntityId Injection
    =====================================
    The JSON schema does NOT include ManagedEntityId as an explicit attribute,
    but it is ALWAYS present as the first attribute in every OMCI ME.

    This function automatically injects ManagedEntityId with these properties:
    - Type: unsignedInt (OMCI_ATTR_TYPE_UINT)
    - OMCI ME size (attrSize): 2 bytes (UINT16)
    - Storage size: 4 bytes (UINT32) - stored like all UINT types
    - Access: ReadOnly
    - Position: First attribute (index 0)

    After injection, the attributes list becomes:
    [ManagedEntityId, attr1, attr2, ...] with correct offsets calculated.

    NOTE: offsetInObject is NOT calculated here - it is calculated at C compile time
    in omci_schema_init.c to ensure correct pointer sizes for 32-bit vs 64-bit builds.
    """
    oid_mdmoid = me_name_to_mdmoid(get_me_code_name(me))
    attributes = me.get("attributes", [])

    # Step 0: Inject ManagedEntityId as first attribute (always present in OMCI MEs)
    # This is required because JSON schema omits ManagedEntityId, but C struct needs it
    managed_entity_id_attr = {
        "name": "ManagedEntityId",
        "type": "unsignedInt",      # Maps to OMCI_ATTR_TYPE_UINT
        "size": 2,                  # OMCI ME format: 2 bytes (UINT16)
        "maxValue": 65535,          # Maximum value for UINT16
        "minValue": 0,
        "defaultValue": "0",
        "supportLevel": "ReadOnly",  # ManagedEntityId is always read-only
        "mo": "mandatory",
    }
    # Prepend ManagedEntityId to attributes list
    attributes = [managed_entity_id_attr] + attributes

    # Step 1: Map types and get attrSize from JSON (G.988 spec)
    attrs_with_sizes = []
    for attr in attributes:
        json_type = attr.get("type", "string")
        omci_type_name = map_json_type_to_omci_attr_type_name(json_type)
        size_from_json = attr.get("size", 0)

        # Get attribute size from JSON (comes from G.988 specification)
        attr_size = calculate_attr_size(oid_mdmoid, size_from_json)

        attrs_with_sizes.append({
            **attr,  # Keep all original fields
            "omciTypeName": omci_type_name,
            "attrSize": attr_size,
        })

    # Step 2: Calculate offsetInMe (OMCI ME attribute offset)
    offsets_in_me = calculate_offset_in_me(attrs_with_sizes)
    for i, offset in enumerate(offsets_in_me):
        attrs_with_sizes[i]["offsetInMe"] = offset

    # Step 3: offsetInObject is NOT calculated here - set to 0 as placeholder
    # It will be calculated at C compile time in omci_schema_init.c
    for i in range(len(attrs_with_sizes)):
        attrs_with_sizes[i]["offsetInObject"] = 0  # Placeholder - calculated at C compile time

    return attrs_with_sizes

def generate_schema_data_h(mes: List[Dict[str, Any]], output_file: str, profile_map: Dict[str, str]) -> None:
    """Generate omci_schema_data.h header file with profile-based conditional compilation.

    Args:
        mes: List of Managed Entity dictionaries
        output_file: Path to output header file
        profile_map: Maps profile name -> compilation flag
            (e.g., "X_ITU_ORG_VOICE_1" -> "DMP_X_ITU_ORG_VOICE_1")

    Raises:
        IOError: If file cannot be written
    """
    # Group MEs by profile
    groups = group_by_profile(mes, profile_map)

    # Extract table objects for each group
    table_objects_by_profile = {}
    for profile_name, profile_mes in groups.items():
        table_objects_by_profile[profile_name] = extract_table_objects(profile_mes)

    with open(output_file, 'w', encoding='utf-8') as f:
        f.write("#ifndef __OMCI_SCHEMA_DATA_H__\n")
        f.write("#define __OMCI_SCHEMA_DATA_H__\n\n")
        f.write("/* Auto-generated from JSON schema - DO NOT EDIT */\n")
        f.write("/* This file is automatically generated - manual edits will be lost */\n\n")
        f.write('#include "omcimib_dts.h"\n')
        f.write('#include "omci_objectid.h"\n\n')

        f.write("/* Auto-generated schema data structures */\n")
        f.write("/* NOTE: Both tables are NOT const (modified at runtime): */\n")
        f.write("/*       - omciObjectInfoTable: objSize calculated at runtime */\n")
        f.write("/*       - omciParamInfoTable: offsetInObject calculated at runtime */\n\n")

        # Generate conditional counts for each profile
        f.write("/* Conditional object counts based on compilation flags */\n")

        # CORE profile (always compiled)
        core_mes = groups.get("CORE", [])
        core_table_objs = table_objects_by_profile.get("CORE", [])
        core_obj_count = len(core_mes) + len(core_table_objs)
        core_param_count = (
            sum(len(me.get("attributes", [])) + 1 for me in core_mes) + len(core_table_objs) * 2
        )

        f.write(f"#define OMCI_SCHEMA_OBJECT_COUNT_BASE {core_obj_count}\n")
        f.write(f"#define OMCI_SCHEMA_PARAM_COUNT_BASE {core_param_count}\n")
        if core_table_objs:
            f.write(f"#define OMCI_SCHEMA_TABLE_OBJECT_COUNT_BASE {len(core_table_objs)}\n")
        else:
            f.write(f"#define OMCI_SCHEMA_TABLE_OBJECT_COUNT_BASE 0\n")
        f.write("\n")

        # Profile-specific counts
        for profile_name in sorted(groups.keys()):
            if profile_name == "CORE":
                continue

            flag = profile_map.get(profile_name, {}).get("flag", f"DMP_{profile_name}")
            profile_mes = groups[profile_name]
            profile_table_objs = table_objects_by_profile[profile_name]

            profile_obj_count = len(profile_mes) + len(profile_table_objs)
            profile_param_count = (
                sum(len(me.get("attributes", [])) + 1 for me in profile_mes) +
                len(profile_table_objs) * 2
            )

            f.write(f"#ifdef {flag}\n")
            f.write(f"#define OMCI_SCHEMA_OBJECT_COUNT_{profile_name.upper()} {profile_obj_count}\n")
            f.write(f"#define OMCI_SCHEMA_PARAM_COUNT_{profile_name.upper()} {profile_param_count}\n")
            if profile_table_objs:
                f.write(
                f"#define OMCI_SCHEMA_TABLE_OBJECT_COUNT_{profile_name.upper()} "
                f"{len(profile_table_objs)}\n"
            )
            else:
                f.write(
                f"#define OMCI_SCHEMA_TABLE_OBJECT_COUNT_{profile_name.upper()} 0\n"
            )
            f.write("#else\n")
            f.write(f"#define OMCI_SCHEMA_OBJECT_COUNT_{profile_name.upper()} 0\n")
            f.write(f"#define OMCI_SCHEMA_PARAM_COUNT_{profile_name.upper()} 0\n")
            f.write(
                f"#define OMCI_SCHEMA_TABLE_OBJECT_COUNT_{profile_name.upper()} 0\n"
            )
            f.write("#endif\n\n")

        # Total counts (sum of base + all profiles)
        f.write("/* Total counts (sum of base + all enabled profiles) */\n")
        f.write("#define OMCI_SCHEMA_OBJECT_COUNT (OMCI_SCHEMA_OBJECT_COUNT_BASE")
        for profile_name in sorted(groups.keys()):
            if profile_name != "CORE":
                f.write(f" + OMCI_SCHEMA_OBJECT_COUNT_{profile_name.upper()}")
        f.write(")\n")

        f.write("#define OMCI_SCHEMA_PARAM_COUNT (OMCI_SCHEMA_PARAM_COUNT_BASE")
        for profile_name in sorted(groups.keys()):
            if profile_name != "CORE":
                f.write(f" + OMCI_SCHEMA_PARAM_COUNT_{profile_name.upper()}")
        f.write(")\n")

        f.write("#define OMCI_SCHEMA_TABLE_OBJECT_COUNT (OMCI_SCHEMA_TABLE_OBJECT_COUNT_BASE")
        for profile_name in sorted(groups.keys()):
            if profile_name != "CORE":
                f.write(f" + OMCI_SCHEMA_TABLE_OBJECT_COUNT_{profile_name.upper()}")
        f.write(")\n\n")

        # Array declarations
        f.write("extern OmciObjectInfo_t omciObjectInfoTable[OMCI_SCHEMA_OBJECT_COUNT];\n")
        f.write("extern OmciParamInfo_t omciParamInfoTable[OMCI_SCHEMA_PARAM_COUNT];\n")
        f.write("extern const char *omciDefaultValueStrings[];\n")
        f.write(
            "extern OmciTableObjectInfo_t omciTableObjectInfoTable[OMCI_SCHEMA_TABLE_OBJECT_COUNT];\n"
        )
        f.write("\n")

        # Calculate totals for summary comment
        total_mes = len(mes)
        total_table_objs = sum(len(objs) for objs in table_objects_by_profile.values())

        # Summary comment
        f.write(
            f"/* Total: {total_mes} parent MEs, {total_table_objs} table objects "
            f"(when all profiles enabled) */\n"
        )
        f.write(f"/* CORE: {len(core_mes)} parent MEs, {len(core_table_objs)} table objects */\n")
        for profile_name in sorted(groups.keys()):
            if profile_name != "CORE":
                profile_mes = groups[profile_name]
                profile_table_objs = table_objects_by_profile[profile_name]
                f.write(
                    f"/* {profile_name}: {len(profile_mes)} parent MEs, "
                    f"{len(profile_table_objs)} table objects */\n"
                )
        f.write("\n")

        f.write("#endif /* __OMCI_SCHEMA_DATA_H__ */\n")

    logger.info(f"Generated {output_file}")
    logger.info(f"  CORE: {len(core_mes)} parent MEs + {len(core_table_objs)} table objects")
    for profile_name in sorted(groups.keys()):
        if profile_name != "CORE":
            profile_mes = groups[profile_name]
            profile_table_objs = table_objects_by_profile[profile_name]
            logger.info(
                f"  {profile_name}: {len(profile_mes)} parent MEs + "
                f"{len(profile_table_objs)} table objects"
            )

# ============================================================================
# OMCI ObjectID Header Generation Functions
# ============================================================================

def group_mes_by_category(
    mes: List[Dict[str, Any]], category_order: Optional[List[str]] = None
) -> Dict[str, List[Dict[str, Any]]]:
    """Group MEs by their category, optionally in a config-driven order.

    Category order is taken from config (categoryOrder / categoryOrderAppend).
    If category_order is provided, categories are iterated in that order; any
    category present in the data but not in the list is appended at the end.
    If category_order is None or empty, insertion order (first appearance) is used.

    Args:
        mes: List of Managed Entity dictionaries
        category_order: Optional list of category names in desired order (from config)

    Returns:
        OrderedDict mapping category name to list of MEs in that category
    """
    grouped = OrderedDict()

    for me in mes:
        category = me.get("category", "")
        if category:
            if category not in grouped:
                grouped[category] = []
            grouped[category].append(me)

    if not category_order:
        return grouped

    # Reorder to match config category order; any category not in list goes at end
    ordered = OrderedDict()
    for cat in category_order:
        if cat in grouped:
            ordered[cat] = grouped[cat]
    for cat, category_mes in grouped.items():
        if cat not in ordered:
            ordered[cat] = category_mes

    return ordered


def ordered_mes_by_category(profile_mes: List[Dict[str, Any]],
                             category_order: Optional[List[str]] = None) -> List[Dict[str, Any]]:
    """Return MEs for a profile ordered by category_order (config categoryOrder).

    Used so omciObjectInfoTable and related arrays are emitted in category order.

    Args:
        profile_mes: List of ME dicts for one profile
        category_order: Optional list of category names in desired order (from config)

    Returns:
        List of same MEs in category order; if category_order is empty, returns profile_mes unchanged.
    """
    if not category_order:
        return profile_mes
    grouped = group_mes_by_category(profile_mes, category_order)
    return [me for _cat, mes in grouped.items() for me in mes]


def generate_oid_map(mes: List[Dict[str, Any]], base_oid: int,
                     profile_oid_map: Dict[str, int],
                     category_order: Optional[List[str]] = None) -> Dict[str, int]:
    """
    Pre-compute all OID assignments for categories, MEs, and table objects.
    This ensures consistent OID values across all generated headers.

    Args:
        mes: List of Managed Entity dictionaries
        base_oid: Base OID for core profiles (MDMOID_ITU_T_ORG)
        profile_oid_map: Mapping of profile name -> baseOid for OID allocation

    Returns:
        Dictionary mapping entity keys to OID values:
        - 'ITU_T_ORG' -> 2100
        - 'G_988' -> 2101
        - 'category:EquipmentManagement' -> 2102
        - 'me:OnuG' -> 2103
        - 'table:OnuRemoteDebug.ReplyTable' -> 2115
    """
    oid_map = {}
    # Use one OID counter per base_oid value so profiles sharing the same base (e.g. CORE and
    # X_ITU_ORG_VOICE_1 both 2100) get a single sequential range and never reuse OIDs.
    base_oid_to_current = {}

    def current_for_profile(profile_name):
        profile_base = profile_oid_map.get(profile_name, base_oid)
        if profile_base not in base_oid_to_current:
            base_oid_to_current[profile_base] = profile_base + 2  # Skip ITU_T_ORG and G_988
        return profile_base

    # Fixed OIDs
    oid_map['ITU_T_ORG'] = base_oid
    oid_map['G_988'] = base_oid + 1

    # Group MEs by category in config-driven order (or first-appearance order if no config order)
    grouped_mes = group_mes_by_category(mes, category_order)
    table_objects = extract_table_objects(mes)
    seen_table_mdmoids = set()

    # Allocate categories, MEs, and table objects inline (table right after parent ME)
    for category, category_mes in grouped_mes.items():
        # Get profile from first ME in category
        profile = category_mes[0].get("profile", "CORE")
        profile_base = current_for_profile(profile)
        current = base_oid_to_current[profile_base]

        # Allocate category OID
        oid_map[f'category:{category}'] = current
        base_oid_to_current[profile_base] = current + 1

        # Allocate each ME then its table objects (order of appearance = JSON file order)
        for me in category_mes:
            me_name = me["name"]
            current = base_oid_to_current[profile_base]
            oid_map[f'me:{me_name}'] = current
            base_oid_to_current[profile_base] = current + 1

            for tbl_obj in get_table_objects_for_me(me, table_objects):
                table_mdmoid = table_object_to_mdmoid(tbl_obj)
                if table_mdmoid in seen_table_mdmoids:
                    continue
                seen_table_mdmoids.add(table_mdmoid)
                table_attr_name = tbl_obj["tableAttrName"]
                table_key = f'table:{me_name}.{table_attr_name}'
                current = base_oid_to_current[profile_base]
                oid_map[table_key] = current
                base_oid_to_current[profile_base] = current + 1

    return oid_map


def generate_omci_objectid_h(mes: List[Dict[str, Any]], output_file: str, oid_map: Dict[str, int],
                             category_order: Optional[List[str]] = None) -> None:
    """Generate omci_objectid.h header file with MDMOID constants.

    Uses pre-computed OID map to ensure consistency with other generated headers.

    Args:
        mes: List of Managed Entity dictionaries
        output_file: Path to output header file
        oid_map: Pre-computed OID mapping (from generate_oid_map)
        category_order: Optional category order from config (must match generate_oid_map)

    Raises:
        IOError: If file cannot be written
    """
    # Extract table objects
    table_objects = extract_table_objects(mes)

    with open(output_file, 'w', encoding='utf-8') as f:
        f.write("#ifndef __OMCI_OBJECTID_H__\n")
        f.write("#define __OMCI_OBJECTID_H__\n\n\n")
        f.write("/*\n")
        f.write(" * This file is automatically generated from the JSON schema.\n")
        f.write(" * Do not modify this file directly - You will lose all your changes the\n")
        f.write(" * next time this file is generated!\n")
        f.write(" */\n\n\n")
        f.write("/*!\\file omci_objectid.h \n")
        f.write(" * \\brief Automatically generated header file omci_objectid.h\n")
        f.write(" */\n\n\n")

        # Fixed parent OIDs from pre-computed map
        f.write(f"/*! \\brief {PATH_PREFIX}. */\n")
        f.write(f"#define MDMOID_ITU_T_ORG  {oid_map['ITU_T_ORG']}\n\n")

        f.write(f"/*! \\brief {PATH_PREFIX}.G_988. */\n")
        f.write(f"#define MDMOID_G_988  {oid_map['G_988']}\n\n")

        # Generate category and ME MDMOIDs inline (config-driven category order)
        grouped_mes = group_mes_by_category(mes, category_order)
        max_oid = oid_map['G_988']

        for category, category_mes in grouped_mes.items():
            # Category MDMOID from pre-computed map
            category_oid = oid_map[f'category:{category}']
            parent_mdmoid = parent_name_to_mdmoid(category)

            f.write(f"/*! \\brief {PATH_PREFIX}.G_988.{category}. */\n")
            f.write(f"#define {parent_mdmoid}  {category_oid}\n\n")
            max_oid = max(max_oid, category_oid)

            # ME MDMOIDs and their table objects inline
            seen_table_mdmoids = set()
            for me in category_mes:
                me_name = me["name"]
                me_oid = oid_map[f'me:{me_name}']
                mdmoid = me_name_to_mdmoid(get_me_code_name(me))

                f.write(f"/*! \\brief {PATH_PREFIX}.G_988.{category}.{me_name}.{{i}}. */\n")
                f.write(f"#define {mdmoid}  {me_oid}\n\n")
                max_oid = max(max_oid, me_oid)

                for tbl_obj in get_table_objects_for_me(me, table_objects):
                    table_mdmoid = table_object_to_mdmoid(tbl_obj)
                    if table_mdmoid in seen_table_mdmoids:
                        continue
                    seen_table_mdmoids.add(table_mdmoid)
                    table_attr_name = tbl_obj["tableAttrName"]
                    table_key = f'table:{me_name}.{table_attr_name}'
                    table_oid = oid_map[table_key]
                    path = generate_table_object_path(me_name, table_attr_name)

                    f.write(f"/*! \\brief {PATH_PREFIX}.G_988.{category}.{path} */\n")
                    f.write(f"#define {table_mdmoid}  {table_oid}\n\n")
                    max_oid = max(max_oid, table_oid)

        # Add OMCI_MAX_OID constant
        f.write("/*! \\brief maximum OID value */\n")
        f.write(f"#define OMCI_MAX_OID {max_oid}\n\n")

        f.write("#endif /* __OMCI_OBJECTID_H__ */\n")

    # Count categories from OID map
    num_categories = sum(1 for key in oid_map.keys() if key.startswith('category:'))
    num_mes = sum(1 for key in oid_map.keys() if key.startswith('me:'))
    num_tables = sum(1 for key in oid_map.keys() if key.startswith('table:'))

    logger.info(f"Generated {output_file}")
    logger.info(f"  Parent categories: {num_categories}")
    logger.info(f"  MEs: {num_mes}")
    logger.info(f"  Table objects: {num_tables}")

# ============================================================================
# OMCI Object Struct Header Generation Functions
# ============================================================================

# JSON type to C type mapping for struct fields
JSON_TYPE_TO_C_TYPE = {
    "string": "char*",
    "int": "SINT32",
    "unsignedInt": "UINT32",
    "boolean": "UBOOL8",
    "hexBinary": "HEXBINARY",
    "unsignedLong": "UINT64",
}

def json_type_to_c_type(json_type: str) -> str:
    """Map JSON type to C struct field type.

    Args:
        json_type: Type string from JSON (e.g., "unsignedInt", "boolean")

    Returns:
        C type string (e.g., "UINT32", "UBOOL8")
    """
    return JSON_TYPE_TO_C_TYPE.get(json_type, "char*")

def me_name_to_struct_name(me_name: str) -> str:
    """Convert ME name to C struct name (ObjectName + "Object").

    Some MEs have special shortened struct names for backward compatibility.

    Args:
        me_name: Managed Entity name from JSON schema

    Returns:
        C struct name (e.g., "OnuDataObject", "DynamicPowerMgmtObject")
    """
    # Short/abbreviated names are supplied via optional "shortName" in JSON (see get_me_code_name).

    # Default: ME name + "Object"
    return me_name + "Object"

def attr_name_to_field_name(attr_name: str) -> str:
    """Convert attribute name to C struct field name.

    Handles special cases:
    - All-uppercase acronyms (CIR, PIR, CBS, PBS, etc.) are preserved as-is
    - PascalCase names get first letter lowercased (ManagedEntityId -> managedEntityId)

    Args:
        attr_name: Attribute name from JSON schema (e.g., "CIR", "ManagedEntityId")

    Returns:
        C struct field name (e.g., "CIR", "managedEntityId")
    """
    if not attr_name:
        return attr_name

    # Check if the entire name is uppercase (acronym like CIR, PIR, CBS, PBS)
    if attr_name.isupper():
        return attr_name

    # Check if first 2+ chars are uppercase followed by lowercase (like "PIRValue")
    # In this case, keep the acronym part uppercase
    if len(attr_name) >= 2 and attr_name[0].isupper() and attr_name[1].isupper():
        # Find where the acronym ends (when we hit lowercase or end of string)
        acronym_end = 2
        while acronym_end < len(attr_name) and attr_name[acronym_end].isupper():
            acronym_end += 1

        # If the entire string is uppercase, return as-is
        if acronym_end == len(attr_name):
            return attr_name

        # If acronym is followed by lowercase, keep acronym uppercase
        # e.g., "PIRValue" -> "PIRValue", "CIRThreshold" -> "CIRThreshold"
        if acronym_end < len(attr_name) and attr_name[acronym_end].islower():
            return attr_name

        # If acronym is followed by another uppercase (like "PIRMax"),
        # move back one char to handle it properly (PIR + Max -> PIRMax)
        if acronym_end > 2 and acronym_end < len(attr_name):
            acronym_end -= 1
            return attr_name[:acronym_end] + attr_name[acronym_end].lower() + attr_name[acronym_end+1:]

    # Default: Convert first char to lowercase (PascalCase -> camelCase)
    return attr_name[0].lower() + attr_name[1:]

def generate_omci_object_h(mes: List[Dict[str, Any]], output_file: str, oid_map: Dict[str, int],
                           category_order: Optional[List[str]] = None) -> None:
    """Generate omci_object.h header file with C struct definitions.

    Uses pre-computed OID map to ensure OID comments match omci_objectid.h.

    Args:
        mes: List of Managed Entity dictionaries
        output_file: Path to output header file
        oid_map: Pre-computed OID mapping (from generate_oid_map)
        category_order: Optional category order from config (must match generate_oid_map)

    Raises:
        IOError: If file cannot be written
    """
    # Extract table objects
    table_objects = extract_table_objects(mes)

    with open(output_file, 'w', encoding='utf-8') as f:
        f.write("#ifndef __OMCI_OBJECT_H__\n")
        f.write("#define __OMCI_OBJECT_H__\n\n\n")
        f.write("/*\n")
        f.write(" * This file is automatically generated from the JSON schema.\n")
        f.write(" * Do not modify this file directly - You will lose all your changes the\n")
        f.write(" * next time this file is generated!\n")
        f.write(" */\n\n\n")
        f.write("/*!\\file omci_object.h \n")
        f.write(" * \\brief Automatically generated header file omci_object.h\n")
        f.write(" */\n\n\n")
        f.write('#include "os_defs.h"\n\n')

        # Fixed parent structs with OIDs from map
        f.write("/*! \\brief Obj struct for InternetGatewayDevice.\n")
        f.write(" *\n")
        f.write(f" * MDMOID_FAKE_PARENT {FAKE_PARENT_OID}\n")
        f.write(" */\n")
        f.write("typedef struct\n")
        f.write("{\n")
        f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")
        f.write("} FakeParentObject;\n\n")
        f.write("/*! \\brief _FakeParentObject is used internally to represent FakeParentObject */\n")
        f.write("typedef FakeParentObject _FakeParentObject;\n\n\n\n")

        f.write(f"/*! \\brief Obj struct for {PATH_PREFIX}.\n")
        f.write(" *\n")
        f.write(f" * MDMOID_ITU_T_ORG {oid_map['ITU_T_ORG']}\n")
        f.write(" */\n")
        f.write("typedef struct\n")
        f.write("{\n")
        f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")
        f.write("} ItuTOrgObject;\n\n")
        f.write("/*! \\brief _ItuTOrgObject is used internally to represent ItuTOrgObject */\n")
        f.write("typedef ItuTOrgObject _ItuTOrgObject;\n\n\n\n")

        f.write(f"/*! \\brief Obj struct for {PATH_PREFIX}.G_988.\n")
        f.write(" *\n")
        f.write(f" * MDMOID_G_988 {oid_map['G_988']}\n")
        f.write(" */\n")
        f.write("typedef struct\n")
        f.write("{\n")
        f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")
        f.write("} G_988Object;\n\n")
        f.write("/*! \\brief _G_988Object is used internally to represent G_988Object */\n")
        f.write("typedef G_988Object _G_988Object;\n\n\n\n")

        # Generate category and ME structs inline (config-driven category order)
        grouped_mes = group_mes_by_category(mes, category_order)

        for category, category_mes in grouped_mes.items():
            # Category struct with OID from map
            category_oid = oid_map[f'category:{category}']
            parent_mdmoid = parent_name_to_mdmoid(category)

            f.write(f"/*! \\brief Obj struct for {PATH_PREFIX}.G_988.{category}.\n")
            f.write(" *\n")
            f.write(f" * {parent_mdmoid} {category_oid}\n")
            f.write(" */\n")
            f.write("typedef struct\n")
            f.write("{\n")
            f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")
            f.write(f"}} {category}Object;\n\n")
            f.write(f"/*! \\brief _{category}Object is used internally to represent {category}Object */\n")
            f.write(f"typedef {category}Object _{category}Object;\n\n\n\n")

            # ME structs immediately after their category (matching objectid.h order)
            for me in category_mes:
                me_name = me["name"]
                code_name = get_me_code_name(me)
                me_class = me["meClass"]
                me_oid = oid_map[f'me:{me_name}']
                mdmoid = me_name_to_mdmoid(code_name)
                struct_name = me_name_to_struct_name(code_name)
                attributes = me.get("attributes", [])

                f.write(f"/*! \\brief Obj struct for {PATH_PREFIX}.G_988.{category}.{me_name}.{{i}}.\n")
                f.write(" *\n")
                f.write(f" * {mdmoid} {me_oid}\n")
                f.write(" */\n")
                f.write("typedef struct\n")
                f.write("{\n")
                f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")

                # Add ManagedEntityId (always first attribute)
                f.write("    UINT32    managedEntityId;\t/**< ManagedEntityId */\n")

                # Add all other attributes
                for attr in attributes:
                    attr_name = attr["name"]
                    # Convert attribute name to field name (handles acronyms properly)
                    field_name = attr_name_to_field_name(attr_name)
                    json_type = attr.get("type", "string")
                    c_type = json_type_to_c_type(json_type)

                    f.write(f"    {c_type}    {field_name};\t/**< {attr_name} */\n")

                f.write(f"}} {struct_name};\n\n")
                f.write(f"/*! \\brief _{struct_name} is used internally to represent {struct_name} */\n")
                f.write(f"typedef {struct_name} _{struct_name};\n\n\n\n")

        # Generate table object structs
        if table_objects:
            f.write("/* Table Object Structs */\n\n")
            seen_table_mdmoids = set()

            for tbl_obj in sorted(table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
                table_obj_def = tbl_obj["tableObject"]
                table_attr_name = tbl_obj["tableAttrName"]
                parent_me_name = tbl_obj["parentMeName"]
                parent_category = tbl_obj["parentCategory"]
                parent_attr = tbl_obj["parentAttr"]
                entry_attr_name = table_obj_def["entryAttributeName"]

                table_mdmoid = table_object_to_mdmoid(tbl_obj)
                table_struct_name = table_obj_def["name"]
                path = generate_table_object_path(parent_me_name, table_attr_name)

                # Avoid duplicate table objects
                if table_mdmoid in seen_table_mdmoids:
                    continue
                seen_table_mdmoids.add(table_mdmoid)

                # Table OID from pre-computed map
                table_key = f'table:{parent_me_name}.{table_attr_name}'
                table_oid = oid_map[table_key]

                f.write(
                    f"/*! \\brief Obj struct for "
                    f"{PATH_PREFIX}.G_988.{parent_category}.{path}\n"
                )
                f.write(" *\n")
                f.write(f" * {table_mdmoid} {table_oid}\n")
                f.write(" */\n")
                f.write("typedef struct\n")
                f.write("{\n")
                f.write("    MdmObjectId _oid;\t/**< for internal use only */\n")
                f.write("    UINT32    managedEntityId;\t/**< ManagedEntityId */\n")

                # Add entry attribute (inherit type from parent table attribute)
                field_name = attr_name_to_field_name(entry_attr_name)
                json_type = parent_attr.get("type", "hexBinary")
                c_type = json_type_to_c_type(json_type)

                f.write(f"    {c_type}    {field_name};\t/**< {entry_attr_name} */\n")
                f.write(f"}} {table_struct_name};\n\n")
                f.write(
                    f"/*! \\brief _{table_struct_name} is used internally to represent "
                    f"{table_struct_name} */\n"
                )
                f.write(f"typedef {table_struct_name} _{table_struct_name};\n\n\n\n")

        f.write("#endif /* __OMCI_OBJECT_H__ */\n")

    # Count entities from OID map
    num_categories = sum(1 for key in oid_map.keys() if key.startswith('category:'))
    num_mes = sum(1 for key in oid_map.keys() if key.startswith('me:'))
    num_tables = sum(1 for key in oid_map.keys() if key.startswith('table:'))

    logger.info(f"Generated {output_file}")
    logger.info(f"  Parent categories: {num_categories}")
    logger.info(f"  MEs: {num_mes}")
    logger.info(f"  Table objects: {num_tables}")

# ============================================================================
# Schema Data Structures Generation Functions
# ============================================================================

def write_default_value_literals(
    f,
    mes_prepared: List[Dict[str, Any]],
    default_value_map: Dict,
    comment: str = ""
) -> None:
    """Write default value string literals for ME attributes.

    Args:
        f: File object to write to
        mes_prepared: List of prepared ME dictionaries with attrs_prepared
        default_value_map: Dictionary to populate with (me_name, attr_name) -> var_name mappings
        comment: Optional comment to write before the section
    """
    if comment:
        f.write(f"{comment}\n")

    for me_prep in mes_prepared:
        me_name = me_prep["name"]
        attrs_prepared = me_prep["attrs_prepared"]

        for attr in attrs_prepared:
            attr_name = attr["name"]
            default_val = attr.get("defaultValue")
            is_string = attr.get("type") == "string"

            # JSON "defaultValue": null for string => emit NULL in C
            if default_val is None and is_string:
                default_value_map[(me_name, attr_name)] = DEFAULT_PTR_NULL
                continue

            default_val = default_val if default_val is not None else ""
            var_name = sanitize_c_identifier(f"defaultValue_{me_name}_{attr_name}")
            default_value_map[(me_name, attr_name)] = var_name

            if default_val:
                escaped_val = escape_c_string(default_val)
                f.write(f'static const char {var_name}[] = "{escaped_val}";\n')
            else:
                f.write(f'static const char {var_name}[] = "";  /* Empty default */\n')

def write_table_default_value_literals(
    f,
    table_objects: List[Dict],
    table_default_map: Dict,
    comment: str = ""
) -> None:
    """Write default value string literals for table object entry attributes.

    Args:
        f: File object to write to
        table_objects: List of table object dictionaries
        table_default_map: Dictionary to populate with
            (parent_me_name, table_attr_name, entry_attr_name) -> var_name mappings
        comment: Optional comment to write before the section
    """
    if not table_objects:
        return

    if comment:
        f.write(f"{comment}\n")

    for tbl_obj in sorted(table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
        table_obj_def = tbl_obj["tableObject"]
        table_attr_name = tbl_obj["tableAttrName"]
        entry_attr_name = table_obj_def["entryAttributeName"]
        parent_attr = tbl_obj["parentAttr"]
        parent_me_name = tbl_obj["parentMeName"]

        default_val = parent_attr.get("defaultValue")
        is_string = parent_attr.get("type") == "string"
        if default_val is None and is_string:
            table_default_map[(parent_me_name, table_attr_name, entry_attr_name)] = DEFAULT_PTR_NULL
            continue

        default_val = default_val if default_val is not None else ""
        var_name = sanitize_c_identifier(
            f"defaultValue_{parent_me_name}_{table_attr_name}_{entry_attr_name}"
        )
        table_default_map[(parent_me_name, table_attr_name, entry_attr_name)] = var_name

        if default_val:
            escaped_val = escape_c_string(default_val)
            f.write(f'static const char {var_name}[] = "{escaped_val}";\n')
        else:
            f.write(f'static const char {var_name}[] = "";  /* Empty default */\n')

def write_param_info_struct(f, param_name: str, total_params: int, type_name: str, attr_size: int,
                            min_val: int, max_val: int, offset_in_object: int, offset_in_me: int,
                            default_ptr: str, writable: str, is_sensitive: str = "FALSE") -> None:
    """Write a parameter info structure to the file.

    Args:
        f: File object to write to
        param_name: Parameter name
        total_params: Total number of parameters
        type_name: OMCI attribute type name
        attr_size: Attribute size in bytes
        min_val: Minimum value
        max_val: Maximum value
        offset_in_object: Offset in C struct
        offset_in_me: Offset in OMCI ME structure (G.988)
        default_ptr: Pointer to default value string
        writable: "TRUE" or "FALSE"
        is_sensitive: "TRUE" or "FALSE"
    """
    f.write(f"    /* {param_name} */\n")
    f.write(f"    {{\n")
    f.write(f"        .totalParams = {total_params},\n")
    f.write(f'        .paramName = "{param_name}",\n')
    f.write(f"        .type = {type_name},\n")
    f.write(f"        .attrSize = {attr_size},\n")
    f.write(f"        .minVal = {min_val}U,\n")
    f.write(f"        .maxVal = {max_val}U,\n")
    f.write(f"        .offsetInObject = {offset_in_object},\n")
    f.write(f"        .offsetInMe = {offset_in_me},\n")
    if default_ptr == DEFAULT_PTR_NULL:
        f.write(f"        .defaultValue = NULL,\n")
    else:
        f.write(f"        .defaultValue = (char*){default_ptr},\n")
    f.write(f"        .writable = {writable},\n")
    f.write(f"        .bypassDevInfo = FALSE,\n")
    f.write(f"        .isSensitive = {is_sensitive}\n")
    f.write(f"    }},\n\n")

def write_managed_entity_id_param(f) -> None:
    """Write the standard ManagedEntityId parameter structure.

    Args:
        f: File object to write to
    """
    write_param_info_struct(
        f=f,
        param_name="ManagedEntityId",
        total_params=TABLE_OBJECT_TOTAL_PARAMS,
        type_name="OMCI_ATTR_TYPE_UINT",
        attr_size=MANAGED_ENTITY_ID_SIZE,
        min_val=0,
        max_val=MAX_UINT16,
        offset_in_object=0,
        offset_in_me=0,
        default_ptr="defaultValue_OnuG_ManagedEntityId",
        writable="TRUE"
    )

def write_object_info_struct(
    f, oid_mdmoid: str, total_params: int, obj_size: int, me_name: str,
    num_child_nodes: int = 0
) -> None:
    """Write an object info structure to the file.

    Args:
        f: File object to write to
        oid_mdmoid: MDMOID constant name
        total_params: Total number of parameters
        obj_size: Object size in bytes
        me_name: Managed Entity name
        num_child_nodes: Number of child object nodes (for table objects)
    """
    f.write(f"    {{\n")
    f.write(f"        .oid = {oid_mdmoid},\n")
    f.write(f"        .totalParams = {total_params},\n")
    f.write(f"        .objSize = {obj_size},\n")
    f.write(f'        .objectName = "{me_name}",\n')
    f.write(f"        .numChildObjNodes = {num_child_nodes}\n")
    f.write(f"    }},\n\n")

def write_table_object_info_struct(
    f, oid_mdmoid: str, entry_attr_name: str, table_attr_name: str
) -> None:
    """Write a table object info structure to the file.

    Args:
        f: File object to write to
        oid_mdmoid: MDMOID constant name
        entry_attr_name: Entry attribute name
        table_attr_name: Table attribute name
    """
    f.write(f"    {{\n")
    f.write(f"        .oid = {oid_mdmoid},\n")
    f.write(
        f"        .totalParams = {TABLE_OBJECT_TOTAL_PARAMS},  /* ManagedEntityId + "
        f"{entry_attr_name} */\n"
    )
    f.write(f"        .objSize = 0,  /* Calculated at runtime */\n")
    f.write(f'        .objectName = "{table_attr_name}"\n')
    f.write(f"    }},\n\n")

def count_child_nodes_per_me(mes: List[Dict[str, Any]]) -> Dict[str, int]:
    """Count the number of table object children for each parent ME.

    Args:
        mes: List of Managed Entity dictionaries

    Returns:
        Dictionary mapping ME name -> number of table object children
    """
    child_counts = {}

    # Initialize all MEs with 0 children
    for me in mes:
        me_name = me["name"]
        child_counts[me_name] = 0

    # Count table objects for each parent ME
    for me in mes:
        attributes = me.get("attributes", [])
        for attr in attributes:
            if attr.get("tableObject"):
                parent_me_name = me["name"]
                child_counts[parent_me_name] = child_counts.get(parent_me_name, 0) + 1

    return child_counts

def generate_schema_data_c(mes: List[Dict[str, Any]], output_file: str, profile_map: Dict[str, str],
                           category_order: Optional[List[str]] = None) -> None:
    """Generate omci_schema_data.c source file with profile-based conditional compilation.

    NOTE: offsetInObject is set to 0 (placeholder) in the generated data.
    The actual offsetInObject values are calculated at C compile time in
    omci_schema_init.c to ensure correct pointer sizes for 32-bit vs 64-bit builds.

    When category_order is provided (from config categoryOrder), MEs are emitted in
    that order.

    Args:
        mes: List of Managed Entity dictionaries
        output_file: Path to output C source file
        profile_map: Maps profile name -> compilation flag
        category_order: Optional list of category names for ME emission order (from config)

    Raises:
        IOError: If file cannot be written
    """
    # Group MEs by profile
    groups = group_by_profile(mes, profile_map)

    # Count child nodes for each ME
    child_node_counts = count_child_nodes_per_me(mes)

    # Pre-process ALL MEs to prepare attributes (we need all for default values)
    mes_prepared_all = [
        {**me, "attrs_prepared": prepare_attributes_for_schema(me)}
        for me in mes
    ]

    # Group prepared MEs by profile
    groups_prepared = {}
    for profile_name, profile_mes in groups.items():
        groups_prepared[profile_name] = []
        for me in profile_mes:
            # Find the prepared version
            for me_prep in mes_prepared_all:
                if me_prep["meClass"] == me["meClass"]:
                    groups_prepared[profile_name].append(me_prep)
                    break

    # Order MEs by category for emission (dump order matches config categoryOrder)
    ordered_groups_prepared = {
        profile_name: ordered_mes_by_category(profile_mes, category_order or [])
        for profile_name, profile_mes in groups_prepared.items()
    }

    # Global ME list in category order across all profiles (for dump order matching categoryOrder)
    global_me_list = ordered_mes_by_category(mes, category_order or [])
    prepared_by_class = {me_prep["meClass"]: me_prep for me_prep in mes_prepared_all}
    global_me_list_prepared = [prepared_by_class[me["meClass"]] for me in global_me_list]

    with open(output_file, 'w', encoding='utf-8') as f:
        f.write("/* Auto-generated from JSON schema - DO NOT EDIT */\n")
        f.write("/* This file is automatically generated - manual edits will be lost */\n\n")
        f.write('#include "omci_schema_data.h"\n')
        f.write('#include "omci_objectid.h"\n\n')

        # Generate default value string literals (with conditional sections)
        # Emit in global category order so dump order matches categoryOrder across profiles.
        f.write("/* Default value string literals */\n")
        default_value_map = {}  # Map (me_name, attr_name) -> var_name

        current_profile = None
        for me_prep in global_me_list_prepared:
            profile = me_prep.get("profile", "CORE")
            if profile != "CORE":
                flag = profile_map.get(profile, {}).get("flag", f"DMP_{profile}")
                if profile != current_profile:
                    if current_profile is not None:
                        endflag = profile_map.get(current_profile, {}).get(
                            'flag', 'DMP_' + current_profile)
                        f.write(f"#endif /* {endflag} */\n")
                    f.write(f"\n#ifdef {flag}\n")
                    current_profile = profile
            else:
                if current_profile is not None:
                    endflag = profile_map.get(current_profile, {}).get(
                        'flag', 'DMP_' + current_profile)
                    f.write(f"#endif /* {endflag} */\n")
                    current_profile = None
            write_default_value_literals(f, [me_prep], default_value_map)
        if current_profile is not None:
            endflag = profile_map.get(current_profile, {}).get(
                'flag', 'DMP_' + current_profile)
            f.write(f"#endif /* {endflag} */\n")

        # Generate default values for table object entry attributes (with conditional sections)
        table_default_map = {}  # Map (parent_me_name, table_attr_name, entry_attr_name) -> var_name

        # CORE profile table objects
        core_table_objects = extract_table_objects(groups.get("CORE", []))
        write_table_default_value_literals(f, core_table_objects, table_default_map,
                                          "\n/* Default values for CORE table object entry attributes */")

        # Profile-specific table object defaults
        for profile_name in sorted(groups.keys()):
            if profile_name == "CORE":
                continue

            flag = profile_map.get(profile_name, {}).get("flag", f"DMP_{profile_name}")
            profile_table_objects = extract_table_objects(groups[profile_name])

            if profile_table_objects:
                f.write(f"\n#ifdef {flag}\n")
                write_table_default_value_literals(
                    f, profile_table_objects, table_default_map,
                    f"/* Default values for {profile_name} table object entry attributes */"
                )
                f.write(f"#endif /* {flag} */\n")

        # Generate array of pointers (in same order as params, with conditional sections)
        # Global category order so indices match omciObjectInfoTable / omciParamInfoTable.
        f.write("\nconst char *omciDefaultValueStrings[] = {\n")

        current_profile = None
        for me_prep in global_me_list_prepared:
            profile = me_prep.get("profile", "CORE")
            if profile != "CORE":
                flag = profile_map.get(profile, {}).get("flag", f"DMP_{profile}")
                if profile != current_profile:
                    if current_profile is not None:
                        endflag = profile_map.get(current_profile, {}).get(
                            'flag', 'DMP_' + current_profile)
                        f.write(f"#endif /* {endflag} */\n")
                    f.write(f"#ifdef {flag}\n")
                    current_profile = profile
            else:
                if current_profile is not None:
                    endflag = profile_map.get(current_profile, {}).get(
                        'flag', 'DMP_' + current_profile)
                    f.write(f"#endif /* {endflag} */\n")
                    current_profile = None
            me_name = me_prep["name"]
            attrs_prepared = me_prep["attrs_prepared"]
            for attr in attrs_prepared:
                attr_name = attr["name"]
                var_name = default_value_map[(me_name, attr_name)]
                f.write(f"    {var_name},\n")
        if current_profile is not None:
            endflag = profile_map.get(current_profile, {}).get(
                'flag', 'DMP_' + current_profile)
            f.write(f"#endif /* {endflag} */\n")

        f.write("    NULL\n")
        f.write("};\n\n")

        # Generate object info structures (with conditional sections)
        # Parent MEs in global category order so dump order matches categoryOrder.
        f.write("/* Object info structures */\n")
        f.write("/* NOTE: NOT const - objSize is calculated at runtime */\n")
        f.write("OmciObjectInfo_t omciObjectInfoTable[] = {\n")

        current_profile = None
        for me_prep in global_me_list_prepared:
            profile = me_prep.get("profile", "CORE")
            if profile != "CORE":
                flag = profile_map.get(profile, {}).get("flag", f"DMP_{profile}")
                if profile != current_profile:
                    if current_profile is not None:
                        endflag = profile_map.get(current_profile, {}).get(
                            'flag', 'DMP_' + current_profile)
                        f.write(f"#endif /* {endflag} */\n\n")
                    f.write(f"#ifdef {flag}\n")
                    f.write(f"    /* === {profile} MEs === */\n\n")
                    current_profile = profile
            else:
                if current_profile is not None:
                    endflag = profile_map.get(current_profile, {}).get(
                        'flag', 'DMP_' + current_profile)
                    f.write(f"#endif /* {endflag} */\n\n")
                    current_profile = None
            me_name = me_prep["name"]
            me_class = me_prep["meClass"]
            attrs_prepared = me_prep["attrs_prepared"]
            oid_mdmoid = me_name_to_mdmoid(get_me_code_name(me_prep))
            obj_size = 0  # Placeholder
            total_params = len(attrs_prepared)
            num_children = child_node_counts.get(me_name, 0)
            f.write(f"    /* {me_name} (ME {me_class}) */\n")
            write_object_info_struct(f, oid_mdmoid, total_params, obj_size, me_name, num_children)
        if current_profile is not None:
            endflag = profile_map.get(current_profile, {}).get(
                'flag', 'DMP_' + current_profile)
            f.write(f"#endif /* {endflag} */\n\n")

        # CORE profile table objects - MOVED AFTER ALL PARENT MEs
        # Sort key must match omciParamInfoTable table-object section so object index matches param index.
        core_table_objects = extract_table_objects(groups.get("CORE", []))
        if core_table_objects:
            f.write("    /* === CORE PROFILE TABLE OBJECTS === */\n\n")
            for tbl_obj in sorted(core_table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
                table_obj_def = tbl_obj["tableObject"]
                table_attr_name = tbl_obj["tableAttrName"]
                parent_me_name = tbl_obj["parentMeName"]

                oid_mdmoid = table_object_to_mdmoid(tbl_obj)

                f.write(
                    f"    /* {table_obj_def['name']} - Table Object for "
                    f"{parent_me_name}.{table_attr_name} */\n"
                )
                write_table_object_info_struct(
                    f, oid_mdmoid, table_obj_def['entryAttributeName'], table_attr_name
                )

        # Profile table objects
        for profile_name in sorted(groups.keys()):
            if profile_name == "CORE":
                continue

            flag = profile_map.get(profile_name, {}).get("flag", f"DMP_{profile_name}")
            profile_table_objects = extract_table_objects(groups[profile_name])

            if profile_table_objects:
                f.write(f"#ifdef {flag}\n")
                f.write(f"    /* === {profile_name} TABLE OBJECTS === */\n\n")
                for tbl_obj in sorted(
                    profile_table_objects,
                    key=lambda x: (x["parentMeName"], x["tableAttrName"])
                ):
                    table_obj_def = tbl_obj["tableObject"]
                    table_attr_name = tbl_obj["tableAttrName"]
                    parent_me_name = tbl_obj["parentMeName"]

                    oid_mdmoid = table_object_to_mdmoid(tbl_obj)

                    f.write(
                        f"    /* {table_obj_def['name']} - "
                        f"Table Object for {parent_me_name}.{table_attr_name} */\n"
                    )
                    write_table_object_info_struct(
                        f, oid_mdmoid,
                        table_obj_def['entryAttributeName'],
                        table_attr_name
                    )

                f.write(f"#endif /* {flag} */\n\n")

        f.write("};\n\n")

        # Generate parameter info structures (with conditional sections)
        # ME params in same global category order as omciObjectInfoTable.
        f.write("/* Parameter info structures */\n")
        f.write("/* NOTE: NOT const - offsetInObject is calculated at runtime */\n")
        f.write("OmciParamInfo_t omciParamInfoTable[] = {\n")

        current_profile = None
        for me_prep in global_me_list_prepared:
            profile = me_prep.get("profile", "CORE")
            if profile != "CORE":
                flag = profile_map.get(profile, {}).get("flag", f"DMP_{profile}")
                if profile != current_profile:
                    if current_profile is not None:
                        endflag = profile_map.get(current_profile, {}).get(
                            'flag', 'DMP_' + current_profile)
                        f.write(f"#endif /* {endflag} */\n\n")
                    f.write(f"#ifdef {flag}\n")
                    f.write(f"    /* === {profile} ME PARAMETERS === */\n\n")
                    current_profile = profile
            else:
                if current_profile is not None:
                    endflag = profile_map.get(current_profile, {}).get(
                        'flag', 'DMP_' + current_profile)
                    f.write(f"#endif /* {endflag} */\n\n")
                    current_profile = None
            me_name = me_prep["name"]
            attrs_prepared = me_prep["attrs_prepared"]
            total_params = len(attrs_prepared)
            f.write(f"    /* {me_name} parameters */\n")
            for attr in attrs_prepared:
                attr_name = attr["name"]
                type_name = attr.get("omciTypeName", "OMCI_ATTR_TYPE_STRING")
                attr_size = attr["attrSize"]
                min_val = clamp_to_uint32(parse_int_value(attr.get("minValue", 0)))
                max_val = clamp_to_uint32(parse_int_value(attr.get("maxValue", 0)))
                offset_in_object = 0  # Placeholder
                offset_in_me = attr["offsetInMe"]
                support_level = attr.get("supportLevel", "ReadWrite")
                writable = "TRUE" if support_level == "ReadWrite" else "FALSE"
                is_sensitive = "TRUE" if attr.get("sensitive", False) else "FALSE"
                var_name = default_value_map[(me_name, attr_name)]
                default_ptr = var_name
                write_param_info_struct(
                    f, attr_name, total_params, type_name, attr_size,
                    min_val, max_val, offset_in_object, offset_in_me,
                    default_ptr, writable, is_sensitive
                )
        if current_profile is not None:
            endflag = profile_map.get(current_profile, {}).get(
                'flag', 'DMP_' + current_profile)
            f.write(f"#endif /* {endflag} */\n\n")

        # Add table object parameters (with conditional sections)
        # CORE profile table objects
        core_table_objects = extract_table_objects(groups.get("CORE", []))

        if core_table_objects:
            f.write("    /* === CORE PROFILE TABLE OBJECT PARAMETERS === */\n\n")

            for tbl_obj in sorted(core_table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
                table_obj_def = tbl_obj["tableObject"]
                table_attr_name = tbl_obj["tableAttrName"]
                entry_attr_name = table_obj_def["entryAttributeName"]
                parent_attr = tbl_obj["parentAttr"]
                parent_me_name = tbl_obj["parentMeName"]

                f.write(f"    /* {table_obj_def['name']} parameters */\n")

                # 1. ManagedEntityId
                write_managed_entity_id_param(f)

                # 2. Entry attribute
                json_type = parent_attr.get("type", "hexBinary")
                type_name = map_json_type_to_omci_attr_type_name(json_type)
                attr_size = parent_attr.get("size", 0)
                min_val = clamp_to_uint32(parse_int_value(parent_attr.get("minValue", 0)))
                max_val = clamp_to_uint32(parse_int_value(parent_attr.get("maxValue", 0)))
                support_level = parent_attr.get("supportLevel", "ReadWrite")
                writable = "TRUE" if support_level == "ReadWrite" else "FALSE"

                default_var = table_default_map.get(
                    (parent_me_name, table_attr_name, entry_attr_name),
                    "defaultValue_OnuG_ManagedEntityId"
                )

                write_param_info_struct(
                    f, entry_attr_name, TABLE_OBJECT_TOTAL_PARAMS, type_name, attr_size,
                    min_val, max_val, 0, MANAGED_ENTITY_ID_SIZE, default_var, writable
                )

        # Profile-specific table object parameters
        for profile_name in sorted(groups.keys()):
            if profile_name == "CORE":
                continue

            flag = profile_map.get(profile_name, {}).get("flag", f"DMP_{profile_name}")
            profile_table_objects = extract_table_objects(groups[profile_name])

            if profile_table_objects:
                f.write(f"#ifdef {flag}\n")
                f.write(f"    /* === {profile_name} TABLE OBJECT PARAMETERS === */\n\n")

                for tbl_obj in sorted(
                    profile_table_objects,
                    key=lambda x: (x["parentMeName"], x["tableAttrName"])
                ):
                    table_obj_def = tbl_obj["tableObject"]
                    table_attr_name = tbl_obj["tableAttrName"]
                    entry_attr_name = table_obj_def["entryAttributeName"]
                    parent_attr = tbl_obj["parentAttr"]
                    parent_me_name = tbl_obj["parentMeName"]

                    f.write(f"    /* {table_obj_def['name']} parameters */\n")

                    # 1. ManagedEntityId
                    write_managed_entity_id_param(f)

                    # 2. Entry attribute
                    json_type = parent_attr.get("type", "hexBinary")
                    type_name = map_json_type_to_omci_attr_type_name(json_type)
                    attr_size = parent_attr.get("size", 0)
                    min_val = clamp_to_uint32(parse_int_value(parent_attr.get("minValue", 0)))
                    max_val = clamp_to_uint32(parse_int_value(parent_attr.get("maxValue", 0)))
                    support_level = parent_attr.get("supportLevel", "ReadWrite")
                    writable = "TRUE" if support_level == "ReadWrite" else "FALSE"

                    default_var = table_default_map.get(
                        (parent_me_name, table_attr_name, entry_attr_name),
                        "defaultValue_OnuG_ManagedEntityId"
                    )

                    write_param_info_struct(
                        f, entry_attr_name, TABLE_OBJECT_TOTAL_PARAMS, type_name, attr_size,
                        min_val, max_val, 0, MANAGED_ENTITY_ID_SIZE, default_var, writable
                    )

                f.write(f"#endif /* {flag} */\n\n")

        f.write("};\n\n")

        # Generate table object mapping array (with conditional sections)
        f.write("/* Table object mapping - maps table OID to parent ME OID */\n")
        f.write("OmciTableObjectInfo_t omciTableObjectInfoTable[] = {\n")

        # CORE profile table objects (same order as omciObjectInfoTable / omciParamInfoTable)
        if core_table_objects:
            f.write("    /* === CORE PROFILE TABLE OBJECTS === */\n\n")
            for tbl_obj in sorted(core_table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
                table_obj_def = tbl_obj["tableObject"]
                table_attr_name = tbl_obj["tableAttrName"]
                parent_me_name = tbl_obj["parentMeName"]
                parent_code_name = tbl_obj.get("parentCodeName", parent_me_name)

                table_oid = table_object_to_mdmoid(tbl_obj)
                parent_oid = me_name_to_mdmoid(parent_code_name)

                f.write(f"    /* {table_obj_def['name']} - child of {parent_me_name} */\n")
                f.write(f"    {{\n")
                f.write(f"        .tableOid = {table_oid},\n")
                f.write(f"        .parentOid = {parent_oid},\n")
                f.write(f'        .tableAttrName = "{table_attr_name}"\n')
                f.write(f"    }},\n\n")

        # Profile-specific table objects
        for profile_name in sorted(groups.keys()):
            if profile_name == "CORE":
                continue

            flag = profile_map.get(profile_name, {}).get("flag", f"DMP_{profile_name}")
            profile_table_objects = extract_table_objects(groups[profile_name])

            if profile_table_objects:
                f.write(f"#ifdef {flag}\n")
                f.write(f"    /* === {profile_name} TABLE OBJECTS === */\n\n")

                for tbl_obj in sorted(
                    profile_table_objects,
                    key=lambda x: (x["parentMeName"], x["tableAttrName"])
                ):
                    table_obj_def = tbl_obj["tableObject"]
                    table_attr_name = tbl_obj["tableAttrName"]
                    parent_me_name = tbl_obj["parentMeName"]
                    parent_code_name = tbl_obj.get("parentCodeName", parent_me_name)

                    table_oid = table_object_to_mdmoid(tbl_obj)
                    parent_oid = me_name_to_mdmoid(parent_code_name)

                    f.write(f"    /* {table_obj_def['name']} - child of {parent_me_name} */\n")
                    f.write(f"    {{\n")
                    f.write(f"        .tableOid = {table_oid},\n")
                    f.write(f"        .parentOid = {parent_oid},\n")
                    f.write(f'        .tableAttrName = "{table_attr_name}"\n')
                    f.write(f"    }},\n\n")

                f.write(f"#endif /* {flag} */\n\n")

        f.write("};\n\n")

        # NOTE: No helper tables needed - using direct OID-based lookups
        # The runtime code looks up nodes in OidNodePtrTable[] by OID. This is
        # inherently safe for conditional compilation because OidNodePtrTable[]
        # is populated with only the actually compiled nodes.
        f.write("/* NOTE: No helper tables needed for parent-child relationships */\n")
        f.write("/* Runtime code looks up nodes directly by OID */\n")
        f.write("/* This is inherently safe for conditional compilation */\n\n")

    logger.info(f"Generated {output_file}")
    logger.info("NOTE: omci_schema_init.c is a manually maintained file (not auto-generated)")

# ============================================================================
# OMCI Object Utility Header Generation (omci_objutil.h)
# ============================================================================

def generate_omci_objutil_h(mes: List[Dict], output_file: str, oid_map: Dict[str, int],
                            category_order: Optional[List[str]] = None):
    """Generate omci_objutil.h with attribute bitfield unions for each ME.

    This file defines {MEName}ObjectAttr unions with bitfields for tracking
    attribute flags (2 bits per attribute).

    Uses pre-computed OID map to ensure OID comments match omci_objectid.h.

    Args:
        mes: List of Managed Entity dictionaries
        output_file: Path to output omci_objutil.h file
        oid_map: Pre-computed OID mapping (from generate_oid_map)
    """
    # Extract table objects
    table_objects = extract_table_objects(mes)

    with open(output_file, 'w', encoding='utf-8') as f:
        # Write header
        f.write("#ifndef __OMCI_OBJUTIL_H__\n")
        f.write("#define __OMCI_OBJUTIL_H__\n\n\n")
        f.write("/*\n")
        f.write(" * This file is automatically generated from the JSON schema.\n")
        f.write(" * Do not modify this file directly - You will lose all your changes the\n")
        f.write(" * next time this file is generated!\n")
        f.write(" */\n\n\n")
        f.write("/*!\\file omci_objutil.h \n")
        f.write(" * \\brief Automatically generated header file omci_objutil.h\n")
        f.write(" */\n\n\n")
        f.write("#include \"os_defs.h\"\n")
        f.write("#include \"omci_object.h\"\n\n")

        # Fixed parent categories with OIDs from map
        parent_categories = [
            ("FAKE_PARENT", "FakeParent", FAKE_PARENT_OID),
            ("ITU_T_ORG", "ItuTOrg", oid_map['ITU_T_ORG']),
            ("G_988", "G_988", oid_map['G_988'])
        ]

        # Collect categories in config-driven order
        grouped_mes = group_mes_by_category(mes, category_order)
        for category in grouped_mes.keys():
            mdmoid_name = parent_name_to_mdmoid(category).replace("MDMOID_", "")
            struct_name = category
            category_oid = oid_map[f'category:{category}']
            parent_categories.append((mdmoid_name, struct_name, category_oid))

        for mdmoid_name, struct_name, oid_value in parent_categories:
            f.write(f"/* MDMOID_{mdmoid_name} {oid_value} */\n")
            f.write("typedef union\n")
            f.write("{\n")
            f.write("    UINT32 _anyData;\n")
            f.write("    struct\n")
            f.write("    {\n")
            f.write("    };\n")
            f.write(f"}} {struct_name}ObjectAttr;\n\n")

        # Generate attribute unions for each ME inline (matching objectid.h order)
        for category, category_mes in grouped_mes.items():
            for me in category_mes:
                me_name = me["name"]
                code_name = get_me_code_name(me)
                me_class = me.get("meClass", 0)
                me_oid = oid_map[f'me:{me_name}']
                struct_name = me_name_to_struct_name(code_name)
                attr_type_name = struct_name.replace("Object", "ObjectAttr")
                mdmoid = me_name_to_mdmoid(code_name)

                f.write(f"/* {mdmoid} {me_oid} */\n")
                f.write("typedef union\n")
                f.write("{\n")
                f.write("    UINT32 _anyData;\n")
                f.write("    struct\n")
                f.write("    {\n")

                # Add bitfield for each attribute (2 bits per attribute)
                # NOTE: Include ALL attributes (even unsupported and tables) to match omci_object.h struct
                attributes = me.get("attributes", [])
                for attr in attributes:
                    attr_name = attr.get("name", "")
                    if not attr_name or attr_name == "ManagedEntityId":
                        continue  # Skip ManagedEntityId

                    field_name = attr_name_to_field_name(attr_name)
                    f.write(f"        UINT32  {field_name} : 2;\n")

                f.write("    };\n")
                f.write(f"}} {attr_type_name};\n\n")

        # Generate attribute unions for table objects
        seen_table_mdmoids = set()

        for tbl_obj in sorted(table_objects, key=lambda x: (x["parentMeName"], x["tableAttrName"])):
            table_attr_name = tbl_obj["tableAttrName"]
            table_mdmoid = table_object_to_mdmoid(tbl_obj)
            table_struct_name = tbl_obj["tableObject"]["name"]
            attr_type_name = table_struct_name.replace("Object", "ObjectAttr")

            # Avoid duplicate table objects
            if table_mdmoid in seen_table_mdmoids:
                continue
            seen_table_mdmoids.add(table_mdmoid)

            # Table OID from pre-computed map
            parent_me_name = tbl_obj["parentMeName"]
            table_key = f'table:{parent_me_name}.{table_attr_name}'
            table_oid = oid_map[table_key]

            f.write(f"/* {table_mdmoid} {table_oid} */\n")
            f.write("typedef union\n")
            f.write("{\n")
            f.write("    UINT32 _anyData;\n")
            f.write("    struct\n")
            f.write("    {\n")

            # Add bitfield for table entry attribute
            entry_attr_name = tbl_obj["tableObject"].get("entryAttributeName", "")
            if entry_attr_name:
                field_name = attr_name_to_field_name(entry_attr_name)
                f.write(f"        UINT32  {field_name} : 2;\n")

            f.write("    };\n")
            f.write(f"}} {attr_type_name};\n\n")

        # Add final typedef (last table object's internal typedef)
        if table_objects:
            last_tbl = table_objects[-1]
            last_struct_name = last_tbl["tableObject"]["name"]
            f.write(
                f"/*! \\brief _{last_struct_name} is used internally to represent "
                f"{last_struct_name} */\n"
            )
            f.write(f"typedef {last_struct_name} _{last_struct_name};\n\n")

        f.write("\n\n\n\n")
        f.write("#endif /* __OMCI_OBJUTIL_H__ */\n")

    logger.info(f"Generated {output_file}")
    logger.info(f"  Parent categories: {len(parent_categories)}")
    logger.info(f"  MEs: {len(mes)}")
    logger.info(f"  Table objects: {len(table_objects)}")

def group_by_profile(
    mes: List[Dict[str, Any]], profile_map: Dict[str, str]
) -> Dict[str, List[Dict[str, Any]]]:
    """
    Group MEs by their profile field.

    Returns:
        Dictionary with keys:
        - "CORE": MEs without a profile (always compiled)
        - <profile_name>: MEs with that profile (conditionally compiled)
    """
    groups = {"CORE": []}

    for me in mes:
        profile = me.get("profile")
        if not profile:
            # MEs without a profile field default to CORE
            groups["CORE"].append(me)
        else:
            if profile not in groups:
                groups[profile] = []
            groups[profile].append(me)

    return groups


# ============================================================================
# Main Entry Point Helper Functions
# ============================================================================

def parse_command_line_args() -> Dict[str, Any]:
    """Parse command line arguments.

    Returns:
        Dictionary with parsed arguments:
        - json_file: Input JSON file or directory
        - config_files: List of configuration files to load
        - output_header: Output header file (legacy, not used)
        - output_schema_h: Schema data header file
        - output_schema_c: Schema data source file
        - output_objectid: omci_objectid.h file
        - output_object: omci_object.h file
        - output_objutil: omci_objutil.h file
    """
    if len(sys.argv) < 2:
        print("Usage: generate_from_json.py <json_file> [options]")
        print("  json_file: Input JSON file or directory containing omci_schema_*.json files")
        print("  Options:")
        print("    --config <file>            Configuration file (can be repeated for multiple configs)")
        print("                               Default: omci_config.json in same directory as json_file")
        print("    --output-header <file>     Output C header file (default: omcime_defs_generated.h)")
        print("    --output-schema-h <file>   Output schema data header (default: omci_schema_data.h)")
        print("    --output-schema-c <file>   Output schema data source (default: omci_schema_data.c)")
        print("    --output-objectid <file>   Output omci_objectid.h (default: not generated)")
        print("    --output-object <file>     Output omci_object.h (default: not generated)")
        print("    --output-objutil <file>    Output omci_objutil.h (default: not generated)")
        print("    --schema-file <file>       Schema JSON file to load (can be repeated;")
        print("                               overrides config schemaFiles if given)")
        print("    --define <name>            Define for schemaFilesIfDefined")
        print("                               (e.g. DMP_X_ITU_ORG_VOICE_1); can be repeated")
        print("")
        print("  NOTE: offsetInObject is calculated at C compile time, not by this script.")
        print("        Correct pointer sizes for 32-bit and 64-bit builds.")
        print("        omci_schema_init.c is manually maintained (not auto-generated).")
        sys.exit(1)

    # Parse arguments
    args = {
        'json_file': sys.argv[1],
        'config_files': [],  # Will be populated from --config arguments
        'schema_files': [],  # Optional; when set, only these schema files loaded (else config)
        'defines': set(),    # For schemaFilesIfDefined (e.g. DMP_X_ITU_ORG_VOICE_1)
        'output_header': "omcime_defs_generated.h",
        'output_schema_h': "omci_schema_data.h",
        'output_schema_c': "omci_schema_data.c",
        'output_objectid': None,
        'output_object': None,
        'output_objutil': None,
    }

    i = 2
    while i < len(sys.argv):
        if sys.argv[i] == "--config" and i + 1 < len(sys.argv):
            args['config_files'].append(sys.argv[i + 1])
            i += 2
        elif sys.argv[i] == "--schema-file" and i + 1 < len(sys.argv):
            args['schema_files'].append(sys.argv[i + 1])
            i += 2
        elif sys.argv[i] == "--define" and i + 1 < len(sys.argv):
            args['defines'].add(sys.argv[i + 1])
            i += 2
        elif sys.argv[i] == "--output-header" and i + 1 < len(sys.argv):
            args['output_header'] = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == "--output-schema-h" and i + 1 < len(sys.argv):
            args['output_schema_h'] = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == "--output-schema-c" and i + 1 < len(sys.argv):
            args['output_schema_c'] = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == "--output-objectid" and i + 1 < len(sys.argv):
            args['output_objectid'] = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == "--output-object" and i + 1 < len(sys.argv):
            args['output_object'] = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == "--output-objutil" and i + 1 < len(sys.argv):
            args['output_objutil'] = sys.argv[i + 1]
            i += 2
        else:
            # Legacy: second arg is output header
            if i == 2:
                args['output_header'] = sys.argv[i]
            i += 1

    # If no config files specified, default to omci_config.json in the same directory as json_file
    if not args['config_files']:
        base_dir = (
            os.path.dirname(args['json_file'])
            if not os.path.isdir(args['json_file'])
            else args['json_file']
        )
        default_config = os.path.join(base_dir, "omci_config.json")
        if os.path.exists(default_config):
            args['config_files'].append(default_config)
        else:
            logger.warning(f"Warning: No config files specified and default {default_config} not found")

    return args

def load_configuration(config_files: List[str], defines: Optional[set] = None) -> Dict[str, Any]:
    """Load configuration from specified config files.

    Supports multiple config files to allow separate OID ranges for vendor-specific MEs.
    Config files are loaded in the order provided (typically core first, then vendor extensions).
    Schema file list is built from each config's schemaFiles and
    schemaFilesIfDefined (for defines that are set).
    If a config is not in config_files (e.g. omci_config_vendor.json when vendor
    disabled), its schema files are not loaded.

    Args:
        config_files: List of config file paths to load
            (e.g., ['omci_config.json', 'omci_config_vendor.json'])
        defines: Optional set for schemaFilesIfDefined (e.g. {'DMP_X_ITU_ORG_VOICE_1'})

    Returns:
        Dictionary with configuration:
        - base_oid, vendor_me_class_start, profile_map, profile_oid_map, category_order
        - schema_files: List of schema JSON filenames (schemaFiles + schemaFilesIfDefined)
        - schema_base_dir: Directory to resolve schema_files (dirname of first config file)
    """
    if not config_files:
        logger.error("Error: No configuration files specified")
        sys.exit(1)

    defines = defines or set()

    # Defaults
    config = {
        'base_oid': BASE_OID_DEFAULT,
        'vendor_me_class_start': VENDOR_ME_CLASS_START_DEFAULT,
        'profile_map': {},
        'profile_oid_map': {},  # Maps profile name -> baseOid for OID allocation
        'category_order': [],   # OID/header order (from categoryOrder / categoryOrderAppend)
        'schema_files': [],     # Merged from schemaFiles and schemaFilesIfDefined in each config
        'schema_base_dir': os.path.dirname(os.path.abspath(config_files[0])),
    }

    core_loaded = False
    schema_files_seen = set()  # Keep order, avoid duplicates

    for config_file in config_files:
        if not os.path.exists(config_file):
            logger.error(f"Error: Configuration file not found: {config_file}")
            sys.exit(1)

        try:
            with open(config_file, 'r', encoding='utf-8') as f:
                config_data = json.load(f)
                file_base_oid = config_data.get("oidAllocation", {}).get("baseOid", BASE_OID_DEFAULT)

                # First config file sets the defaults
                if not core_loaded:
                    config['base_oid'] = file_base_oid
                    config['vendor_me_class_start'] = config_data.get(
                        "vendorMeClassStart", VENDOR_ME_CLASS_START_DEFAULT
                    )
                    if "categoryOrder" in config_data:
                        config['category_order'] = list(config_data["categoryOrder"])
                    core_loaded = True
                else:
                    # Subsequent configs can override vendor_me_class_start if present
                    if "vendorMeClassStart" in config_data:
                        config['vendor_me_class_start'] = config_data["vendorMeClassStart"]
                    # Append vendor category order (e.g. categoryOrderAppend: ["CTC"])
                    if "categoryOrderAppend" in config_data:
                        config['category_order'].extend(config_data["categoryOrderAppend"])

                # Load profile mappings with macro suffixes, output file names, and OID ranges
                profiles = config_data.get("profiles", {})
                for profile_name, profile_info in profiles.items():
                    if "flag" in profile_info or profile_name == "CORE":
                        config['profile_map'][profile_name] = {
                            "flag": profile_info.get("flag"),
                            "macroSuffix": profile_info.get("macroSuffix", profile_name.upper()),
                            "outputFileName": profile_info.get("outputFileName"),
                            "description": profile_info.get("description", "")
                        }
                        # Store the baseOid for this profile's OID allocation
                        config['profile_oid_map'][profile_name] = file_base_oid

                # Schema file list: schemaFiles (always) + schemaFilesIfDefined (only when define is set)
                for f in config_data.get("schemaFiles", []):
                    if isinstance(f, str) and f and f not in schema_files_seen:
                        schema_files_seen.add(f)
                        config['schema_files'].append(f)
                for def_name, files in config_data.get("schemaFilesIfDefined", {}).items():
                    if def_name in defines and isinstance(files, list):
                        for f in files:
                            if isinstance(f, str) and f and f not in schema_files_seen:
                                schema_files_seen.add(f)
                                config['schema_files'].append(f)

                logger.info(f"Loaded configuration from {os.path.basename(config_file)}")
                logger.info(f"  Base OID: {file_base_oid}")
                if "vendorMeClassStart" in config_data:
                    logger.info(f"  Vendor ME class start: {config_data['vendorMeClassStart']}")
                if profiles:
                    logger.info(f"  Profiles: {', '.join(profiles.keys())}")

        except json.JSONDecodeError as e:
            logger.warning(f"Warning: Invalid JSON in {config_file}: {e}, skipping")
        except (IOError, OSError) as e:
            logger.warning(f"Warning: Error reading {config_file}: {e}, skipping")

    if not core_loaded:
        logger.warning(f"Warning: No config files found, using defaults")
        logger.info(f"  Base OID: {config['base_oid']}")
        logger.info(f"  Vendor ME class start: {config['vendor_me_class_start']}")

    # Summary
    if config['profile_oid_map']:
        logger.info("Profile OID allocation:")
        for profile, base_oid in sorted(config['profile_oid_map'].items()):
            logger.info(f"  {profile}: {base_oid}+")

    return config


def load_json_schemas(json_file: str, schema_files: Optional[List[str]] = None) -> List[Dict[str, Any]]:
    """Load ME definitions from JSON schema file(s).

    Args:
        json_file: Path to JSON file or directory (when schema_files is None, or base dir
            for relative paths)
        schema_files: Optional explicit list of schema files. When provided, only these
            are loaded (paths relative to json_file when not absolute). Build systems
            can pass this for BUILD flags (e.g. BRCM_VOICE_SUPPORT, BUILD_VENDOR_OMCI_NAME).

    Returns:
        List of Managed Entity dictionaries (with 'category' field added from file)

    Raises:
        SystemExit: If JSON files cannot be loaded or parsed
    """
    mes = []
    base_dir = json_file if os.path.isdir(json_file) else os.path.dirname(json_file)

    try:
        if schema_files:
            # Explicit list from Makefile (e.g. driven by BUILD flags)
            json_files = []
            for f in schema_files:
                path = f if os.path.isabs(f) else os.path.join(base_dir, f)
                if os.path.isfile(path):
                    json_files.append(path)
                else:
                    logger.error(f"Error: Schema file not found: {path}")
                    sys.exit(1)
            json_files = sorted(json_files)
            logger.info(f"Loading ME definitions from {len(json_files)} schema files (explicit list)...")
            for jf in json_files:
                with open(jf, 'r', encoding='utf-8') as f:
                    data = json.load(f)
                    file_category = data.get("category", "")  # Get category from file
                    file_mes = data.get("managedEntities", [])
                    for me in file_mes:
                        me["category"] = file_category
                    mes.extend(file_mes)
                    logger.info(
                        f"  {os.path.basename(jf)}: {len(file_mes)} MEs "
                        f"(category: {file_category})"
                    )
        elif os.path.isdir(json_file):
            # Read all omci_schema_*.json files from directory (legacy behavior)
            json_files = sorted(glob.glob(os.path.join(json_file, "omci_schema_*.json")))
            if not json_files:
                logger.error(f"Error: No omci_schema_*.json files found in {json_file}")
                sys.exit(1)

            logger.info(f"Loading ME definitions from {len(json_files)} JSON files...")
            for jf in json_files:
                with open(jf, 'r', encoding='utf-8') as f:
                    data = json.load(f)
                    file_category = data.get("category", "")  # Get category from file
                    file_mes = data.get("managedEntities", [])
                    # Attach category to each ME from this file
                    for me in file_mes:
                        me["category"] = file_category
                    mes.extend(file_mes)
                    logger.info(
                        f"  {os.path.basename(jf)}: {len(file_mes)} MEs "
                        f"(category: {file_category})"
                    )
        else:
            # Single JSON file
            with open(json_file, 'r', encoding='utf-8') as f:
                data = json.load(f)
                file_category = data.get("category", "")
                mes = data.get("managedEntities", [])
                # Attach category to each ME
                for me in mes:
                    me["category"] = file_category
                logger.info(
                    f"Loaded {len(mes)} MEs from {os.path.basename(json_file)} "
                    f"(category: {file_category})"
                )

    except FileNotFoundError:
        logger.error(f"Error: File not found: {json_file}")
        sys.exit(1)
    except json.JSONDecodeError as e:
        logger.error(f"Error: Invalid JSON in {json_file}: {e}")
        sys.exit(1)
    except Exception as e:
        logger.error(f"Error loading JSON: {e}")
        sys.exit(1)

    return mes

def main() -> None:
    """Main entry point for the generator script."""
    # Parse command line arguments
    args = parse_command_line_args()
    json_file = args['json_file']
    config_files = args['config_files']
    output_header = args['output_header']
    output_schema_h = args['output_schema_h']
    output_schema_c = args['output_schema_c']
    output_objectid = args['output_objectid']
    output_object = args['output_object']
    output_objutil = args['output_objutil']

    # Load configuration (schema file list comes from config schemaFiles + schemaFilesIfDefined)
    defines = args.get('defines') or set()
    config = load_configuration(config_files, defines=defines)
    base_oid = config['base_oid']
    vendor_me_class_start = config['vendor_me_class_start']
    profile_map = config['profile_map']
    profile_oid_map = config['profile_oid_map']  # NEW: Get profile OID mappings

    # Load JSON schemas: from --schema-file (override), or from config schema_files, or glob (legacy)
    if args.get('schema_files'):
        base_dir = json_file if os.path.isdir(json_file) else os.path.dirname(json_file)
        schema_files = args['schema_files']
    elif config.get('schema_files'):
        base_dir = config['schema_base_dir']
        schema_files = config['schema_files']
        logger.info(f"Schema files from config: {len(schema_files)} files")
    else:
        base_dir = json_file
        schema_files = None
    mes = load_json_schemas(base_dir, schema_files=schema_files)

    # OID order: categories from config categoryOrder; within each category, ME order from
    # schema JSON files (load order + order of managedEntities in each file). No manifest.

    # Classify all MEs by profile (including CORE for standard MEs)
    # MEs without a profile field default to CORE
    profile_mes = {}  # Maps profile name -> list of MEs with that profile

    for me in mes:
        profile = me.get("profile", "CORE")  # Default to CORE if no profile specified

        if profile not in profile_mes:
            profile_mes[profile] = []
        profile_mes[profile].append(me)

    # Determine which profiles contain vendor MEs (for array indexing)
    # Vendor MEs have meClass >= vendor_me_class_start
    # A profile is "vendor" if it contains any ME with class >= vendor_me_class_start
    profile_is_vendor = {
        profile_name: any(me.get("meClass", 0) >= vendor_me_class_start for me in mes_list)
        for profile_name, mes_list in profile_mes.items()
    }

    # Generate profile-specific ME_INFO macros
    profile_macro_lines = {}  # Maps profile -> list of lines

    for profile_name in sorted(profile_mes.keys()):
        mes_list = profile_mes[profile_name]
        is_vendor = profile_is_vendor.get(profile_name, False)
        macro_suffix = profile_map.get(profile_name, {}).get("macroSuffix", profile_name.upper())

        macro_lines = [f"#define OMCI_ME_INFO_{macro_suffix}_AUTO \\"]

        for i, me in enumerate(mes_list):
            category = me.get("category", "")  # Get category attached by load_json_schemas()
            me_entry = generate_me_info(me, category=category, is_vendor=is_vendor,
                                       vendor_me_class_start=vendor_me_class_start)
            if i < len(mes_list) - 1:
                me_entry += " \\\n \\"
            macro_lines.append(me_entry)

        profile_macro_lines[profile_name] = macro_lines

    # Generate TABLE_ATTR_INFO per profile
    # Collect table attributes grouped by profile
    profile_table_attrs = {}  # Maps profile -> list of table attr entries
    for profile_name, mes_list in profile_mes.items():
        table_attr_entries = []
        for me in mes_list:
            entries = generate_table_attr_info(me)
            table_attr_entries.extend(entries)
        profile_table_attrs[profile_name] = table_attr_entries

    # Generate ME_GROUP per profile
    # Collect categories grouped by profile (Maps profile -> sorted list of categories)
    profile_me_groups = {
        profile_name: sorted({me.get("category", "") for me in mes_list if me.get("category", "")})
        for profile_name, mes_list in profile_mes.items()
    }

    # Ensure output directories exist
    try:
        for output_file in [output_header, output_schema_h, output_schema_c]:
            output_dir = os.path.dirname(output_file)
            if output_dir and not os.path.exists(output_dir):
                os.makedirs(output_dir, exist_ok=True)
    except OSError as e:
        logger.error(f"Error: Cannot create output directory: {e}")
        sys.stderr.write(f"Error: Cannot create output directory: {e}\n")
        sys.exit(1)


    # Generate one header file per profile
    # Each profile gets its own header with:
    # - OMCI_ME_INFO_<SUFFIX>_AUTO macro
    # - OMCI_TABLE_ATTR_INFO_<SUFFIX>_AUTO macro
    # - OMCI_ME_GROUP_<SUFFIX>_AUTO macro
    output_base_dir = os.path.dirname(output_header)

    for profile_name in sorted(profile_macro_lines.keys()):
        profile_info = profile_map.get(profile_name, {})
        macro_suffix = profile_info.get("macroSuffix", profile_name.upper())

        # Determine output filename
        output_filename = profile_info.get("outputFileName")
        if not output_filename:
            output_filename = f"omcime_defs_{macro_suffix.lower()}.h"

        header_path = os.path.join(output_base_dir, output_filename)

        try:
            with open(header_path, 'w', encoding='utf-8') as f:
                f.write("/* Auto-generated from JSON schema - DO NOT EDIT */\n\n")
                f.write("#include \"omcime_types.h\"\n\n")

                # Write profile description comment
                description = profile_info.get('description', '')
                if description:
                    f.write(f"/* {profile_name} - {description} */\n")
                else:
                    f.write(f"/* {profile_name} MEs */\n")

                # Write ME macro
                macro_lines = profile_macro_lines[profile_name]
                f.write("\n".join(macro_lines))
                f.write("\n\n")

                # Write TABLE_ATTR_INFO for this profile
                table_attr_entries = profile_table_attrs.get(profile_name, [])
                if table_attr_entries:
                    f.write(f"/* Table attribute info for {profile_name} profile */\n")
                    f.write(f"#define OMCI_TABLE_ATTR_INFO_{macro_suffix}_AUTO \\\n")
                    for i, entry in enumerate(table_attr_entries):
                        is_last = (i == len(table_attr_entries) - 1)
                        f.write(f"  /* {entry['comment']} */ \\\n")
                        f.write(f"  {{ \\\n")
                        f.write(f"      .meOid = {entry['meOid']}, \\\n")
                        f.write(f"      .attrMask = {entry['attrMask']}, \\\n")
                        f.write(f"      .attrSize = {entry['attrSize']}, \\\n")
                        f.write(f"      .attrOid = {entry['attrOid']}, \\\n")
                        if is_last:
                            f.write(f"  }},\n")
                        else:
                            f.write(f"  }}, \\\n")
                    f.write("\n")
                else:
                    # Empty macro if no table attributes
                    f.write(f"/* No table attributes for {profile_name} profile */\n")
                    f.write(f"#define OMCI_TABLE_ATTR_INFO_{macro_suffix}_AUTO\n\n")

                # Write ME_GROUP for this profile
                categories = profile_me_groups.get(profile_name, [])
                if categories:
                    f.write(f"/* ME group/category info for {profile_name} profile */\n")
                    f.write(f"#define OMCI_ME_GROUP_{macro_suffix}_AUTO \\\n")
                    for i, category in enumerate(categories):
                        is_last = (i == len(categories) - 1)
                        parent_oid = parent_name_to_mdmoid(category)
                        f.write(f"  {{ \\\n")
                        f.write(f"      .oid = {parent_oid}, \\\n")
                        f.write(f"      .name = \"{category}\", \\\n")
                        if is_last:
                            f.write(f"  }},\n")
                        else:
                            f.write(f"  }}, \\\n")
                else:
                    # Empty macro if no categories
                    f.write(f"/* No categories for {profile_name} profile */\n")
                    f.write(f"#define OMCI_ME_GROUP_{macro_suffix}_AUTO\n")

            logger.info(f"Generated {header_path}")
            logger.info(f"  {profile_name} ({macro_suffix}) MEs: {len(profile_mes[profile_name])}")
            if profile_name == "CORE":
                logger.info(f"  Table attributes: {len(table_attr_entries)}")
                logger.info(
                    f"  ME groups: {len(set(me.get('parent', '') for me in mes if me.get('parent')))}"
                )
        except IOError as e:
            logger.error(f"Error: Cannot write to {header_path}: {e}")
            sys.stderr.write(f"Error: Cannot write to {header_path}: {e}\n")
            sys.exit(1)

    # Print summary statistics
    logger.info(f"\n✓ Generated {len(profile_macro_lines)} profile header files")
    logger.info(f"  Total MEs: {len(mes)}")

    # Generate schema data structures
    try:
        logger.info(f"\nGenerating schema data structures...")
        logger.info("NOTE: offsetInObject will be calculated at C compile time for correct 32/64-bit support")
        logger.info("NOTE: omci_schema_init.c is manually maintained (not auto-generated)")
        generate_schema_data_h(mes, output_schema_h, profile_map)
        category_order = config.get('category_order') or []
        generate_schema_data_c(mes, output_schema_c, profile_map, category_order)

        # Generate unified OID map (Issue #1 and #2 fix); category order from config
        logger.info(f"\nGenerating unified OID map...")
        oid_map = generate_oid_map(mes, base_oid, profile_oid_map, category_order)
        logger.info(f"  OID map contains {len(oid_map)} entries")

        # Generate omci_objectid.h if requested
        if output_objectid:
            logger.info(f"\nGenerating omci_objectid.h...")
            generate_omci_objectid_h(mes, output_objectid, oid_map, category_order)

        # Generate omci_object.h if requested
        if output_object:
            logger.info(f"\nGenerating omci_object.h...")
            generate_omci_object_h(mes, output_object, oid_map, category_order)

        # Generate omci_objutil.h if requested
        if output_objutil:
            logger.info(f"\nGenerating omci_objutil.h...")
            generate_omci_objutil_h(mes, output_objutil, oid_map, category_order)

        logger.info("\n✓ All files generated successfully!")
    except (IOError, OSError) as e:
        logger.error(f"Error: Failed to write output files: {e}")
        sys.exit(1)
    except (KeyError, ValueError, TypeError) as e:
        logger.error(f"Error: Invalid data in ME definitions: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)
    except Exception as e:
        logger.error(f"Error: Unexpected error during file generation: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)


if __name__ == '__main__':
    main()
