# OMCI CTC Vendor Configuration
#
# This file enables CTC (China Telecom) vendor-specific OMCI extensions.
#
# To enable CTC support:
#   1. Copy or symlink this file to: omci_vendor_config.mk
#      Example: ln -sf omci_vendor_config_ctc.mk omci_vendor_config.mk
#   2. Run make clean && make in this directory
#
# CTC Managed Entities:
#   - OnuCapability (ME Class 0xF001)
#   - Loid (ME Class 0xF002)
#   - ExtendedMulticastOperationsProfile (ME Class 0xF003)
#
# Files required for CTC build:
#   - omci_config_ctc.json (CTC profile configuration)
#   - omci_schema_ctc.json (CTC ME definitions)
#
# Adding omci_config_ctc.json to CONFIG_JSON causes the generator to load it and
# its schemaFiles (omci_schema_ctc.json). No OMCI_SCHEMA_DEFINES needed.

OMCI_VENDOR_CONFIGS := omci_config_ctc.json
