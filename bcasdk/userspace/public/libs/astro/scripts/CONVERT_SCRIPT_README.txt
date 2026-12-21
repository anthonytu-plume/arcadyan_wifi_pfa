#!/usr/bin/env python3
# This script is located in userspace/public/libs/astro/convert_astro.py
#
# PURPOSE
# -------
# Convert files from astro_2.0.0/ directory to follow conventions used in
# userspace/public/libs/astro/. Specifically:
#   - Detects .C AND .H FILES that exist in source but not in target (NEW FILES)
#   - For new .c/.h files: applies target directory conventions before copying
#   - For existing .c/.h files: updates headers and content to match target conventions
#   - Replace proprietary license headers with DUAL/GPL headers
#   - Preserve binary files as-is (ucode/) - never marked as new
#   - Leave build files untouched (Makefile, .mk files)
#
# USAGE
# -----
#   python3 convert_astro.py <source_dir> <target_dir>
#
# Example:
#   python3 userspace/public/libs/astro/convert_astro.py \
#       astro_2.0.0/ \
#       userspace/public/libs/astro/
#
# WHAT IT DOES
# ------------
# 1. Pre-processing (Inventory Building):
#    - Scans target directory for ALL existing .c and .h files ONLY
#    - Builds a set of file paths to identify which SOURCE .c/.h files are new
#    - Binary and non-source files are excluded from new file detection
#
# 2. File Processing:
#    - For .C AND .H FILES:
#      * Detects proprietary license headers
#      * Replaces with DUAL/GPL license format
#      * Preserves all code content and comments
#      * Handles read-only target files by removing and rewriting
#      * Tracks as "new" if NOT found in target inventory
#
#    - For NEW .C AND .H FILES (not in target):
#      * Applies target directory conventions
#      * Creates directory structure as needed
#      * Reports new files in summary
#
#    - For BINARY AND OTHER FILES:
#      * Copies ucode/astro.fpexe as-is (byte-for-byte)
#      * Verifies integrity with checksums
#      * Preserves file permissions
#      * NEVER marked as "new" (only .c/.h files get new file tracking)
#
# 3. Exclusions (Files Left Alone):
#    - Leaves all Makefiles unchanged
#    - Skips documentation directories (html/, vi_scripts/)
#    - Skips metadata files (YAML, config files)
#
# FEATURES
# --------
#   - Uses only standard Python libraries (no external dependencies)
#   - Straightforward implementation with explicit logic
#   - Target file inventory for new file detection
#   - Handles read-only target files gracefully
#   - Detailed conversion summary with per-file reporting
#   - Separate reporting for:
#     * Converted files (had proprietary headers)
#     * New files (didn't exist in target)
#     * Copied as-is files (binary or no conversion needed)
#     * Skipped files (excluded by policy)
#   - Checksum verification for binary files
#   - Error reporting for any issues encountered
#
# OUTPUT REPORTING
# ----------------
# Summary shows four categories:
#   ✓ Converted (.c, .h files) - Proprietary headers replaced with DUAL/GPL
#   + New files (not in target) - Created with target conventions
#   ✓ Copied as-is (binaries) - Binary files and non-convertible files
#   - Skipped (excluded/metadata) - Files excluded by policy
#   ✗ Errors - Any issues encountered during processing
#
# FILE HANDLING BREAKDOWN
# -----------------------
#
# .C AND .H FILES (Source Code):
#   ├─ With proprietary header in target → "Converted" section
#   ├─ Without proprietary header in target → "Copied as-is" section
#   ├─ New to target (not found) → "New files" section
#   └─ May be tracked for "new" status
#
# BINARY FILES (ucode/*.fpexe, etc.):
#   ├─ Always → "Copied as-is" section
#   ├─ NEVER → "New files" section
#   └─ Checksum verified, byte-for-byte copy
#
# OTHER FILES (Makefiles, docs, etc.):
#   ├─ Always → "Skipped" or "Copied as-is" section
#   ├─ NEVER → "New files" section
#   └─ Never marked as new
#
# EXIT CODES
# ----------
#   0 - Success (all files processed without errors)
#   1 - Error (validation failure or processing errors occurred)
#
# IMPLEMENTATION DETAILS
# ----------------------
#
# New File Detection (Restricted to .c and .h only):
#   - build_target_file_set() scans target for existing .c and .h files
#   - is_new_file() determines if a source .c/.h file is new
#   - Only .c/.h files evaluated: is_new = is_new_file(...)
#   - Binary files: is_new = False (never marked as new)
#
# Header Conversion:
#   - Detects proprietary headers: has_proprietary_header()
#   - Extracts code content: extract_code_content()
#   - Replaces header with DUAL/GPL format: convert_header()
#   - Uses DUAL_GPL_HEADER template
#
# File Operations:
#   - Read files as text or binary
#   - Write files with automatic permission handling
#   - Copy file permissions from source to target
#   - Calculate MD5 checksums for verification
#   - Handle read-only target files by making writable first
#
# Processing Pipeline:
#   - Validate input directories
#   - Build target file inventory
#   - Process source tree recursively
#   - For each file: classify, convert/copy, track statistics
#   - Print summary with categorized results
#
# VERIFICATION AND TESTING
# -------------------------
#
# Test Procedure:
#   1. Run script with test directories
#   2. Verify inventory builds correctly (count of .c/.h files)
#   3. Check all files are processed
#   4. Verify new files marked correctly (only .c/.h)
#   5. Verify binary files NOT marked as new
#   6. Check file contents (headers converted)
#   7. Verify checksums for binary files
#   8. Verify exit code (0 = success)
#
# Expected Results:
#   - .c/.h files with proprietary headers → converted
#   - .c/.h files without headers → copied as-is
#   - New .c/.h files → reported in "New files" section
#   - Binary files → reported in "Copied as-is" section
#   - Binary files → NEVER in "New files" section
#   - Makefiles → left untouched
#   - Exit code → 0 (success)
#
# COMMAND-LINE INTERFACE
# ----------------------
#
# Usage:
#   python3 convert_astro.py <source_dir> <target_dir>
#
# Arguments:
#   source_dir: Path to astro_2.0.0/ (source with proprietary headers)
#   target_dir: Path to userspace/public/libs/astro/ (target for conversion)
#
# Example:
#   python3 userspace/public/libs/astro/convert_astro.py \
#       /path/to/astro_2.0.0/ \
#       /path/to/userspace/public/libs/astro/
#
# Output:
#   - Source directory confirmation
#   - Target directory confirmation
#   - Inventory building message
#   - File processing progress
#   - Conversion summary with per-file details
#   - Error messages (if any)
#
# NOTES
# -----
# - Binary files are copied byte-for-byte with checksum verification
# - Read-only target files are handled automatically
# - Script preserves file permissions from source
# - All source code comments and structure are preserved
# - Only license headers are modified
# - Makefiles are never modified (left unchanged)
# - Documentation directories are skipped
#
# FUTURE ENHANCEMENTS (Optional)
# --------------------------------
# - Dry-run mode to preview changes without modifying files
# - Configuration file for exclude patterns
# - Parallel file processing for large directories
# - Detailed change reports with diffs
# - Rollback capability
#
# Current implementation prioritizes:
#   - Simplicity
#   - Reliability
#   - No external dependencies
#   - Straightforward execution
#   - Explicit logic
