#
# Generate OMCI ME C header and schema data from JSON.
# omcime_xyz_auto.h is produced by generate_from_json.py from the JSON
# schema data files. This target is run as part of the omcisdk build.
#

# Include omcisdk make.defs so BUILD_VENDOR_OMCI_NAME is set when building
# from top-level (core does not include make.defs before invoking this dir).
DATA_MODEL_DIR := $(CURDIR)
OMCISDK_DIR := $(abspath $(DATA_MODEL_DIR)/../..)
-include $(OMCISDK_DIR)/make.defs

# Input: Current directory (contains omci_schema_*.json files)
JSON_INPUT ?= .

# Schema file list is read from config (omci_config.json, omci_config_vendor.json)
# via schemaFiles. If omci_config_vendor.json is not in CONFIG_JSON,
# omci_schema_vendor.json is not loaded.
# Voice (omci_schema_voice.json) is always included via omci_config.json schemaFiles.

# All JSON schema files (for dependency tracking; generator loads subset per config)
JSON_FILES := $(wildcard omci_schema_*.json)

# Output directories
SCHEMA_DM_DIR := $(realpath ../schema_dm)
CMNINC_DIR := $(realpath ../../cmninc)

# Outputs
# - Profile headers are determined dynamically from omci_config.json
#   The generator creates omcime_defs_*.h files (e.g., core, voice)
#   based on the profiles defined in the configuration
# - Schema data header goes to cmninc/ (included by other code)
# - Schema data C file goes to core/schema_dm/ (built into schema_dm.a)
# - Object ID/structure headers go to cmninc/>
#
# Sentinel file: marks that the generator run completed (all outputs up to date).
PROFILE_HEADERS_SENTINEL := $(DATA_MODEL_DIR)/.profile_headers_generated
SCHEMA_H := $(CMNINC_DIR)/omci_schema_data.h
SCHEMA_C := $(SCHEMA_DM_DIR)/omci_schema_data.c
OBJECTID_H := $(CMNINC_DIR)/omci_objectid.h
OBJECT_H := $(CMNINC_DIR)/omci_object.h
OBJUTIL_H := $(CMNINC_DIR)/omci_objutil.h

# Configuration files: core + optional vendor (omci_vendor_config.mk symlink)
CONFIG_JSON := omci_config.json
# Auto-create omci_vendor_config.mk only when BUILD_VENDOR_OMCI_NAME is set (from build).
$(shell n="$(BUILD_VENDOR_OMCI_NAME)"; \
    [ -f omci_vendor_config.mk ] || { \
        [ -n "$$n" ] && [ -f "omci_vendor_config_$$n.mk" ] \
            && ln -sf "omci_vendor_config_$$n.mk" omci_vendor_config.mk; \
    })
-include omci_vendor_config.mk
CONFIG_JSON += $(OMCI_VENDOR_CONFIGS)

# Generator and schema
GENERATOR := ./generate_from_json.py
SCHEMA_JSON := omci_me_schema.json

.PHONY: all clean

all: $(PROFILE_HEADERS_SENTINEL) $(OBJECTID_H) $(OBJECT_H) $(OBJUTIL_H)

# Generate all profile headers (determined by CONFIG_JSON)
# Voice/SIP/MGCP schemas always loaded from omci_config.json; Vendor schema
# from vendor config (omci_vendor_config.mk).
# NOTE: omci_schema_init.c is manually maintained, not generated
$(PROFILE_HEADERS_SENTINEL): $(JSON_FILES) $(GENERATOR) $(SCHEMA_JSON) $(CONFIG_JSON)
	$(GENERATOR) $(JSON_INPUT) \
		$(foreach cfg,$(CONFIG_JSON),--config $(cfg)) \
		--output-header $(CMNINC_DIR)/omcime_defs_core.h \
		--output-schema-h $(SCHEMA_H) \
		--output-schema-c $(SCHEMA_C) \
		--output-objectid $(OBJECTID_H) \
		--output-object $(OBJECT_H) \
		--output-objutil $(OBJUTIL_H)
	@touch $(PROFILE_HEADERS_SENTINEL)

# Other generated files are created together with profile headers
$(OBJECTID_H) $(OBJECT_H) $(OBJUTIL_H): $(PROFILE_HEADERS_SENTINEL)
	@# Already generated

clean:
	@echo "Cleaning JSON-generated files..."
	@# Remove only auto-generated profile headers (*_auto.h pattern)
	@# Manual files like omcime_defs.h and omcime_defs_vdsp.h are NOT removed
	rm -f $(CMNINC_DIR)/omcime_*_auto.h
	rm -f omcime_*_auto.h
	@# Remove auto-created vendor config symlink (recreated on next make)
	rm -f omci_vendor_config.mk
	@# Remove old schema data files (from previous build that put them in wrong location)
	rm -f omci_schema_data.c omci_schema_data.h
	rm -f $(SCHEMA_H)
	rm -f $(SCHEMA_C)
	rm -f $(OBJECTID_H) $(OBJECT_H) $(OBJUTIL_H)
	rm -f $(PROFILE_HEADERS_SENTINEL)
	@echo ""
