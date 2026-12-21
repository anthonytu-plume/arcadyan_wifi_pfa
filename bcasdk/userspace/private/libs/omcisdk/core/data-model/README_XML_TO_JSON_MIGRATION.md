# XML to JSON Migration (For Customers)

This guide helps you migrate OMCI ME definitions from the Data Model XML format to the JSON-based schema format used by the OMCI SDK.

## Migration Tool

**Use:** `convert_xml_to_json.pl` (production migration tool)

**Command syntax:**
```bash
./convert_xml_to_json.pl [options] [xml_file] [header_file] [json_file] [schema_file]
```

### Input

- **XML file (required):** Full Data Model XML (e.g. `cms-dm-gpon.xml`) with `<object>` and `<parameter>` elements, G.988 paths, and optional table-object definitions.
- **C header file (optional):** e.g. `omcime_defs.h`. When provided, ME names, flags, parent, and `nbrInstancesUpload` are taken from the header and override XML where applicable.

### Output

The script writes a JSON file containing:

- **Top level:** `category`, `version`, `generatedDate`, `managedEntities`
- **Per ME:** `meClass`, `name`, `description` (from XML when present), `createdByOnu` (default: false), `includedInMibUpload` (default: true), `attributes`
- **Per attribute:** `name`, `type`, `size`, `supportLevel`, `defaultValue`, and when applicable `mo`, `supported`, `setByCreate`, `isTable`, `tableObject` with `name` and `entryAttributeName` (derived from table objects in the XML)

The output is compatible with `generate_from_json.py` and `omci_me_schema.json`.

## Options

| Option | Description |
|--------|-------------|
| `--xml=FILE` | XML input file (default: ../data-model/cms-dm-gpon.xml) |
| `--header=FILE` | C header file (default: ../../cmninc/omcime_defs.h) |
| `--json=FILE` | JSON output file (default: omci_me_data.json) |
| `--schema=FILE` | JSON schema file for validation (default: omci_me_schema.json) |
| `--category=NAME` | Category name for JSON output (default: AllManagedEntities) |
| `--validate` | Run schema validation after conversion (off by default) |
| `--verbose` | Enable verbose output (table objects, ME names, etc.) |
| `--help`, `-h` | Show help message |
| `--version` | Show version information |

Full usage:
```bash
./convert_xml_to_json.pl --help
```

## Common Use Cases

| Task | Command |
|------|---------|
| **Convert with defaults** | `./convert_xml_to_json.pl cms-dm-gpon.xml ../../cmninc/omcime_defs.h output.json` |
| **Custom category** | `./convert_xml_to_json.pl --xml=cms-dm-gpon.xml --json=out.json --category=VendorMEs` |
| **Verbose + validate** | `./convert_xml_to_json.pl --xml=in.xml --json=out.json --verbose --validate` |

**Note:** The tool converts the entire XML file. Selective migration by ME class or a dry-run (preview without writing) is not built in. To work with a subset of MEs, filter or edit the input XML, or post-process the generated JSON. Use `--verbose` to inspect which MEs and table objects are processed.

## Quick Start Workflow

```bash
# 1. Run conversion (from core/data-model)
./convert_xml_to_json.pl --xml=cms-dm-gpon.xml --json=omci_me_data.json --verbose

# 2. Optionally validate
python3 validate_schema.py omci_me_data.json omci_me_schema.json

# 3. Review and edit the JSON if needed
#    - Adjust createdByOnu / includedInMibUpload per ME if required
#    - Verify attribute types and tableObject names

# 4. Generate C headers (or run "make" from core/data-model)
./generate_from_json.py . \
    --config omci_config.json \
    --output-header ../../cmninc/omcime_defs_core.h \
    --output-schema-h ../../cmninc/omci_schema_data.h \
    --output-schema-c ../schema_dm/omci_schema_data.c \
    --output-objectid ../../cmninc/omci_objectid.h \
    --output-object ../../cmninc/omci_object.h \
    --output-objutil ../../cmninc/omci_objutil.h

# 5. Rebuild
cd ../../..
make clean && make
```

## XML Format Expected

The script expects **full Data Model XML** (e.g. `cms-dm-gpon.xml`), not a simplified text schema. Typical structure:

- Root and hierarchy nodes.
- **ME objects:** `<object name="...G_988.Category.MeName.{i}...." shortObjectName="...Object">` with optional `meClass` or a following `<description>` containing “ME Class value N”.
- **Parameters:** `<parameter name="..." type="..." supportLevel="..." ... />` with optional `<description>`.
- **Table objects:** Separate `<object>` blocks with paths like `...MeName.{i}.TableAttrName.{i}.` and `shortObjectName="...TableObject"`; the first parameter after `ManagedEntityId` is used as the table entry attribute name.

## XML File Requirements (ME Recognition)

For the converter to treat an `<object>` as a **Managed Entity** and include it in the JSON output, **one** of the following must be true:

1. **Explicit ME class:** The object tag has a **`meClass="N"`** attribute (e.g. `meClass="256"`), where N is the ME class ID (0–65535).

2. **G.988 style:** The object has **`specSource="G_988"`** and the **next line** in the file is a `<description>` that contains the text **`ME Class value N`** (e.g. `Clause 9.1.1, ME Class value 256.`). The script uses N as the ME class.

If neither condition is met, the object is **not** recognized as an ME and is skipped. The JSON will then have no (or fewer) managed entities than expected.

**Vendor/custom XML (e.g. `specSource="Custom"`):** Such objects do not use the G.988 description line. Add **`meClass="N"`** to each ME object so the converter includes them. Example:

```xml
<object name="...G_988.CTC.OnuCapability.{i}." shortObjectName="OnuCapabilityObject"
        specSource="Custom" profile="X_CT_COM_OMCI:1" supportLevel="DynamicInstances" meClass="256" />
```

Use `--verbose` when running the converter to confirm which MEs are parsed (e.g. "Parsing ME: OnuCapability (class 256)").

## JSON Format Generated

```json
{
  "version": "1.0",
  "category": "AllManagedEntities",
  "generatedDate": "2026-02-13T12:00:00Z",
  "managedEntities": [
    {
      "meClass": 49,
      "name": "MacBridgePortFilterTableData",
      "description": "Clause 9.3.6, ME Class value 49.",
      "createdByOnu": false,
      "includedInMibUpload": true,
      "attributes": [
        {
          "name": "MacFilterTable",
          "type": "hexBinary",
          "size": 8,
          "supportLevel": "ReadWrite",
          "defaultValue": "00",
          "isTable": true,
          "tableObject": {
            "name": "MacFilterTableObject",
            "entryAttributeName": "MacFilterEntry"
          }
        }
      ]
    }
  ]
}
```

## Post-Migration Checklist

- [ ] Review `createdByOnu` (true if ONU creates instances)
- [ ] Review `includedInMibUpload` (false to exclude from MIB upload)
- [ ] Verify attribute types and sizes (e.g. run `validate_schema.py` with `--validate` or after conversion)
- [ ] Place JSON in `core/data-model/` as needed for your build
- [ ] Regenerate C headers and rebuild project

## Dependencies

- Perl 5.20 or later
- Core Perl modules: `JSON::PP`, `Getopt::Long`, `File::Basename`, `Carp`
- Optional: `jq` for consistent JSON key ordering (script warns if missing)

For full script documentation: `perldoc convert_xml_to_json.pl`
