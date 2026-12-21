#!/bin/bash
#
# Local Gerrit Preflight Verification Script
# Mimics Gerrit's verification process locally without modifying working directory
#
# This script verifies that kernel commits maintain vanilla kernel compatibility
# by stripping BCM_KF feature defines and comparing against vanilla kernel files.
# It reproduces the exact Gerrit preflight verification process locally.
#
# Usage: ./verify_commit_local.sh [options] [commit_hash]
#
# Options:
#   -v, --verbose       Show detailed timing breakdown and all steps
#   -l, --keep-log      Save log file to kernel directory even on success
#   -k, --kernel-path   Explicit kernel directory path (auto-detected if omitted)
#   -s, --strict        Strict mode: compare against vanilla Linux (not parent commit)
#   -h, --help          Show this help message
#
# Arguments:
#   commit_hash         Commit to verify (optional, defaults to HEAD)
#
# Auto-detection:
#   - Kernel directory: Detected from current directory (e.g., linux-6.18) or -k flag
#   - Kernel version: Extracted from Makefile (VERSION.PATCHLEVEL)
#   - Kconfig file: Uses Kconfig.bcm_kf.<VERSION>.<PATCHLEVEL> format
#
# Exit codes:
#   0    Verification passed
#   254  Verification failed (files differ from vanilla)
#   1    Error (invalid arguments, missing files, etc.)
#
# Verification Modes:
#   Default (Incremental): Compares against merge-base with origin branch (matches Gerrit)
#     - Uses git merge-base to find common ancestor with origin branch
#     - Matches Gerrit's preflight verification behavior exactly
#     - Best for normal development workflow
#
#   Strict Mode (--strict): Compares against vanilla Linux release
#     - Compares entire file against pure vanilla kernel
#     - May fail if file has pre-existing non-BCM changes (e.g., Android backports)
#     - Useful for verifying files should be vanilla-identical
#
# Examples:
#   ./verify_commit_local.sh                              # Verify HEAD in current kernel dir (incremental)
#   ./verify_commit_local.sh cfcb32dfb4da                 # Verify specific commit (incremental)
#   ./verify_commit_local.sh -v cfcb32dfb4da              # Verbose mode
#   ./verify_commit_local.sh -s cfcb32dfb4da              # Strict mode (compare against vanilla)
#   ./verify_commit_local.sh -k /path/to/kernel/linux-6.18   # Explicit kernel path

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Output control flags
VERBOSE_MODE=false
KEEP_LOG=false
STRICT_MODE=false

# Initialize timing summary (only used in verbose mode)
TIMING_SUMMARY=""
SCRIPT_START=$(date +%s.%N)

# Output helper functions
# info() - Normal output (always shown)
info() {
    echo "$@"
}

# verbose() - Verbose output (only shown in verbose mode)
verbose() {
    if [ "$VERBOSE_MODE" = true ]; then
        echo "$@"
    fi
}

# error() - Error messages (always shown, goes to stderr)
error() {
    echo -e "${RED}ERROR: $*${NC}" >&2
}

# warn() - Warning messages (always shown, goes to stderr)
warn() {
    echo -e "${YELLOW}WARNING: $*${NC}" >&2
}

# show_help() - Display usage information
show_help() {
    cat << EOF
Local Gerrit Preflight Verification Script

This script verifies kernel commits by comparing modified files against vanilla
kernel versions after stripping BCM_KF feature defines. It mimics the exact
Gerrit preflight verification process locally.

Usage: $0 [options] [commit_hash]

Options:
  -v, --verbose       Show detailed timing breakdown and all steps
  -l, --keep-log      Save log file to kernel directory even on success
  -k, --kernel-path   Explicit kernel directory path (auto-detected if omitted)
  -s, --strict        Strict mode: compare against vanilla Linux (not parent commit)
  -h, --help          Show this help message

Arguments:
  commit_hash         Commit to verify (optional, defaults to HEAD)

Verification Modes:
  Default (Incremental):
    - Compares against merge-base with origin branch (matches Gerrit behavior)
    - Uses git merge-base to find common ancestor
    - Verifies your changes are properly BCM_KF wrapped
    - Best for normal development workflow

  Strict Mode (--strict):
    - Compares against vanilla Linux release tag
    - Compares entire file against pure vanilla kernel
    - May fail if file has pre-existing non-BCM changes (e.g., Android backports)
    - Useful for verifying files should be vanilla-identical

Auto-detection:
  The script automatically detects:
  - Kernel directory: From current directory (e.g., linux-6.18, linux-5.15)
                      or use -k flag to specify explicitly
  - Kernel version: Extracted from Makefile (VERSION.PATCHLEVEL)
  - Kconfig file: Uses Kconfig.bcm_kf.<VERSION>.<PATCHLEVEL> format

Exit codes:
  0    Verification passed
  254  Verification failed (files differ from base)
  1    Error (invalid arguments, missing files, etc.)

Examples:
  $0                                    # Verify HEAD (incremental mode)
  $0 cfcb32dfb4da                        # Verify specific commit (incremental)
  $0 -v cfcb32dfb4da                     # Verbose output with timing
  $0 -s cfcb32dfb4da                     # Strict mode (compare against vanilla)
  $0 -l cfcb32dfb4da                     # Save log file on success
  $0 -k /path/to/kernel/linux-6.18 HEAD    # Explicit kernel path
  $0 -v -s cfcb32dfb4da                  # Combine options
EOF
}

# Timing functions (only active in verbose mode)
start_timer() {
    if [ "$VERBOSE_MODE" = true ]; then
        TIMER_START=$(date +%s.%N)
    fi
}

end_timer() {
    if [ "$VERBOSE_MODE" = true ]; then
        local step_name="$1"
        TIMER_END=$(date +%s.%N)
        TIMER_DIFF=$(awk "BEGIN {printf \"%.2f\", $TIMER_END - $TIMER_START}")
        printf "${BLUE}  %-50s %8s seconds${NC}\n" "$step_name:" "$TIMER_DIFF"
        TIMING_SUMMARY="${TIMING_SUMMARY}${step_name}: ${TIMER_DIFF}s\n"
    fi
}

# Get script directory and set paths
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# Script is in hostTools/makefpatch/, so makefpatch.pl is in the same directory
MAKEFPATCH="$SCRIPT_DIR/makefpatch.pl"

# Auto-detection functions
# detect_kernel_directory() - Find kernel working directory
#   If -k flag provided: use that path
#   Otherwise: use current directory (will be validated by version extraction from Makefile)
#   Returns: KERNEL_DIR_PATH (absolute path to kernel directory)
detect_kernel_directory() {
    local explicit_path="$1"
    
    # If explicit path provided, use it
    if [ -n "$explicit_path" ]; then
        if [ ! -d "$explicit_path" ]; then
            error "Kernel directory not found: $explicit_path"
            exit 1
        fi
        echo "$(cd "$explicit_path" && pwd)"
        return
    fi
    
    # Otherwise, use current directory
    # It will be validated later when we try to extract kernel version from Makefile
    echo "$(pwd)"
}

# detect_commit_hash() - Determine commit hash from arguments
#   Returns: COMMIT_HASH
detect_commit_hash() {
    local arg1="$1"
    
    # If first arg provided, use it as commit hash
    if [ -n "$arg1" ]; then
        echo "$arg1"
    else
        echo "HEAD"
    fi
}

# Parse command-line options
EXPLICIT_KERNEL_PATH=""
while [[ $# -gt 0 ]]; do
    case $1 in
        -v|--verbose)
            VERBOSE_MODE=true
            shift
            ;;
        -l|--keep-log)
            KEEP_LOG=true
            shift
            ;;
        -s|--strict)
            STRICT_MODE=true
            shift
            ;;
        -k|--kernel-path)
            if [ -z "$2" ]; then
                error "Option -k/--kernel-path requires a path argument"
                exit 1
            fi
            EXPLICIT_KERNEL_PATH="$2"
            shift 2
            ;;
        -h|--help)
            show_help
            exit 0
            ;;
        -*)
            error "Unknown option: $1"
            echo "Use --help for usage information" >&2
            exit 1
            ;;
        *)
            break
            ;;
    esac
done

# Auto-detect kernel directory
KERNEL_DIR_PATH=$(detect_kernel_directory "$EXPLICIT_KERNEL_PATH")
KERNEL_DIR="$(dirname "$KERNEL_DIR_PATH")"

# Parse remaining arguments (commit hash)
COMMIT_HASH=$(detect_commit_hash "$1")

# Get kernel directory name for temp directory
KERNEL_DIR_NAME=$(basename "$KERNEL_DIR_PATH")

info "========================================================================="
info "Local Gerrit Preflight Verification"
info "========================================================================="
info "Kernel Dir:  $KERNEL_DIR_PATH"
info "Commit:      $COMMIT_HASH"
if [ "$STRICT_MODE" = true ]; then
    info "Mode:        Strict (compare against vanilla Linux)"
else
    info "Mode:        Incremental (compare against merge-base)"
    if [ -n "$BASE_BRANCH" ]; then
        info "Base Branch: origin/$BASE_BRANCH"
    fi
fi
verbose "Parent Dir:  $KERNEL_DIR"
info "========================================================================="
info ""

# Verify paths exist
if [ ! -d "$KERNEL_DIR_PATH" ]; then
    error "Kernel directory not found: $KERNEL_DIR_PATH"
    exit 1
fi

if [ ! -f "$MAKEFPATCH" ]; then
    error "makefpatch not found: $MAKEFPATCH"
    exit 1
fi

# Change to kernel directory to check git
cd "$KERNEL_DIR_PATH"

# Check if it's a git repository
if [ ! -d ".git" ]; then
    error "Not a git repository: $KERNEL_DIR_PATH"
    exit 1
fi

# Check if commit exists
if ! git rev-parse --verify "$COMMIT_HASH" >/dev/null 2>&1; then
    error "Commit not found: $COMMIT_HASH"
    exit 1
fi

# Resolve commit hash to full SHA
COMMIT_HASH=$(git rev-parse "$COMMIT_HASH")

# Check if it's a merge commit (has more than one parent)
PARENT_COUNT=$(git log --format="%P" -1 "$COMMIT_HASH" | wc -w)
if [ "$PARENT_COUNT" -gt 1 ]; then
    warn "This is a merge commit. Skipping verification (as Gerrit does)."
    exit 0
fi

# Extract kernel version from Makefile
# This determines which Kconfig.bcm_kf.x.y.z file to use
VERSION=$(git show "$COMMIT_HASH:Makefile" | grep "^VERSION = " | sed -e 's/VERSION = //')
PATCHLEVEL=$(git show "$COMMIT_HASH:Makefile" | grep "^PATCHLEVEL = " | sed -e 's/.*PATCHLEVEL = //')
REAL_KERNEL_VERSION="${VERSION}.${PATCHLEVEL}"

if [ -z "$VERSION" ] || [ -z "$PATCHLEVEL" ]; then
    error "Failed to extract kernel version from Makefile"
    error "VERSION=$VERSION, PATCHLEVEL=$PATCHLEVEL"
    exit 1
fi

# Set up Kconfig file path based on kernel version
KCONFIG_FILE="$KERNEL_DIR/bcmkernel/Kconfig.bcm_kf.${REAL_KERNEL_VERSION}"

# Verify Kconfig file exists
if [ ! -f "$KCONFIG_FILE" ]; then
    error "Kconfig file not found: $KCONFIG_FILE"
    error "Expected Kconfig file for kernel version $REAL_KERNEL_VERSION"
    exit 1
fi

info "Kernel version: $REAL_KERNEL_VERSION"
verbose "Kconfig file: $KCONFIG_FILE"

# Determine base branch for merge-base calculation (for incremental mode)
# Try to detect the base branch name from current branch or use common defaults
CURRENT_BRANCH=$(git rev-parse --abbrev-ref HEAD 2>/dev/null || echo "")
if [ "$CURRENT_BRANCH" = "HEAD" ] || [ -z "$CURRENT_BRANCH" ]; then
    # Detached HEAD - try to find base branch from remote tracking
    CURRENT_BRANCH=$(git branch -r --contains HEAD | grep -E "origin/(bca-${REAL_KERNEL_VERSION}_devel|bca-master_devel)" | head -1 | sed 's/^[[:space:]]*//' || echo "")
fi

# Extract base branch name (remove origin/ prefix if present)
BASE_BRANCH=""
if [ -n "$CURRENT_BRANCH" ]; then
    BASE_BRANCH=$(echo "$CURRENT_BRANCH" | sed 's|^origin/||')
fi

# Try common branch patterns if not found
if [ -z "$BASE_BRANCH" ]; then
    for branch in "bca-${REAL_KERNEL_VERSION}_devel" "bca-master_devel" "stb-${REAL_KERNEL_VERSION}"; do
        if git rev-parse --verify "origin/$branch" >/dev/null 2>&1; then
            BASE_BRANCH="$branch"
            break
        fi
    done
fi

verbose "Base branch for merge-base: origin/$BASE_BRANCH"

# Create isolated temporary directory (outside kernel directory)
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
TMP_DIR="/tmp/verify_kernel_${KERNEL_DIR_NAME}_$$_${TIMESTAMP}"
KERNEL_TMP_DIR="$TMP_DIR/$KERNEL_DIR_NAME"
TEMP_TARBALL="$TMP_DIR/src-$KERNEL_DIR_NAME.tar.gz"

# Cleanup function
# Removes temporary directory on successful verification, keeps it on failure for debugging
cleanup_tmp() {
    if [ -d "$TMP_DIR" ]; then
        if [ "$VERIFICATION_PASSED" = "true" ]; then
            verbose ""
            verbose "Cleaning up temporary directory..."
            rm -rf "$TMP_DIR"
            verbose "Cleanup complete."
        else
            verbose ""
            verbose "Temporary directory kept for debugging: $TMP_DIR"
        fi
    fi
}
trap cleanup_tmp EXIT INT TERM

# Track verification status
VERIFICATION_PASSED=false

# Find vanilla Linux base commit
# This identifies the pure Linux kernel version before BCM modifications
verbose "========================================================================="
verbose "Step 1: Find vanilla base commit"
verbose "========================================================================="
start_timer

# Look for Linux release tags in history (most reliable method)
# Use --no-merges to skip merge commits and find the actual release commit
# Search for Linux version matching the kernel version we detected
verbose "Searching for Linux release tag in commit history..."
VANILLA_BASE=$(git log --no-merges --oneline --all --grep="^Linux ${VERSION}\." "$COMMIT_HASH" | head -1 | awk '{print $1}')

if [ -n "$VANILLA_BASE" ]; then
    VANILLA_TAG=$(git log --oneline "$VANILLA_BASE" -1)
    info "Finding vanilla base commit..."
    verbose "Found vanilla base: $VANILLA_BASE"
    info "Vanilla base: $VANILLA_TAG"
else
    # Fallback: try merge-base with origin/master
    if git rev-parse --verify origin/master >/dev/null 2>&1; then
        verbose "Attempting to find merge-base with origin/master..."
        VANILLA_BASE=$(git merge-base origin/master "$COMMIT_HASH" 2>/dev/null || echo "")
        
        if [ -n "$VANILLA_BASE" ]; then
            # Check if this is a merge commit - if so, get its second parent (vanilla)
            MERGE_CHECK=$(git log --format="%P" -1 "$VANILLA_BASE" | wc -w)
            if [ "$MERGE_CHECK" -gt 1 ]; then
                verbose "Found merge commit at base, using second parent (vanilla)..."
                VANILLA_BASE=$(git log --format="%P" -1 "$VANILLA_BASE" | awk '{print $2}')
            fi
            VANILLA_TAG=$(git log --oneline "$VANILLA_BASE" -1)
            info "Finding vanilla base commit..."
            verbose "Found vanilla base: $VANILLA_BASE"
            info "Vanilla base: $VANILLA_TAG"
        fi
    fi
fi

# Last resort: Use parent commit
if [ -z "$VANILLA_BASE" ]; then
    warn "Cannot find vanilla base, using parent commit"
    VANILLA_BASE="${COMMIT_HASH}^"
    VANILLA_TAG=$(git log --oneline "$VANILLA_BASE" -1)
    info "Vanilla base: $VANILLA_TAG"
fi

end_timer "Find vanilla base"
verbose ""

# Create vanilla tarball from modified files
# This extracts only the modified files from the base commit
    verbose "========================================================================="
    verbose "Step 2: Create base tarball from modified files"
    verbose "========================================================================="
    start_timer
    
    # Get list of modified files in THIS SPECIFIC COMMIT ONLY (not all history)
    # Compare commit to its parent to get only files changed by this commit
    MODIFIED_FILES=$(git diff --diff-filter=M "${COMMIT_HASH}^..${COMMIT_HASH}" --name-only | grep -v Kconfig.bcmconfig || true)
    
    if [ -z "$MODIFIED_FILES" ]; then
        warn "No modified files found in this commit, nothing to verify"
        exit 0
    fi
    
    FILE_COUNT=$(echo "$MODIFIED_FILES" | wc -l)
    info "Modified files: $FILE_COUNT"
    verbose "Files modified by commit $COMMIT_HASH ($FILE_COUNT files):"
    verbose "$MODIFIED_FILES" | sed 's/^/  /'
    verbose ""
    
    # Create temp directory for this run
    mkdir -p "$TMP_DIR"
    
    # Determine base commit for comparison
    if [ "$STRICT_MODE" = true ]; then
        # Strict mode: compare against vanilla Linux
        BASE_COMMIT="$VANILLA_BASE"
        BASE_DESC="vanilla Linux ($VANILLA_TAG)"
    else
        # Incremental mode (default): compare against merge-base with origin branch (like Gerrit does)
        if [ -n "$BASE_BRANCH" ] && git rev-parse --verify "origin/$BASE_BRANCH" >/dev/null 2>&1; then
            # Use merge-base to find common ancestor (matches Gerrit's behavior)
            BASE_COMMIT=$(git merge-base "origin/$BASE_BRANCH" "$COMMIT_HASH" 2>/dev/null || echo "")
            
            # If merge-base equals HEAD, it means HEAD is already at tip of branch
            # In this case, use vanilla base (like Gerrit does for 5.15)
            if [ "$BASE_COMMIT" = "$COMMIT_HASH" ]; then
                verbose "Merge-base equals HEAD, using vanilla base instead"
                BASE_COMMIT="$VANILLA_BASE"
                BASE_DESC="vanilla Linux (merge-base==HEAD, using vanilla: $VANILLA_TAG)"
            elif [ -n "$BASE_COMMIT" ]; then
                BASE_DESC="merge-base with origin/$BASE_BRANCH ($(git log --oneline -1 $BASE_COMMIT))"
            else
                warn "Could not find merge-base with origin/$BASE_BRANCH, using vanilla base"
                BASE_COMMIT="$VANILLA_BASE"
                BASE_DESC="vanilla Linux (fallback: $VANILLA_TAG)"
            fi
        else
            warn "Could not determine base branch, using vanilla base"
            BASE_COMMIT="$VANILLA_BASE"
            BASE_DESC="vanilla Linux (no base branch: $VANILLA_TAG)"
        fi
    fi
    
    # Create base tarball with prefix matching kernel directory name
    # This tarball will be extracted by makefpatch later
    verbose "Extracting base versions from: $BASE_DESC"
    info "Creating base tarball from: $(echo "$BASE_DESC" | head -c 60)..."
    echo "$MODIFIED_FILES" | xargs git archive --prefix "$(basename "$KERNEL_DIR_PATH")/" -o "$TEMP_TARBALL" "$BASE_COMMIT"
    
    if [ ! -f "$TEMP_TARBALL" ]; then
        error "Failed to create vanilla tarball"
        exit 1
    fi
    
    TARBALL_SIZE=$(ls -lh "$TEMP_TARBALL" | awk '{print $5}')
    end_timer "Create base tarball"
    verbose "Created: $TEMP_TARBALL ($TARBALL_SIZE)"
    verbose ""

# Extract modified files from commit to temp directory
# This creates the working directory structure that makefpatch will verify
verbose "========================================================================="
verbose "Step 3: Extract modified files from commit to temp directory"
verbose "========================================================================="
start_timer

cd "$KERNEL_DIR_PATH"

# Extract ONLY the modified files from the commit to temp directory
# Create files WITHOUT prefix (like Gerrit's f.tar.gz extraction)
info "Extracting modified files..."
verbose "Extracting $FILE_COUNT modified files from commit $COMMIT_HASH..."
mkdir -p "$KERNEL_TMP_DIR"
cd "$KERNEL_TMP_DIR"
echo "$MODIFIED_FILES" | xargs git -C "$KERNEL_DIR_PATH" archive "$COMMIT_HASH" | tar -x

if [ ! -d "$KERNEL_TMP_DIR" ]; then
    error "Failed to extract files to temp directory"
    exit 1
fi

end_timer "Extract modified files"
verbose "Extracted files to: $KERNEL_TMP_DIR"
verbose ""

# Generate feature list from Kconfig file
# The feature list tells makefpatch which BCM_KF defines to strip
verbose "========================================================================="
verbose "Step 4: Generate feature list from Kconfig"
verbose "========================================================================="
start_timer

# Generate feature list (like Gerrit does)
# This extracts all BCM_KF_* feature defines from the Kconfig file
# Generate in temp directory (not kernel directory)
info "Generating feature list..."
verbose "Generating feature list from $KCONFIG_FILE..."
FEATURE_LIST_PATH="$TMP_DIR/feature_list.txt"
grep -ho "BCM_KF_[A-Z0-9_]*" "$KCONFIG_FILE" | sed 's/BCM_/FEATURE: CONFIG_BCM_/g' | sed G > "$FEATURE_LIST_PATH"
echo >> "$FEATURE_LIST_PATH"

if [ ! -s "$FEATURE_LIST_PATH" ]; then
    error "Failed to generate feature list from $KCONFIG_FILE"
    exit 1
fi

end_timer "Generate feature list"
verbose "Feature list: $FEATURE_LIST_PATH"
verbose ""

# Run makefpatch verification
# This strips BCM_KF defines and compares against vanilla kernel files
verbose "========================================================================="
verbose "Step 5: Run makefpatch verification"
verbose "========================================================================="
verbose "Command: $MAKEFPATCH -vm -vk -vn -fl $FEATURE_LIST_PATH -set CONFIG_BCM_IN_KERNEL=y -verify $(basename "$TEMP_TARBALL") $(basename "$KERNEL_TMP_DIR")"
verbose ""

# Change to temp directory (makefpatch expects tarball and rootdir in same parent)
cd "$TMP_DIR"

info ""
info "Running makefpatch verification..."
start_timer

# Run makefpatch WITHOUT --git flag (let it use find to discover the files we extracted)
LOG_FILE="$TMP_DIR/fpatch.log"
LOG_DEST="$KERNEL_DIR/fpatch_${KERNEL_DIR_NAME}_${COMMIT_HASH:0:12}.log"

# Temporarily disable exit on error for makefpatch (it returns non-zero on verification failure)
set +e

if [ "$VERBOSE_MODE" = true ]; then
    # Verbose mode: show makefpatch output
    timeout 180 "$MAKEFPATCH" \
        -vm -vk -vn \
        -fl "$FEATURE_LIST_PATH" \
        -set CONFIG_BCM_IN_KERNEL=y \
        -verify "$(basename "$TEMP_TARBALL")" \
        "$(basename "$KERNEL_TMP_DIR")" \
        2>&1 | tee "$LOG_FILE"
    STATUS=$?
else
    # Default mode: suppress makefpatch output, show completion message
    timeout 180 "$MAKEFPATCH" \
        -vm -vk -vn \
        -fl "$FEATURE_LIST_PATH" \
        -set CONFIG_BCM_IN_KERNEL=y \
        -verify "$(basename "$TEMP_TARBALL")" \
        "$(basename "$KERNEL_TMP_DIR")" \
        > "$LOG_FILE" 2>&1
    STATUS=$?
    
    # Show errors immediately if verification failed
    ERROR_LINES=$(grep -B 2 -A 100 "ERROR: Stripped kernel file differs" "$LOG_FILE" || true)
    if [ -n "$ERROR_LINES" ]; then
        info ""
        echo -e "${RED}Errors detected during verification:${NC}"
        info ""
        echo "$ERROR_LINES"
        info ""
    fi
fi

# Re-enable exit on error
set -e

end_timer "makefpatch verification"

# Check for errors (like Gerrit does)
ERROR_OUTPUT=$(grep "KERNEL FILES DIFFER FROM VANILLA FILES" "$LOG_FILE" || true)

# Calculate total time (only for verbose mode)
if [ "$VERBOSE_MODE" = true ]; then
    SCRIPT_END=$(date +%s.%N)
    TOTAL_TIME=$(awk "BEGIN {printf \"%.2f\", $SCRIPT_END - $SCRIPT_START}")
fi

# Display timing summary in verbose mode
if [ "$VERBOSE_MODE" = true ]; then
    info ""
    info "========================================================================="
    info "Timing Summary"
    info "========================================================================="
    if [ -n "$TIMING_SUMMARY" ]; then
        echo -e "$TIMING_SUMMARY"
    fi
    info "========================================================================="
    echo -e "${BLUE}Total verification time: ${TOTAL_TIME} seconds${NC}"
    info "========================================================================="
fi

info ""

# Determine if verification passed
if [ -n "$ERROR_OUTPUT" ] || [ "$STATUS" != "0" ]; then
    # Verification failed - always save log
    cp "$LOG_FILE" "$LOG_DEST"
    echo -e "${RED}✗ FAIL: Verification failed${NC}"
    if [ -n "$ERROR_OUTPUT" ]; then
        info ""
        info "Error found in log:"
        info "$ERROR_OUTPUT"
    fi
    info ""
    info "Full log: $LOG_DEST"
    exit 254
else
    # Verification passed - save log only if requested
    if [ "$KEEP_LOG" = true ]; then
        cp "$LOG_FILE" "$LOG_DEST"
        verbose "Log saved: $LOG_DEST"
    fi
    VERIFICATION_PASSED=true
    echo -e "${GREEN}✓ PASS: Verification successful${NC}"
    exit 0
fi
