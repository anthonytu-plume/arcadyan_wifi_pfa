#!/usr/bin/env python3
"""
OMCI ME JSON Schema Validator

Validates OMCI ME data files against the JSON schema.

This script validates OMCI Managed Entity (ME) JSON data files against
the JSON Schema specification to ensure structural correctness and
compliance with ITU-T G.988 requirements.

Portions of this code may have been modified by generative ai.

Exit Codes:
    0: Validation successful
    1: Validation failed or error occurred
    2: Missing required dependencies

Usage:
    validate_schema.py <data_file> [schema_file]
    validate_schema.py --help
    validate_schema.py --version

Examples:
    python3 validate_schema.py omci_schema_eqpt.json
    python3 validate_schema.py omci_me_data.json omci_me_schema.json

"""

import argparse
import json
import logging
import os
import sys
from pathlib import Path
from typing import Any, Dict, Optional, Tuple

# Script version
__version__ = "1.0.0"

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(message)s'
)
logger = logging.getLogger(__name__)

# Check for required dependencies
try:
    import jsonschema
    from jsonschema import ValidationError, SchemaError
except ImportError:
    logger.error("Error: jsonschema module not found.")
    logger.error("Please install it with: pip3 install jsonschema")
    sys.exit(2)


def load_json_file(file_path: Path, file_type: str = "file") -> Optional[Dict[str, Any]]:
    """
    Load and parse a JSON file.

    Args:
        file_path: Path to the JSON file
        file_type: Description of file type for error messages

    Returns:
        Parsed JSON data as dictionary, or None if error occurred

    Raises:
        FileNotFoundError: If file doesn't exist
        json.JSONDecodeError: If file contains invalid JSON
    """
    logger.info(f"Loading {file_type}: {file_path}")

    if not file_path.exists():
        logger.error(f"Error: {file_type.capitalize()} file not found: {file_path}")
        return None

    try:
        with open(file_path, 'r', encoding='utf-8') as f:
            return json.load(f)
    except json.JSONDecodeError as e:
        logger.error(f"Error: Invalid JSON in {file_type} file: {e}")
        logger.error(f"  Line {e.lineno}, Column {e.colno}: {e.msg}")
        return None
    except Exception as e:
        logger.error(f"Error: Failed to read {file_type} file: {e}")
        return None


def print_validation_summary(data: Dict[str, Any]) -> None:
    """
    Print a summary of the validated data.

    Args:
        data: Validated JSON data containing managed entities
    """
    managed_entities = data.get('managedEntities', [])
    num_mes = len(managed_entities)
    total_attrs = sum(len(me.get('attributes', [])) for me in managed_entities)

    # Get category as fallback parent for all MEs in this file
    category = data.get('category', 'N/A')

    logger.info("\nSummary:")
    logger.info(f"  Category: {category}")
    logger.info(f"  Version: {data.get('version', 'N/A')}")
    logger.info(f"  Managed Entities: {num_mes}")
    logger.info(f"  Total Attributes: {total_attrs}")

    # List MEs
    if num_mes > 0:
        logger.info("\nManaged Entities:")
        for me in managed_entities:
            me_class = me.get('meClass', '?')
            name = me.get('name', '?')
            # Parent field is optional; if not present, use category as parent
            parent = me.get('parent', category)
            num_attrs = len(me.get('attributes', []))
            profile = me.get('profile', 'CORE')
            logger.info(
                f"  - ME {me_class}: {name} "
                f"(parent: {parent}, profile: {profile}, {num_attrs} attributes)"
            )


def _resolve_me_from_path(data: Dict[str, Any], path: list) -> Optional[Dict[str, Any]]:
    """
    Resolve the ME dict from validation path (managedEntities -> index -> ...).

    Returns:
        The ME dict at managedEntities[index], or None if path doesn't point into an ME.
    """
    if not path or path[0] != 'managedEntities':
        return None
    if len(path) < 2:
        return None
    try:
        idx = int(path[1])
    except (ValueError, TypeError):
        return None
    entities = data.get('managedEntities', [])
    if idx < 0 or idx >= len(entities):
        return None
    return entities[idx]


def _find_failing_line(data_file: Path, path: list, failing_value: Any) -> Optional[int]:
    """
    Find an approximate line number in the JSON file for the failing path/value.

    Searches for the failing key and value in the file; if path ends with a key
    (e.g. 'size') and we have a value, find a line containing that key and value.
    """
    if not path or failing_value is None:
        return None
    key = path[-1] if path else None
    if key is None:
        return None
    try:
        with open(data_file, 'r', encoding='utf-8') as f:
            lines = f.readlines()
    except OSError:
        return None
    # Build a search pattern: "key": value (value may be number or string)
    if isinstance(failing_value, str):
        needle = f'"{key}": "{failing_value}"'
    else:
        needle = f'"{key}": {json.dumps(failing_value)}'
    for i, line in enumerate(lines, start=1):
        if needle in line:
            return i
    # Fallback: search for just the value (can give wrong line if value appears elsewhere)
    val_str = json.dumps(failing_value)
    for i, line in enumerate(lines, start=1):
        if val_str in line and f'"{key}"' in line:
            return i
    return None


def print_validation_error(
    error: ValidationError,
    data: Optional[Dict[str, Any]] = None,
    data_file: Optional[Path] = None,
) -> None:
    """
    Print detailed validation error information, including ME name/class and line number.

    Args:
        error: Validation error from jsonschema
        data: Loaded JSON data (used to resolve ME name/meClass from path)
        data_file: Path to data file (used to find approximate line number)
    """
    logger.error("✗ Validation error:")
    logger.error(f"  Message: {error.message}")

    path_list = list(error.path) if error.path else []
    if path_list:
        path_str = ' -> '.join(str(p) for p in path_list)
        logger.error(f"  Path: {path_str}")

    # Resolve ME name and meClass from path
    if data and path_list:
        me = _resolve_me_from_path(data, path_list)
        if me is not None:
            me_class = me.get('meClass', '?')
            me_name = me.get('name', '?')
            logger.error(f"  Location: ME class {me_class} ({me_name})")
            # If error is under attributes[i], show attribute name
            if len(path_list) >= 4 and path_list[2] == 'attributes':
                try:
                    attr_idx = int(path_list[3])
                    attrs = me.get('attributes', [])
                    if 0 <= attr_idx < len(attrs):
                        attr_name = attrs[attr_idx].get('name', '?')
                        logger.error(f"  Attribute: [{attr_idx}] {attr_name}")

                except (ValueError, TypeError):
                    pass

    # Approximate line number in data file
    if data_file and data_file.exists() and path_list:
        line_no = _find_failing_line(data_file, path_list, error.instance)
        if line_no is not None:
            logger.error(f"  File: {data_file} (around line {line_no})")

    if error.context:
        logger.error("  Context:")
        for ctx_error in error.context:
            logger.error(f"    - {ctx_error.message}")

    # Print the failing instance if it's small enough
    if error.instance is not None and len(str(error.instance)) < 200:
        logger.error(f"  Failing value: {error.instance}")


def validate_json_file(schema_file: Path, data_file: Path) -> bool:
    """
    Validate a JSON data file against the schema.

    Args:
        schema_file: Path to JSON schema file
        data_file: Path to JSON data file to validate

    Returns:
        True if validation successful, False otherwise
    """
    # Load schema
    schema = load_json_file(schema_file, "schema")
    if schema is None:
        return False

    # Load data
    data = load_json_file(data_file, "data")
    if data is None:
        return False

    # Validate
    logger.info("Validating data against schema...")
    try:
        jsonschema.validate(instance=data, schema=schema)

        logger.info("✓ Validation successful!")

        # Print summary
        print_validation_summary(data)

        return True

    except ValidationError as e:
        print_validation_error(e, data=data, data_file=data_file)
        return False
    except SchemaError as e:
        logger.error(f"✗ Schema error: {e.message}")
        logger.error("The JSON schema itself is invalid.")
        return False
    except Exception as e:
        logger.error(f"✗ Unexpected error during validation: {e}")
        return False


def parse_arguments() -> argparse.Namespace:
    """
    Parse command-line arguments.

    Returns:
        Parsed arguments namespace
    """
    parser = argparse.ArgumentParser(
        prog='validate_schema.py',
        description='Validate OMCI ME JSON data files against the JSON schema',
        epilog='For more information, see README.md',
        formatter_class=argparse.RawDescriptionHelpFormatter
    )

    parser.add_argument(
        'data_file',
        nargs='?',
        help='JSON data file to validate (e.g., omci_schema_eqpt.json)'
    )

    parser.add_argument(
        'schema_file',
        nargs='?',
        help='JSON schema file (default: omci_me_schema.json in same directory as script)'
    )

    parser.add_argument(
        '--version',
        action='version',
        version=f'%(prog)s {__version__}'
    )

    parser.add_argument(
        '-v', '--verbose',
        action='store_true',
        help='Enable verbose output'
    )

    parser.add_argument(
        '-q', '--quiet',
        action='store_true',
        help='Suppress summary output (show only errors)'
    )

    return parser.parse_args()


def resolve_schema_path(script_dir: Path, schema_file_arg: Optional[str]) -> Path:
    """
    Resolve the schema file path.

    Args:
        script_dir: Directory containing the script
        schema_file_arg: Optional schema file path from command line

    Returns:
        Resolved Path object for schema file
    """
    if schema_file_arg:
        return Path(schema_file_arg).resolve()
    else:
        # Default schema file in same directory as script
        return script_dir / "omci_me_schema.json"


def main() -> int:
    """
    Main entry point.

    Returns:
        Exit code (0 for success, 1 for failure, 2 for missing dependencies)
    """
    args = parse_arguments()

    # Configure logging level
    if args.verbose:
        logger.setLevel(logging.DEBUG)
    elif args.quiet:
        logger.setLevel(logging.ERROR)

    # Validate required arguments
    if not args.data_file:
        logger.error("Usage: validate_schema.py <data_file> [schema_file]")
        logger.error("\nExamples:")
        logger.error("  python3 validate_schema.py omci_me_data_example.json")
        logger.error("  python3 validate_schema.py omci_me_data.json omci_me_schema.json")
        logger.error("\nFor help, use: validate_schema.py --help")
        return 1

    # Resolve paths
    script_dir = Path(__file__).parent.resolve()
    data_file = Path(args.data_file).resolve()
    schema_file = resolve_schema_path(script_dir, args.schema_file)

    # Validate file
    success = validate_json_file(schema_file, data_file)

    return 0 if success else 1


if __name__ == '__main__':
    sys.exit(main())

