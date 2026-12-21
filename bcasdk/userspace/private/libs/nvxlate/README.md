# NVRAM Translation Library (`libnvxlate`)

## 1. Overview

The `libnvxlate` library is a unified, two-layer translation library designed to consolidate and replace duplicate NVRAM-to-backend database translation code across multiple Broadcom CPE Applications (BCA) SDK libraries (specifically  `nvramuci`, `nvramodl` and perhaps `wlmdm` in the future). 

By abstracting common translation, staging, and validation logic into a single shared library, `libnvxlate` eliminates  duplicated code, ensures that bug fixes apply universally to all backends, and reduces the effort required to implement new backends (such as prpl ODL) to a minimal backend-specific implementation.

---

## 2. Architecture

The library is structured as a **two-layer architecture** separating common, database-agnostic NVRAM logic from database-specific storage and retrieval operations.

### High-Level Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                           nvram_api.c                                   │
│                      (caller - unchanged)                               │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                    UPPER LAYER: nvxlate (shared library)                │
│                                                                         │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │  nvxlate_api.c - Common API                                     │   │
│  │  • nvxlate_init() / nvxlate_destroy()                          │   │
│  │  • nvxlate_set() / nvxlate_get() / nvxlate_unset()            │   │
│  │  • Uses staged library for uncommitted changes                  │   │
│  │  • nvxlate_commit() / nvxlate_dump() / nvxlate_getall()       │   │
│  └─────────────────────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │  nvxlate_conv.c - Common Conversion Logic                       │   │
│  │  • Priority: unset → special → mapped → unmapped                │   │
│  │  • Transaction: prepare_save() → foreach() → save()            │   │
│  │  • Calls backend via NvxlateBackendOps interface                │   │
│  └─────────────────────────────────────────────────────────────────┘   │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │  nvxlate_nvn.c / nvxlate_chanspec.c - Utilities                 │   │
│  │  • NVN name parsing (wl%d.%d_XXX)                               │   │
│  │  • Chanspec string ↔ structure conversion                       │   │
│  └─────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    │ NvxlateBackendOps (function pointers)
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                    LOWER LAYER: Backend Implementations                 │
│                                                                         │
│  ┌───────────────┐  ┌───────────────┐  ┌───────────────┐              │
│  │  wlmdm_be.c   │  │ nvramuci_be.c │  │ nvramodl_be.c │              │
│  │  (MDM)        │  │  (UCI)        │  │  (ODL)        │              │
│  ├───────────────┤  ├───────────────┤  ├───────────────┤              │
│  │ special_*()   │  │ special_*()   │  │ special_*()   │              │
│  │ mapped_*()    │  │ mapped_*()    │  │ mapped_*()    │              │
│  │ unmapped_*()  │  │ unmapped_*()  │  │ unmapped_*()  │              │
│  │ unset_*()     │  │ unset_*()     │  │ unset_*()     │              │
│  │ commit()      │  │ commit()      │  │ commit()      │              │
│  └───────────────┘  └───────────────┘  └───────────────┘              │
│         │                   │                   │                      │
│         ▼                   ▼                   ▼                      │
│     ┌───────┐          ┌───────┐          ┌───────┐                   │
│     │  MDM  │          │  UCI  │          │  ODL  │                   │
│     └───────┘          └───────┘          └───────┘                   │
└─────────────────────────────────────────────────────────────────────────┘
```

### Layer Responsibilities

| Component / Feature | Upper Layer (`nvxlate`) | Lower Layer (Backend) |
|---------------------|:-----------------------:|:---------------------:|
| **Staged File Handling** | Yes (`libstaged`) | No |
| **API Layer (init/set/get/commit)** | Yes | No |
| **Conversion Priority Logic** | Yes | No |
| **NVN Name Parsing** | Yes | No |
| **Chanspec Parsing/Formatting** | Yes | No |
| **Special Mappings (Complex Logic)** | No | Yes |
| **Mapped Parameters (1:1 Tables)** | No | Yes |
| **Unmapped Storage (JSON Catch-all)** | No | Yes |
| **Unset List Tracking** | No | Yes |
| **Persistent Commit** | No | Yes |

---

## 3. Upper Layer (Common Core)

The upper layer is compiled into `libnvxlate.so` and handles all database-agnostic operations.

### 3.1 API Layer (`nvxlate_api.c`)
Exposes the main entry points for callers. It manages uncommitted changes in memory and on disk via a staged file path (`/tmp/nvm_staged`) using the `libstaged` library.
* **`nvxlate_init()`**: Initializes the staged file and loads the backend plugin dynamically via `dlopen("libnvram_backend.so")` if no backend was registered statically.
* **`nvxlate_get()`**: Checks `/tmp/nvm_staged` first for any uncommitted changes. If not found (or if not marked as unset), it delegates the lookup to the conversion layer.
* **`nvxlate_set()` / `nvxlate_unset()`**: Writes changes directly to the staged file. Unsetting is represented as setting the variable's value to `NULL`.
* **`nvxlate_commit()`**: Executes a robust **three-phase commit transaction** to apply staged changes to the backend:
  1. **Prepare Phase**: Calls `nvxlate_conv_prepare_save()` to load the current backend state (unmapped list and unset list) into memory.
  2. **Apply Phase**: Iterates over each staged change and applies them sequentially via `nvxlate_conv_set()` or `nvxlate_conv_unset()`.
  3. **Commit Phase**: Saves the updated lists back to the backend database and calls the backend's `commit()` callback to persist the changes.

### 3.2 Conversion Layer (`nvxlate_conv.c`)
Implements the priority-based lookup and modification logic.

* **GET Priority**:
  1. **Unset List**: Checks if the variable is in the unset list. If present, returns `NVXLATE_NOT_FOUND` immediately (masking any backend values).
  2. **Special Handlers**: Invokes the backend's custom handler for complex multi-field variables (e.g., chanspec).
  3. **Mapped Parameters**: Queries the backend's 1:1 mapping table.
  4. **Unmapped Storage**: Queries the catch-all JSON object stored in the backend for any unknown variables.

* **SET Priority**:
  1. **Unset List**: Removes the variable from the unset list to re-enable it.
  2. **Special Handlers**: Attempts to set the variable via the backend's special handler.
  3. **Mapped Parameters**: Attempts to set the variable via the backend's 1:1 mapping table.
  4. **Unmapped Storage**: Adds the variable to the in-memory unmapped JSON object.

* **UNSET Behavior**:
  * **Special Handlers**: Delegates to the backend's special unset handler.
  * **Mapped Parameters**: Attempts to delete the parameter from the backend directly. If unsupported, adds the variable to the unset list to mask it.
  * **Unmapped Storage**: Deletes the key-value pair from the in-memory unmapped JSON object.

### 3.3 NVN Module (`nvxlate_nvn.c`)
Provides utilities for parsing and generating NVRAM variable names conforming to the Broadcom wireless naming pattern (`wl%d[.%d]_XXX`):
* `nvxlate_nvn_disassemble()`: Parses names like `"wl0.1_ssid"` into radio index `0`, VIF index `1`, and configuration name `"ssid"`.
* `nvxlate_nvn_generate()`: Generates formatted NVRAM names from a pattern and indices.
* `nvxlate_nvn_is_wl_format()`: Validates whether a variable name follows the wireless pattern.

### 3.4 Chanspec Module (`nvxlate_chanspec.c`)
Handles parsing and formatting of wireless channel specifications (chanspecs) across 2.4GHz, 5GHz, and 6GHz bands, supporting bandwidths up to 320MHz.
* `nvxlate_chanspec_parse()`: Parses strings like `"6g33/320-1"` into a structured `NvxlateChanspec` representation.
* `nvxlate_chanspec_to_string()`: Serializes an `NvxlateChanspec` structure back into a standard string representation.

---

## 4. Lower Layer (Backend Interface)

The lower layer consists of database-specific implementations registering themselves via the `NvxlateBackendOps` structure defined in `nvxlate_backend.h`.

### The `NvxlateBackendOps` Interface

```c
typedef struct nvxlate_backend_ops {
    /* Initialization & Cleanup */
    NvxlateRet (*init)(void);
    void (*cleanup)(void);
    
    /* Special Handlers (complex multi-field mappings) */
    NvxlateRet (*special_get)(const char *nvname, char *value, size_t size);
    NvxlateRet (*special_set)(const char *nvname, const char *value);
    NvxlateRet (*special_unset)(const char *nvname);
    NvxlateRet (*special_foreach)(nvxlate_foreach_func func, void *data);
    
    /* Mapped Parameters (1:1 nvram-to-backend mappings) */
    NvxlateRet (*mapped_get)(const char *nvname, char *value, size_t size);
    NvxlateRet (*mapped_set)(const char *nvname, const char *value);
    NvxlateRet (*mapped_unset)(const char *nvname);
    bool (*mapped_is_mapped)(const char *nvname);
    NvxlateRet (*mapped_foreach)(nvxlate_foreach_func func, void *data);
    
    /* Unmapped Storage (catch-all for unknown nvrams) */
    NvxlateRet (*unmapped_load)(char **list);
    NvxlateRet (*unmapped_save)(const char *list);
    NvxlateRet (*unmapped_get)(const char *list, const char *nvname, char *value, size_t size);
    NvxlateRet (*unmapped_set)(char **list, const char *nvname, const char *value);
    NvxlateRet (*unmapped_unset)(char **list, const char *nvname);
    NvxlateRet (*unmapped_foreach)(nvxlate_foreach_func func, void *data);
    
    /* Unset List Management */
    NvxlateRet (*unset_load)(char **list);
    NvxlateRet (*unset_save)(const char *list);
    NvxlateRet (*unset_get)(const char *list, const char *nvname);
    NvxlateRet (*unset_add)(char **list, const char *nvname);
    NvxlateRet (*unset_del)(char **list, const char *nvname);
    
    /* Backend-specific operations */
    NvxlateRet (*commit)(void);
    NvxlateRet (*reload_if_needed)(void);
} NvxlateBackendOps;
```

### Registration
A backend registers itself during initialization by calling:
```c
void nvxlate_register_backend(const NvxlateBackendOps *ops);
```

---

## 5. Unified Return Codes (`NvxlateRet`)

The library replaces separate, backend-specific return codes with a single unified enum:

```c
typedef enum nvxlate_ret {
    NVXLATE_OK = 0,              /* Operation successful */
    NVXLATE_NULL_ENTRY,          /* Entry exists but value is NULL */
    NVXLATE_NOT_FOUND,           /* Entry not found */
    NVXLATE_INVALID_PARAM,       /* Invalid parameter passed */
    NVXLATE_BUFFER_TOO_SMALL,    /* Output buffer too small */
    NVXLATE_PARSE_ERROR,         /* Failed to parse input */
    NVXLATE_NOT_IMPLEMENTED,     /* Feature not implemented */
    NVXLATE_GENERIC_ERROR = 99   /* Generic/unknown error */
} NvxlateRet;
```

---

## 6. Directory Structure

```
userspace/private/libs/nvxlate/
├── Bcmbuild.mk             # Broadcom build system entry point
├── Makefile                # Wrapper calling Makefile.fullsrc
├── Makefile.fullsrc        # Core build rules, includes headers copy and test target
├── src/                    # Source files
│   ├── nvxlate.h           # Main public header (includes all sub-headers)
│   ├── nvxlate_types.h     # Common types and size constants
│   ├── nvxlate_ret.h       # Unified return codes
│   ├── nvxlate_ret.c       # Return code string utility
│   ├── nvxlate_backend.h   # Backend interface definition
│   ├── nvxlate_backend.c   # Backend registration management
│   ├── nvxlate_api.h       # Public API definitions
│   ├── nvxlate_api.c       # Public API implementation (staged handling, dlopen)
│   ├── nvxlate_conv.h      # Conversion layer definitions
│   ├── nvxlate_conv.c      # Priority-based conversion logic
│   ├── nvxlate_nvn.h       # NVN parsing definitions
│   ├── nvxlate_nvn.c       # NVN parsing implementation
│   ├── nvxlate_chanspec.h  # Chanspec parsing definitions
│   └── nvxlate_chanspec.c  # Chanspec parsing implementation
└── test/                   # Unit tests
    ├── nvxlate_dummy_backend.h  # Dummy backend header
    ├── nvxlate_dummy_backend.c  # Dummy backend using JSON files for storage
    └── test_nvxlate.c           # Unit test suite verifying APIs and transaction flows
```

---

## 7. Building and Testing

### Building the Library
The library is built as part of the overall Broadcom SDK build when `BUILD_NVXLATE` is enabled in the profile.
To build it manually from the workspace root:
```bash
make PROFILE=<PROFILE> userspace
```
Or directly within the directory:
```bash
cd userspace/private/libs/nvxlate
make PROFILE=<PROFILE>
```

### Running Unit Tests
A standalone unit test suite is provided under `test/` which uses a local `nvxlate_dummy_backend` that reads/writes JSON files to simulate backend storage.

To build and run the unit tests:
```bash
cd unittests
make PROFILE=<PROFILE> test_nvxlate
```
This compiles the `test_nvxlate` binary and installs it to `/usr/sbin/test_nvxlate` on the target root filesystem, or can be run locally in simulated environments.
