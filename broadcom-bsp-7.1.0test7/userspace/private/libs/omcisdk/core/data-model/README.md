# OMCI ME JSON Schema - User Guide

## Table of Contents

1. [Overview](#overview)
2. [Quick Start](#quick-start)
3. [File Organization](#file-organization)
4. [Common Tasks](#common-tasks)
5. [Schema Reference](#schema-reference)
6. [Troubleshooting](#troubleshooting)
7. [Advanced Topics](#advanced-topics)

---

## Overview

The OMCI Managed Entity (ME) schema is defined in JSON format based on ITU-T G.988 specification. The JSON schema automatically generates all necessary C header files for OMCI integration.

### Key Features

- **Category-based Files**: MEs organized by functional area (Equipment, ANI, Layer 2/3, Voice, etc.)
- **Profile-Based Compilation**: MEs grouped into CORE, Voice, and vendor profiles for conditional compilation
- **Auto-Generated Headers**: All C headers, structs, and constants generated from JSON
- **Schema Validation**: JSON Schema ensures data integrity

---

## Quick Start

### Build Everything

```bash
cd core/data-model
make
```

### Clean and Rebuild

```bash
cd core/data-model
make clean && make
```

**What `make clean` removes:**
- All auto-generated profile headers (`omcime_*_auto.h`)
- Schema files (`omci_schema_data.h/c`)
- Utility headers (`omci_objectid.h`, `omci_object.h`, `omci_objutil.h`)
- Build sentinel files

**What `make clean` preserves:**
- Manual files like `omcime_defs.h` and `omcime_defs_vdsp.h`
- JSON schema source files
- Python generator scripts

### Validate Schema

```bash
# Validate a single category file
python3 validate_schema.py omci_schema_eqpt.json

# Validate all category files
for f in omci_schema_*.json; do
    echo "Validating $f..."
    python3 validate_schema.py "$f"
done
```

---

## File Organization

### Source Files (JSON Schema)

```
core/data-model/
├── omci_schema_*.json      # ME definitions by category (multiple files)
├── omci_me_schema.json     # JSON Schema validation rules
├── omci_config.json        # OID allocation, profile config, and schema file list (schemaFiles)
├── omci_config_*.json      # Vendor configs when vendor OMCI enabled
├── omci_vendor_config.mk   # Symlink to omci_vendor_config_<name>.mk (created when BUILD_VENDOR_OMCI_NAME set)
├── omci_vendor_config.mk.example   # Template for vendor config
├── omci_vendor_config_*.mk         # Vendor-specific makefiles
├── generate_from_json.py   # Generator script
├── validate_schema.py      # Validation script
└── Makefile                # Build rules with sentinel file tracking
```

Schema files loaded are determined by the config(s) in use: `omci_config.json` lists core + voice in `schemaFiles`; each vendor config (e.g. `omci_config_vendor.json`) lists its schema file(s). If a vendor config is not included, its schema files are not loaded.

### Schema Category Files

The JSON schema is organized into **multiple category files** (`omci_schema_*.json`) for better maintainability. MEs are grouped by functional area, and each ME can be assigned to a profile (CORE, Voice, or a vendor profile).

| File | Category | Profile | Examples |
|------|----------|---------|----------|
| `omci_schema_eqpt.json` | Equipment | CORE | ONU-G, Circuit Pack, Software Image |
| `omci_schema_ani.json` | ANI | CORE | GEM Port, T-CONT, ANI-G |
| `omci_schema_l2data.json` | Layer 2 | CORE | MAC Bridge, VLAN Tagging, 802.1p |
| `omci_schema_l3data.json` | Layer 3 | CORE | IP Host, IPv6 Host, TCP/UDP Config |
| `omci_schema_eth.json` | Ethernet | CORE | Ethernet UNI, Ethernet PM |
| `omci_schema_tm.json` | Traffic Mgmt | CORE | Priority Queue, Traffic Scheduler |
| `omci_schema_voice.json` | Voice/VoIP | Voice | Voice Service Profile, SIP Config |
| `omci_schema_gen.json` | General | CORE | General Purpose Buffer |
| `omci_schema_moca.json` | MoCA | CORE | MoCA Ethernet UNI |
| `omci_schema_twdm.json` | TWDM | CORE | TWDM Channel |
| `omci_schema_misc.json` | Miscellaneous | CORE | Other MEs |
| `omci_schema_xyz.json` | Vendor | Vendor | Vendor-specific MEs (example) |

**Key Points:**
- **Category files** organize MEs by functional area (for easier maintenance)
- **Profile assignment** determines which header file the ME goes into
- Most MEs are in CORE profile (standard ITU-T G.988)
- Voice MEs use `X_ITU_ORG_VOICE_1` profile
- Vendor MEs use a vendor profile
- **Schema file selection** is config-driven: the generator loads only the schema files listed in the active config(s). `omci_config.json` has `schemaFiles` (core + voice); when a vendor config is included (via `omci_vendor_config.mk`), that config’s `schemaFiles` (e.g. `omci_schema_vendorvendor.json`) are also loaded. MEs are then grouped by profile for header generation.

### Generated Files

```
cmninc/
├── omci_objectid.h         # MDMOID constants (auto-generated)
├── omci_object.h           # C struct definitions (auto-generated)
├── omci_objutil.h          # Attribute bitfield unions (auto-generated)
├── omci_schema_data.h      # Schema data structures (auto-generated)
├── omcime_core_auto.h      # CORE profile MEs + tables + groups (auto-generated)
├── omcime_voice_auto.h     # Voice profile MEs + tables + groups (auto-generated)
├── omcime_*_auto.h         # Vendor profile headers (one per vendor config; auto-generated)
└── omcime_defs.h           # Main aggregator (manual)

core/schema_dm/
├── omci_schema_data.c      # Schema initialization (auto-generated)
└── omci_schema_init.c      # Manual initialization (NOT auto-generated)
```

**Note:** `omci_schema_init.c` is manually maintained and should NOT be modified by the generator.

### OID order and persistent MIB restoration {#oid-order-and-persistent-mib-restoration}

The **order** in which MEs are assigned OIDs (and thus the numeric values in `omci_objectid.h`) is important primarily for **persistent MIB restoration**.

- **Save:** The OMCI daemon saves the MIB delta to non-volatile storage with MEs in **sorted order by (OID, ME ID)** (see `omcid_persist.c`).
- **Restore:** On reboot, MEs are **restored sequentially** from the file in that same (OID, ME ID) order.
- **Pointer dependencies:** Many MEs have pointer attributes that reference other MEs (e.g. `GemInterworkingTp.GemPortNetCtpConnPtr` → `GemPortNetworkCtp`). The target ME must **exist before** the ME that points to it. So the schema must assign OIDs such that **pointed-to MEs always have lower OIDs** than the MEs that reference them.

**OID order** is determined by:
1. **Category order** — `categoryOrder` (and `categoryOrderAppend`) in `omci_config.json` (and vendor configs) define the order of category blocks.
2. **ME order within each category** — the order of MEs in the schema JSON files: schema files are loaded in sorted filename order, and within each file the `managedEntities` array order is used. Arrange MEs in each `omci_schema_*.json` so that pointer dependencies are satisfied (pointed-to MEs before MEs that reference them).

---

## Common Tasks

### Understanding Profiles

MEs are organized into **profiles** for conditional compilation:

| Profile | Flag | Description | Output File | ME Class Range |
|---------|------|-------------|-------------|----------------|
| `CORE` | Always included | Standard ITU-T G.988 MEs | `omcime_core_auto.h` | 0-65279 |
| `X_ITU_ORG_VOICE_1` | `DMP_X_ITU_ORG_VOICE_1` | Voice/VoIP MEs | `omcime_voice_auto.h` | 0-65279 |
| (vendor) | (from vendor config) | Vendor-specific MEs | `omcime_<suffix>_auto.h` | 65528-65535 |

**Each profile header contains:**
- `OMCI_ME_INFO_<PROFILE>_AUTO` - ME definitions (name, OID, flags, masks)
- `OMCI_TABLE_ATTR_INFO_<PROFILE>_AUTO` - Table attributes for MEs in this profile
- `OMCI_ME_GROUP_<PROFILE>_AUTO` - Categories for MEs in this profile

**To specify a profile for an ME:**
```json
{
  "meClass": 58,
  "name": "VoiceServiceProfile",
  "profile": "X_ITU_ORG_VOICE_1",
  ...
}
```

If `profile` is omitted, the ME defaults to `CORE` profile.

**Vendor ME Handling:**
- Vendor MEs typically use ME class range 65528-65535 (vendor range)
- Array indexing: `meClass - vendorMeClassStart` (e.g., 65528 → index 0)
- Matches `OMCI_ME_VEN_CLASS_START` in `omcicust_defs.h`
- G.988 spec defines full vendor range as 65280-65535

---

### Adding a New ME

**Step 1:** Choose the correct category file based on the ME's functional area (see table above).

**Step 2:** Add the ME definition to the `managedEntities` array:

```json
{
  "meClass": 999,
  "name": "MyNewME",
  "description": "G.988 Clause X.Y.Z - My New ME",
  "parent": "ItuTOrg",
  "createdByOnu": true,
  "includedInMibUpload": true,
  "attributes": [
    {
      "name": "MyAttribute",
      "type": "unsignedInt",
      "size": 2,
      "supportLevel": "ReadWrite",
      "defaultValue": "0",
      "minValue": 0,
      "maxValue": 65535,
      "mo": "mandatory",
      "supported": true,
      "description": "My attribute description"
    }
  ]
}
```

**Step 3:** Rebuild:

```bash
cd core/data-model
make clean && make
```

**Step 4:** Verify the generated files contain your new ME.

---

### Modifying an Existing ME

**Step 1:** Find the ME in the appropriate category file (search by ME name or class ID).

**Step 2:** Edit the JSON (attributes, flags, descriptions, etc.).

**Step 3:** Rebuild:

```bash
cd core/data-model
make clean && make
```

---

### Adding an Attribute to an Existing ME

**Step 1:** Locate the ME's `attributes` array.

**Step 2:** Add the new attribute at the correct position (attribute ID = array index):

```json
{
  "name": "NewAttribute",
  "type": "unsignedInt",
  "size": 4,
  "supportLevel": "ReadOnly",
  "defaultValue": "0",
  "mo": "optional",
  "supported": true,
  "description": "New attribute description"
}
```

**Step 3:** Rebuild and verify.

---

### Adding a Table Attribute

Table attributes represent variable-length arrays of entries.

```json
{
  "name": "MyTable",
  "type": "hexBinary",
  "size": 24,
  "supportLevel": "ReadWrite",
  "mo": "mandatory",
  "supported": true,
  "isTable": true,
  "tableObject": {
    "name": "MyTableObject",
    "entryAttributeName": "MyTableEntry"
  },
  "defaultValue": "00",
  "description": "My table - 24 bytes per entry"
}
```

**Key Points:**
- `size` specifies the size of **one entry** (not total size)
- `isTable: true` marks this as a table attribute
- `tableObject` defines the table object name and entry attribute name
- Generator automatically creates a separate MDMOID for the table object

---

## Schema Reference

### ME-Level Fields

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `meClass` | number | ✅ | ME class ID (0-65535) |
| `name` | string | ✅ | ME name in PascalCase (use full G.988 name for spec alignment) |
| `shortName` | string | ⬜ | Optional short name for C code (MDMOID_*, struct). When present, used for generated identifiers; `name` remains the long form for docs and paths (e.g. `name`: "EnhancedSecurityControl", `shortName`: "ESC") |
| `description` | string | ✅ | G.988 reference and description |
| `parent` | string | ✅ | Parent category name |
| `profile` | string | ⬜ | Profile name (defaults to "CORE") |
| `createdByOnu` | boolean | ✅ | ONU flag (true = ONU creates) |
| `includedInMibUpload` | boolean | ✅ | Include in MIB upload |
| `mibUploadBcAttribMask` | string | ⬜ | Hex mask (e.g., "0xF000") |
| `attributes` | array | ✅ | Array of attribute definitions |

### Attribute-Level Fields

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `name` | string | ✅ | Attribute name in PascalCase |
| `type` | string | ✅ | Data type (see table below) |
| `size` | number | ✅ | Size in bytes |
| `supportLevel` | string | ✅ | "ReadOnly" or "ReadWrite" |
| `defaultValue` | string | ✅ | Default value as string |
| `mo` | string | ✅ | "mandatory" or "optional" |
| `supported` | boolean | ✅ | true = supported |
| `description` | string | ✅ | Attribute description |
| `minValue` | number | ⬜ | Minimum value |
| `maxValue` | number | ⬜ | Maximum value |
| `setByCreate` | boolean | ⬜ | Can be set during create |
| `isTable` | boolean | ⬜ | Is this a table attribute |
| `tableObject` | object | ⬜ | Table object definition (if isTable) |

### Data Types

| JSON Type | C Type | Wire Size | Description |
|-----------|--------|-----------|-------------|
| `unsignedInt` | `UINT32` | 1-4 bytes | Unsigned integer |
| `int` | `SINT32` | 1-4 bytes | Signed integer |
| `boolean` | `UBOOL8` | 1 byte | Boolean value |
| `hexBinary` | `HEXBINARY` | N bytes | Binary data |
| `unsignedLong` | `UINT64` | 8 bytes | 64-bit unsigned |
| `string` | `char*` | N bytes | ASCII string |

### Default Value Formats

| Type | Format | Example |
|------|--------|---------|
| `hexBinary` | Hex digits | `"4252434D"` |
| `unsignedInt` | Decimal string | `"0"` or `"255"` |
| `int` | Decimal string | `"-100"` or `"100"` |
| `boolean` | Boolean string | `"true"` or `"false"` |
| `unsignedLong` | Decimal string | `"0000000000"` |
| `string` | Plain string | `"value"` |

---

## Troubleshooting

### Build Fails

**Check JSON Syntax:**
```bash
jq . omci_schema_eqpt.json
# or use online validator: https://jsonlint.com/
```

**Common Issues:**
- Missing comma between array elements
- Trailing comma after last element
- Unmatched brackets or braces
- Missing required fields

**Verify Required Fields:**
- Every ME must have: `meClass`, `name`, `description`, `parent`, `createdByOnu`, `includedInMibUpload`, `attributes`
- Every attribute must have: `name`, `type`, `size`, `supportLevel`, `defaultValue`, `mo`, `supported`

**Check for Duplicate ME Class IDs:**
```bash
grep -h '"meClass"' omci_schema_*.json | sort | uniq -d
```

### Missing MDMOID

**Symptoms:** Compilation error: `'MDMOID_XXX' undeclared`

**Solutions:**
1. Check that ME name follows PascalCase convention
2. Verify ME is in the correct category file
3. Rebuild with `make clean && make`
4. Check for special naming cases in `generate_from_json.py`

### Struct Field Wrong Type

**Symptoms:** Compilation error: incompatible types

**Solutions:**
1. Check `type` field in JSON matches expected C type
2. Verify `size` matches type (e.g., `unsignedInt` with `size: 4` → `UINT32`)
3. See type mapping table above

### Attribute Not in Generated Struct

**Symptoms:** Compilation error: no member named 'xxx'

**Solutions:**
1. Verify attribute exists in JSON schema
2. Check attribute name spelling (case-sensitive)
3. Rebuild with `make clean && make`
4. Check that attribute is not marked as a table (tables have separate handling)

### Adding a New Profile

To add a new profile (e.g., for a new vendor or feature set):

**Step 1:** Add the profile to `omci_config.json`:

```json
"profiles": {
  "CORE": { ... },
  "X_ITU_ORG_VOICE_1": { ... },
  "X_CT_COM_OMCI_1": { ... },
  "X_MY_VENDOR_1": {
    "flag": "DMP_X_MY_VENDOR_1",
    "macroSuffix": "MYVENDOR",
    "outputFileName": "omcime_myvendor_auto.h",
    "description": "My vendor-specific MEs"
  }
}
```

**Step 2:** Tag MEs with the new profile in JSON schema files:

```json
{
  "meClass": 65280,
  "name": "MyVendorME",
  "profile": "X_MY_VENDOR_1",
  ...
}
```

**Step 3:** Update `cmninc/omcime_defs.h` to include the new profile:

```c
#ifdef DMP_X_MY_VENDOR_1
  #include "omcime_myvendor_auto.h"
  #define OMCI_ME_INFO_MYVENDOR OMCI_ME_INFO_MYVENDOR_AUTO
  #define OMCI_TABLE_ATTR_INFO_MYVENDOR OMCI_TABLE_ATTR_INFO_MYVENDOR_AUTO
  #define OMCI_ME_GROUP_MYVENDOR OMCI_ME_GROUP_MYVENDOR_AUTO
#else
  #define OMCI_ME_INFO_MYVENDOR
  #define OMCI_TABLE_ATTR_INFO_MYVENDOR
  #define OMCI_ME_GROUP_MYVENDOR
#endif
```

**Step 4:** Update `omciutil/omciutl_mib.c` arrays:

```c
static const omciMeInfo_t omciMeInfo[] = {
};

static const OmciTableAttrInfo_t omciTableAttrInfo[] = {
};

static const OmciMeGroupInfo_t omciMeGroup[] = {
};
```

**Step 5:** Rebuild:

```bash
cd core/data-model
make clean && make
```

The generator will automatically create `omcime_myvendor_auto.h` with all MEs tagged with `X_MY_VENDOR_1`.

---

## Advanced Topics

### OID Allocation and Profile Configuration

The `omci_config.json` file controls OID allocation and profile settings:

```json
{
  "version": "1.0",
  "description": "OMCI ME OID allocation and profile configuration",
  "oidAllocation": {
    "baseOid": 2100,
    "comment": "Base OID for MDMOID_ITU_T_ORG. Categories, MEs, and table objects are allocated sequentially from this base."
  },
  "vendorMeClassStart": 65528,
  "comment": "Vendor ME array indexing starts at 65528 (matches OMCI_ME_VEN_CLASS_START in omcicust_defs.h). G.988 spec defines vendor range as 65280-65535.",
  "profiles": {
    "CORE": {
      "description": "Standard ITU-T G.988 MEs (always included)",
      "macroSuffix": "CORE",
      "outputFileName": "omcime_core_auto.h"
    },
    "X_ITU_ORG_VOICE_1": {
      "flag": "DMP_X_ITU_ORG_VOICE_1",
      "macroSuffix": "VOICE",
      "outputFileName": "omcime_voice_auto.h",
      "description": "ITU-T Voice Services (VoIP, SIP, H.248)"
    }
  }
}
```

**Key Points:**
- **`schemaFiles`** (array of strings) in each config lists the schema JSON files to load. The generator loads only these files; if a config is not included (e.g. vendor config when vendor OMCI is disabled), its schema files are not loaded. Core config lists core + voice; vendor configs list their schema file(s) (e.g. `omci_schema_vendor.json`).
- **`categoryOrder`** (and vendor `categoryOrderAppend`) define the order of categories for OID allocation. Within each category, ME order follows the order in the schema JSON files (load order + `managedEntities` array order).
- `baseOid` (default: 2100) is the starting OID for `MDMOID_ITU_T_ORG`
- Category structs, ME structs, and table objects are allocated sequentially from this base
- `vendorMeClassStart` (optional; default: 65528) defines the starting ME class for vendor ME array indexing. Often set in vendor configs (e.g. `omci_config_vendor.json`).
  - G.988 spec defines vendor range as 65280-65535
  - Matches `OMCI_ME_VEN_CLASS_START` when using the default
- `MDMOID_FAKE_PARENT` (65535) is hardcoded and not affected by this config
- Each profile defines its feature flag, macro suffix, and output filename

### Build System Details

The `Makefile` uses a **sentinel file approach** for efficient dependency tracking. The generator is invoked with the config file(s) (core + optional vendor via `omci_vendor_config.mk`). Schema files to load come from each config’s `schemaFiles`; only configs that are included contribute their schema files, so vendor schema (e.g. `omci_schema_vendor.json`) is not loaded when vendor OMCI is disabled.

**Key Features:**
- **Sentinel file** (`core/data-model/.profile_headers_generated`) marks that the generator run completed and all outputs are up to date. It is needed because the generator produces many files in one pass; Make uses this single target instead of tracking each output separately.
- **Config-driven schema list**: `omci_config.json` and any included vendor config list their schema files in `schemaFiles`; the generator loads only those files
- **Wildcard pattern** (`omcime_*_auto.h`) safely removes only auto-generated files
- **Dependency tracking** ensures headers regenerate when any JSON schema or config changes
- **Generic design** automatically handles new profiles without Makefile changes
- **Single generator invocation** creates all output files in one pass for consistency

---

### Generator Command-Line Usage

The generator can be invoked directly for testing or custom builds:

```bash
# Basic usage (generates all files; run from core/data-model)
./generate_from_json.py . \
    --config omci_config.json \
    --output-header ../../cmninc/omcime_defs_core.h \
    --output-schema-h ../../cmninc/omci_schema_data.h \
    --output-schema-c ../schema_dm/omci_schema_data.c \
    --output-objectid ../../cmninc/omci_objectid.h \
    --output-object ../../cmninc/omci_object.h \
    --output-objutil ../../cmninc/omci_objutil.h
```

- **Input:** Config file(s) via `--config` (e.g. `omci_config.json` and, when present, vendor config from `omci_vendor_config.mk`). Schema files are taken from each config's `schemaFiles`; `omci_me_schema.json` is used for validation when available.
- **Output:** Profile headers `omcime_*_auto.h` (one per profile), `omci_schema_data.h` (in cmninc), `omci_schema_data.c` (in core/schema_dm), `omci_objectid.h`, `omci_object.h`, `omci_objutil.h` (in cmninc).

**Note:** The Makefile passes the correct config(s) and paths. Direct invocation is rarely needed.

### Query Schema Data with jq

**List all MEs:**
```bash
jq '.managedEntities[] | {meClass, name, parent}' omci_schema_eqpt.json
```

**Count attributes per ME:**
```bash
jq '.managedEntities[] | {name, attrCount: (.attributes | length)}' omci_schema_eqpt.json
```

**Find attributes by type** (one or more files):
```bash
jq '.managedEntities[].attributes[] | select(.type == "hexBinary") | .name' omci_schema_eqpt.json omci_schema_ani.json
```

**Find unsupported attributes** (single file; for multiple files, run in a loop):
```bash
jq '.managedEntities[] | .name as $me | .attributes[] | select(.supported == false) | {me: $me, attr: .name}' omci_schema_eqpt.json
```

**List MEs by profile** (single file, e.g. voice):
```bash
jq '.managedEntities[] | select(.profile == "X_ITU_ORG_VOICE_1") | {meClass, name}' omci_schema_voice.json
```

**Count MEs per profile** (single category file):
```bash
jq '[.managedEntities[] | .profile // "CORE"] | group_by(.) | map({profile: .[0], count: length})' omci_schema_eqpt.json
```

**List all profiles in config:**
```bash
jq '.profiles | keys[]' omci_config.json
```

### Naming Conventions

**ME Names:**
- PascalCase (e.g., `OnuG`, `MacBridgeServiceProfile`). Use the full G.988 name in the `name` field for spec alignment.
- Optional `shortName`: when set, the generator uses it for MDMOID and struct names (e.g. `name`: "EnhancedSecurityControl", `shortName`: "ESC" → `MDMOID_ESC`, `ESCObject`). Documentation and paths still use `name`.
- Without `shortName`, `name` is converted to UPPER_SNAKE_CASE for MDMOID (e.g., `MDMOID_ONU_G`, `MDMOID_MAC_BRIDGE_SERVICE_PROFILE`)

**Attribute Names:**
- PascalCase in JSON (e.g., `VendorId`, `MaxAge`)
- Converted to camelCase for C struct fields (e.g., `vendorId`, `maxAge`)
- Acronyms preserved (e.g., `CIR` stays `CIR`, not `cir`)

**Generated File Names:**
- Auto-generated files use `_auto` suffix: `omcime_<profile>_auto.h`
- Manual files have no suffix: `omcime_defs.h`, `omcime_defs_vdsp.h`
- Maximum of three underscores for readability
- Examples:
  - `omcime_core_auto.h` - Auto-generated CORE profile (standard ITU-T G.988 MEs)
  - `omcime_voice_auto.h` - Auto-generated Voice profile (VoIP/SIP MEs)
  - `omcime_<suffix>_auto.h` - Auto-generated vendor profile (from vendor config)
  - `omcime_defs.h` - Manual aggregator header (includes all profiles conditionally)
  - `omcime_defs_vdsp.h` - Manual VDSP-specific definitions

**Profile Naming Convention:**
- Profile names in JSON: `CORE`, `X_ITU_ORG_VOICE_1`, plus vendor profile names from vendor config
- Macro suffixes: `CORE`, `VOICE`, and vendor suffix (from config)
- Output filenames: `omcime_core_auto.h`, `omcime_voice_auto.h`, `omcime_<suffix>_auto.h`

**Special Cases:**
- Vendor MEs use `vendorMeClassStart` (e.g. 65528) for array indexing
- Table objects get auto-generated OIDs and struct names

### Generator Internals

The generator (`generate_from_json.py`) performs the following steps:

1. **Load configuration** from the config file(s) (profiles, OID allocation, vendor ME class start, category order, and **schemaFiles** — the list of schema JSON files to load)
2. **Load JSON schema files** listed in each config’s `schemaFiles` (only configs that are included contribute; e.g. without vendor config, `omci_schema_vendor.json` is not loaded)
3. **Validate schema** (optional, can use `validate_schema.py` separately)
4. **Generate MDMOID constants** in `omci_objectid.h`:
   - Category OIDs (e.g., `MDMOID_EQUIPMENT_MANAGEMENT`)
   - ME OIDs (e.g., `MDMOID_ONU_G`)
   - Table object OIDs (e.g., `MDMOID_MULTICAST_OPERATIONS_PROFILE_DYNAMIC_ACCESS_CONTROL_LIST_TABLE`)
5. **Generate C structs** in `omci_object.h`:
   - Category structs (e.g., `EquipmentManagementObject`)
   - ME structs (e.g., `OnuGObject`)
   - Table object structs (e.g., `MulticastOperationsProfileDynamicAccessControlListTableObject`)
6. **Generate attribute unions** in `omci_objutil.h`:
   - Bitfield unions for each ME's attributes (e.g., `OnuGAttrBits`)
7. **Generate profile-specific headers** (one per profile):
   - `omcime_core_auto.h` - CORE profile MEs (standard ITU-T G.988)
   - `omcime_voice_auto.h` - Voice profile MEs (VoIP/SIP)
   - `omcime_<suffix>_auto.h` - Vendor profile MEs (one per vendor config)
8. **Generate schema data** in `omci_schema_data.h/c`:
   - `OmciParamInfo_t` arrays (per-profile)
   - OMCI ME attribute offset calculations (`offsetInMe`)
   - Note: `offsetInObject` calculated at compile time in `omci_schema_init.c`

**Profile-Specific Generation:**
- MEs are grouped by their `profile` field (defaults to "CORE" if omitted)
- Each profile header contains three macros:
  - `OMCI_ME_INFO_<SUFFIX>_AUTO` - ME definitions (name, OID, flags, masks)
  - `OMCI_TABLE_ATTR_INFO_<SUFFIX>_AUTO` - Table attribute metadata (OID, mask, size)
  - `OMCI_ME_GROUP_<SUFFIX>_AUTO` - Category/group metadata (OID, name)
- The main aggregator `omcime_defs.h` includes these headers conditionally based on feature flags
- Profile headers use `_AUTO` suffix to distinguish from manual files

---

## References

- **ITU-T G.988** - ONU management and control interface (OMCI) specification
- **JSON Schema** - https://json-schema.org/
- **Python jsonschema** - https://python-jsonschema.readthedocs.io/
- **jq Manual** - https://stedolan.github.io/jq/manual/
