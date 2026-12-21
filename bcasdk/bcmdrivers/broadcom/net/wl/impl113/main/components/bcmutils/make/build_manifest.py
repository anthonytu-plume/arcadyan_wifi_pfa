#!/usr/bin/env python3

# Build Manifest System - Generate and extract build metadata
#
# See https://confluence.broadcom.net/spaces/BCAWLAN/pages/1066926874/Build+Manifest
#
# This module provides a system for generating and extracting Build Manifests, which are TLV-encoded
# metadata structures embedded in firmware binaries, trace files, log files, and other files.
#
# $ Copyright Open Broadcom $
#
#
# <<Broadcom-WL-IPTag/Open:>>


# Data Source Hierarchy
#
# Design Principles:
# 1. Attributes organized by HOW they get data (not encoding type)
# 2. Base classes cache data to avoid redundant operations
# 3. Each attribute class is minimal and focused
# 4. Constructor-based initialization for simplicity
# 5. Base classes handle data acquisition
#
# Hierarchy:
#   AttributeBase (abstract)
#   - GeneratedAttribute (UUID, timestamp - auto-generated)
#   - CLIAttribute (from command-line args)
#   - SVNAttribute (from SVN - cached at base class level)
#   - FileParsingAttribute (epivers.h, urev.c - cached at base class level)
#   - BinaryAnalysisAttribute (MD5 calculation - requires firmware binary)

import struct
import time
import uuid as uuid_module
import subprocess
import os
import re
import multiprocessing
import mmap
import base64
import sys
import glob
import inspect
from abc import ABC, abstractmethod
from typing import Any, Optional, Tuple, Dict, List
from datetime import datetime
from enum import Enum
import zlib
import hashlib
from dataclasses import dataclass, field


class Profile(Enum):
	"""Manifest profile types for build manifests."""
	MINIMAL = 'minimal'  # Core attributes: UUID (embeds timestamp)
	FULL = 'full'        # All attributes for detailed build information




# Public API for external consumers
#
# Provides manifest extraction and comparison without exposing internal format.
# Use ManifestInfo properties for UUID, timestamp, validity checks.
# Use ManifestInfo.attributes for generic attribute access (dict).

__all__ = [
	# Primary API
	'manifest_match',          # Compare any mix of files, strings, ManifestInfo
	'manifest_from_file',      # Extract ManifestInfo from file
	'manifest_from_data',      # Extract ManifestInfo from bytes
	# Types
	'ManifestInfo',
	'ManifestGroup',
	'ManifestComparisonResult',
	# Utilities
	'format_duration_delta',
	'format_comparison_report',
	'verify_manifests',         # One-shot verify + report for minimal client code
	# Constants
	'MANIFEST_TYPE_MINIMAL',
	'MANIFEST_TYPE_FULL',
]


class ManifestInfo:
	"""Container for extracted manifest information.

	Provides a clean interface to manifest data without exposing internal format.
	All attributes are optional except raw_string.
	"""

	def __init__(self, raw_string: str, source: str = '', profile: str = ''):
		"""
		Initialize manifest info.

		Args:
			raw_string: Full manifest string including "MANIFEST" prefix
			source: Source file or description where manifest was found
			profile: Profile type ('minimal' or 'full')
		"""
		self.raw_string = raw_string
		self.source = source
		self.profile = profile
		self._decoded = None  # Lazy decode

	def _ensure_decoded(self):
		"""Decode manifest if not already done."""
		if self._decoded is None:
			assert self.raw_string.startswith(BUILD_MANIFEST_MAGIC_STR), \
				f"Invalid manifest: must start with {BUILD_MANIFEST_MAGIC_STR!r}"
			b64_payload = self.raw_string[BUILD_MANIFEST_MAGIC_LEN:]
			try:
				binary_data = base64.b64decode(b64_payload)
				self._decoded = decode_build_manifest(binary_data)
			except Exception:
				self._decoded = {}

	@property
	def uuid(self) -> Optional[str]:
		"""Get UUID string or None if not available."""
		self._ensure_decoded()
		if self._decoded and 'uuid' in self._decoded:
			val = self._decoded['uuid']
			if isinstance(val, dict) and 'value' in val:
				return val['value']
			return str(val)
		return None

	@property
	def timestamp(self) -> Optional[float]:
		"""Get build timestamp (Unix time) or None."""
		self._ensure_decoded()
		if self._decoded and 'timestamp' in self._decoded:
			val = self._decoded['timestamp']
			if isinstance(val, dict) and 'value' in val:
				return val['value']
			return val
		return None

	@property
	def timestamp_str(self) -> Optional[str]:
		"""Get human-readable timestamp string or None."""
		ts = self.timestamp
		if ts:
			try:
				return datetime.fromtimestamp(ts).strftime('%Y-%m-%d %H:%M:%S')
			except Exception:
				pass
		return None

	@property
	def is_valid(self) -> bool:
		"""Check if manifest is valid (CRC check passed)."""
		self._ensure_decoded()
		return self._decoded is not None and self._decoded.get('crc_valid', False)

	@property
	def is_minimal(self) -> bool:
		"""Check if this is a MINIMAL profile manifest (uses header type indicator)."""
		self._ensure_decoded()
		if not self._decoded:
			return False
		return self._decoded.get('manifest_type', MANIFEST_TYPE_MINIMAL) == MANIFEST_TYPE_MINIMAL

	@property
	def is_full(self) -> bool:
		"""Check if this is a FULL profile manifest (uses header type indicator)."""
		self._ensure_decoded()
		if not self._decoded:
			return False
		return self._decoded.get('manifest_type', MANIFEST_TYPE_MINIMAL) == MANIFEST_TYPE_FULL

	@property
	def attributes(self) -> Dict[str, Any]:
		"""Get all decoded manifest attributes as a dictionary.

		Returns dictionary with attribute names as keys. Values are extracted
		from the internal format (unwrapping {'value': x} structures).

		Common attributes (availability depends on manifest profile):
		- uuid: Build UUID string
		- timestamp: Build timestamp (Unix time, derived from UUID v7)
		- file_md5: MD5 digest of binary (bytes, FULL profile only)
		- svn_revision: SVN revision number (FULL profile only)
		- config_string: Build configuration (FULL profile only)
		- dirty: SVN dirty flag (FULL profile only)

		Example:
			attrs = manifest.attributes
			if 'file_md5' in attrs:
				print(f"MD5: {attrs['file_md5'].hex()}")
		"""
		self._ensure_decoded()
		if not self._decoded:
			return {}

		result = {}
		for key, val in self._decoded.items():
			if key in ('crc_valid', 'attributes'):
				continue
			if isinstance(val, dict) and 'value' in val:
				result[key] = val['value']
			else:
				result[key] = val
		return result

	def age_seconds(self, reference_time: Optional[float] = None) -> Optional[float]:
		"""Get age of manifest in seconds.

		Args:
			reference_time: Reference timestamp (Unix time). Defaults to current time.

		Returns:
			Age in seconds (positive = manifest is older than reference),
			or None if manifest has no timestamp.

		Example:
			age = manifest.age_seconds()
			if age and age > 86400:
				print("Manifest is more than 1 day old")
		"""
		ts = self.timestamp
		if ts is None:
			return None
		ref = reference_time if reference_time is not None else time.time()
		return ref - ts

	def age_str(self, reference_time: Optional[float] = None) -> Optional[str]:
		"""Get human-readable age string.

		Args:
			reference_time: Reference timestamp (Unix time). Defaults to current time.

		Returns:
			Human-readable age string (e.g., "2 hours ago", "3 days ago"),
			or None if manifest has no timestamp.

		Example:
			print(f"Build created {manifest.age_str()}")
		"""
		age = self.age_seconds(reference_time)
		if age is None:
			return None
		return format_elapsed_time(age)

	def block_string(self, prefix: str = '#   ', line_length: int = 60) -> str:
		"""Get manifest formatted as block with line prefix.

		Formats the manifest for embedding in text files as a multi-line block,
		where each line has a prefix (e.g., comment character) and fixed length.

		Args:
			prefix: String to prepend to each line (default: '#   ')
			line_length: Maximum length of manifest content per line (default: 60)

		Returns:
			Formatted multi-line string with prefix on each line.
			Returns empty string if no raw_string available.

		Example:
			# Write to file header
			file.write("# build_manifest:\\n")
			file.write(manifest.block_string())
			file.write("#\\n")

			# Output:
			# build_manifest:
			#   MANIFESTAQASAAEQAZwlM5tddn2EoWJ3KYTCPuyTsomemore
			#   contenthere...
			#
		"""
		if not self.raw_string:
			return ''
		lines = []
		for i in range(0, len(self.raw_string), line_length):
			lines.append(f"{prefix}{self.raw_string[i:i+line_length]}")
		return '\n'.join(lines) + '\n' if lines else ''

	def summary(self) -> str:
		"""Get human-readable summary of manifest for display.

		Returns a single-line summary with key information.

		Returns:
			Summary string with UUID, timestamp, profile, and age.

		Example:
			print(manifest.summary())
			# UUID: 019c52ee-5057-762b-96c8-6331cbe99ff2, 2026-02-12 18:37:55, FULL, 2 hours ago
		"""
		parts = []
		if self.uuid:
			parts.append(f"UUID: {self.uuid}")
		if self.timestamp_str:
			parts.append(self.timestamp_str)
		parts.append("FULL" if self.is_full else "MINIMAL")
		age = self.age_str()
		if age:
			parts.append(age)
		return ', '.join(parts) if parts else 'No manifest data'


def manifest_from_file(filepath: str) -> List['ManifestInfo']:
	"""
	Extract all build manifests from a file.

	Uses _read_file_as_text() for efficient file reading (mmap for large files),
	and _extract_manifests_with_offsets() for extraction.

	Args:
		filepath: Path to file to search

	Returns:
		List of ManifestInfo objects for each manifest found (deduplicated)
	"""
	try:
		text_data = _read_file_as_text(filepath)
		if text_data is None:
			return []

		matches = _extract_manifests_with_offsets(text_data)
		return [ManifestInfo(full_str, source=filepath) for _, _, full_str in matches]
	except Exception:
		return []


def manifest_from_data(data: bytes) -> List['ManifestInfo']:
	"""
	Extract all build manifests from binary data.

	Uses the same extraction logic as file-based extraction via
	_extract_manifests_with_offsets(), ensuring consistent behavior.

	Args:
		data: Binary data to search

	Returns:
		List of ManifestInfo objects for each manifest found (deduplicated)
	"""
	text_data = data.decode('utf-8', errors='ignore')
	matches = _extract_manifests_with_offsets(text_data)
	return [ManifestInfo(full_str, source='<data>') for _, _, full_str in matches]


def _get_md5_from_manifest(m: 'ManifestInfo', full_manifest_lookup: Optional[Dict[str, 'ManifestInfo']] = None) -> Optional[bytes]:
	"""Get MD5 from manifest, using lookup if MINIMAL.

	Returns MD5 as bytes or None if unavailable.
	"""
	attrs = m.attributes
	if 'file_md5' in attrs:
		md5 = attrs['file_md5']
		return md5 if isinstance(md5, bytes) else None

	# Try lookup for MINIMAL manifests
	if full_manifest_lookup and m.uuid and m.uuid in full_manifest_lookup:
		full_m = full_manifest_lookup[m.uuid]
		full_attrs = full_m.attributes
		if 'file_md5' in full_attrs:
			md5 = full_attrs['file_md5']
			return md5 if isinstance(md5, bytes) else None

	return None


def _manifests_match_pairwise(
	m1: 'ManifestInfo',
	m2: 'ManifestInfo',
	full_manifest_lookup: Optional[Dict[str, 'ManifestInfo']] = None
) -> Tuple[bool, str]:
	"""Check if two manifests match (UUID or MD5). Internal helper."""
	uuid1 = m1.uuid
	uuid2 = m2.uuid

	if uuid1 and uuid2 and uuid1 == uuid2:
		return (True, "UUID match")

	md5_1 = _get_md5_from_manifest(m1, full_manifest_lookup)
	md5_2 = _get_md5_from_manifest(m2, full_manifest_lookup)

	if md5_1 is None or md5_2 is None:
		return (False, "UUID mismatch, MD5 unavailable")

	if md5_1 == md5_2:
		return (True, "MD5 match (same binary)")

	return (False, "UUID and MD5 differ")


def format_duration_delta(seconds: float) -> str:
	"""Format a time duration in human-readable format.

	Provides comprehensive formatting with days, hours, minutes, and seconds.
	Unlike format_elapsed_time() which returns single-unit strings like "2 hours ago",
	this function returns multi-unit strings like "1 day 2 hours 33 minutes".

	Args:
		seconds: Duration in seconds (can be negative for future times)

	Returns:
		Human-readable duration string

	Examples:
		format_duration_delta(3661)    # "1 hour 1 minute 1 second"
		format_duration_delta(90061)   # "1 day 1 hour 1 minute"
		format_duration_delta(45)      # "45 seconds"
		format_duration_delta(-3600)   # "-1 hour" (negative for future)
	"""
	if seconds < 0:
		return f"-{format_duration_delta(-seconds)}"

	if seconds < 1:
		return "0 seconds"

	parts = []
	remaining = int(seconds)

	days, remaining = divmod(remaining, 86400)
	hours, remaining = divmod(remaining, 3600)
	minutes, remaining = divmod(remaining, 60)
	secs = remaining

	if days > 0:
		parts.append(f"{days} day" if days == 1 else f"{days} days")
	if hours > 0:
		parts.append(f"{hours} hour" if hours == 1 else f"{hours} hours")
	if minutes > 0:
		parts.append(f"{minutes} minute" if minutes == 1 else f"{minutes} minutes")
	if secs > 0 and len(parts) < 2:
		parts.append(f"{secs} second" if secs == 1 else f"{secs} seconds")

	return ' '.join(parts[:3]) if parts else "0 seconds"


@dataclass
class ManifestGroup:
	"""Group of manifests that match (same UUID or same MD5)."""
	manifests: List['ManifestInfo'] = field(default_factory=list)
	match_reason: str = ""

	@property
	def uuid(self) -> Optional[str]:
		"""Get the common UUID for this group, or None if no manifests."""
		if self.manifests:
			return self.manifests[0].uuid
		return None

	@property
	def timestamp(self) -> Optional[float]:
		"""Get the common timestamp for this group, or None if unavailable."""
		if self.manifests:
			return self.manifests[0].timestamp
		return None

	@property
	def timestamp_str(self) -> Optional[str]:
		"""Get human-readable timestamp for this group."""
		if self.manifests:
			return self.manifests[0].timestamp_str
		return None

	@property
	def sources(self) -> List[str]:
		"""Get list of source identifiers for all manifests in group."""
		return [m.source or '<unknown>' for m in self.manifests]


@dataclass
class ManifestComparisonResult:
	"""Comprehensive result from comparing multiple manifests.

	Provides rich comparison data including:
	- Whether all manifests match
	- Groups of matching manifests (to identify outliers)
	- Age information relative to newest/oldest
	- Human-readable summary
	- Auto-enrichment status

	Example usage:
		result = manifest_match(['file1.bin', 'file2.bin', 'file3.bin'])
		if result.all_match:
			print("All files have matching manifests")
		else:
			print(result.summary)
			for group in result.groups:
				print(f"  Group ({group.match_reason}): {group.sources}")
			if result.needs_enrichment_hint:
				print("Hint: Use auto_enrich=True for more details")
	"""
	all_match: bool = False
	groups: List[ManifestGroup] = field(default_factory=list)
	manifests: List['ManifestInfo'] = field(default_factory=list)
	errors: List[str] = field(default_factory=list)
	summary: str = ""
	enrichment_performed: bool = False
	needs_enrichment_hint: bool = False

	@property
	def oldest(self) -> Optional['ManifestInfo']:
		"""Get the oldest manifest by timestamp, or None if no valid timestamps."""
		valid = [m for m in self.manifests if m.timestamp is not None]
		if not valid:
			return None
		return min(valid, key=lambda m: m.timestamp)

	@property
	def newest(self) -> Optional['ManifestInfo']:
		"""Get the newest manifest by timestamp, or None if no valid timestamps."""
		valid = [m for m in self.manifests if m.timestamp is not None]
		if not valid:
			return None
		return max(valid, key=lambda m: m.timestamp)

	@property
	def age_spread_seconds(self) -> Optional[float]:
		"""Get the time difference between oldest and newest manifest in seconds."""
		oldest = self.oldest
		newest = self.newest
		if oldest is None or newest is None:
			return None
		return newest.timestamp - oldest.timestamp

	@property
	def age_spread_str(self) -> Optional[str]:
		"""Get human-readable age spread string."""
		spread = self.age_spread_seconds
		if spread is None:
			return None
		return format_duration_delta(spread)

	def get_outliers(self) -> List['ManifestInfo']:
		"""Get manifests that don't match the majority group.

		Returns manifests from minority groups (groups with fewer manifests
		than the largest group).
		"""
		if len(self.groups) <= 1:
			return []

		sorted_groups = sorted(self.groups, key=lambda g: len(g.manifests), reverse=True)
		majority_size = len(sorted_groups[0].manifests)

		outliers = []
		for group in sorted_groups:
			if len(group.manifests) < majority_size:
				outliers.extend(group.manifests)
		return outliers


def _resolve_input_to_manifest(
	input_item: Any,
	full_manifest_lookup: Optional[Dict[str, 'ManifestInfo']] = None
) -> Tuple[Optional['ManifestInfo'], Optional[str]]:
	"""Resolve an input item to a ManifestInfo object.

	Args:
		input_item: Can be:
			- ManifestInfo: Returned as-is
			- str starting with BUILD_MANIFEST_MAGIC_STR: Parsed as raw manifest
			- str (file path): Manifest extracted from file
			- bytes: Manifest extracted from binary data
		full_manifest_lookup: Optional dict for resolving MINIMAL manifests

	Returns:
		Tuple of (ManifestInfo or None, error_message or None)
	"""
	if isinstance(input_item, ManifestInfo):
		return (input_item, None)

	if isinstance(input_item, str):
		if input_item.startswith(BUILD_MANIFEST_MAGIC_STR):
			try:
				return (ManifestInfo(input_item, source='<raw_string>'), None)
			except Exception as e:
				return (None, f"Failed to parse raw manifest string: {e}")
		else:
			if not os.path.isfile(input_item):
				if not os.path.exists(input_item):
					return (None, f"File not found: {input_item}")
				return (None, f"Not a file (or not readable): {input_item}")
			manifests = manifest_from_file(input_item)
			if not manifests:
				return (None, f"No manifest found in file: {input_item}")
			return (manifests[0], None)

	if isinstance(input_item, bytes):
		manifests = manifest_from_data(input_item)
		if not manifests:
			return (None, "No manifest found in binary data")
		return (manifests[0], None)

	return (None, f"Unsupported input type: {type(input_item).__name__}")


def manifest_match(
	inputs: List[Any],
	full_manifest_lookup: Optional[Dict[str, 'ManifestInfo']] = None,
	auto_enrich: bool = False
) -> ManifestComparisonResult:
	"""Compare multiple manifest inputs and return comprehensive results.

	This is the primary API for comparing manifests from various sources.
	Clients can pass a mix of file paths, raw manifest strings, binary data,
	or ManifestInfo objects.

	Matching algorithm:
	1. Extract/resolve manifests from all inputs
	2. Group by UUID (exact match)
	3. For different UUIDs, check MD5 (same binary, different build time)
	4. If auto_enrich=True and mismatch with only MINIMAL: scan for FULL
	5. Return grouped results with summary

	Args:
		inputs: List of inputs to compare. Each can be:
			- ManifestInfo object
			- str: File path (manifest extracted from file)
			- str starting with BUILD_MANIFEST_MAGIC_STR: Raw manifest string
			- bytes: Binary data (manifest extracted)
		full_manifest_lookup: Optional dict mapping UUID -> FULL ManifestInfo
			for resolving MINIMAL manifests to get MD5.
		auto_enrich: If True, when mismatch occurs with only MINIMAL manifests,
			automatically scan root directories of input files for FULL manifests
			with matching UUIDs to provide more detailed comparison.

	Returns:
		ManifestComparisonResult with:
		- all_match: True if all inputs have matching manifests
		- groups: List of ManifestGroup objects (manifests grouped by match)
		- manifests: All resolved ManifestInfo objects
		- errors: List of error messages for inputs that couldn't be resolved
		- summary: Human-readable summary of comparison results
		- enrichment_performed: True if auto_enrich was triggered

	Example:
		# Compare files directly
		result = manifest_match(['trace.bin', 'firmware.exe', 'symbols.map'])
		if result.all_match:
			print("All files match")
		else:
			print(f"Mismatch detected: {result.summary}")
			outliers = result.get_outliers()
			for m in outliers:
				print(f"  Outlier: {m.source} (built {m.age_str()})")

		# With auto-enrichment for detailed mismatch reports
		result = manifest_match(['exe', 'core'], auto_enrich=True)
		# Will scan parent directories for FULL manifests if needed
	"""
	result = ManifestComparisonResult()

	if not inputs:
		result.summary = "No inputs provided"
		return result

	for inp in inputs:
		manifest, error = _resolve_input_to_manifest(inp, full_manifest_lookup)
		if manifest:
			result.manifests.append(manifest)
		if error:
			result.errors.append(error)

	if not result.manifests:
		result.summary = f"No valid manifests found. Errors: {'; '.join(result.errors)}"
		return result

	if len(result.manifests) == 1:
		result.all_match = True
		result.groups = [ManifestGroup(manifests=[result.manifests[0]], match_reason="single input")]
		m = result.manifests[0]
		result.summary = f"Single manifest: {m.source or '<unknown>'} (UUID: {m.uuid}, built {m.age_str() or 'unknown time'})"
		return result

	uuid_groups: Dict[str, List[ManifestInfo]] = {}
	for m in result.manifests:
		uuid = m.uuid or '<no-uuid>'
		if uuid not in uuid_groups:
			uuid_groups[uuid] = []
		uuid_groups[uuid].append(m)

	if len(uuid_groups) == 1:
		uuid = list(uuid_groups.keys())[0]
		result.all_match = True
		result.groups = [ManifestGroup(manifests=list(uuid_groups[uuid]), match_reason="UUID match")]
		result.summary = f"All {len(result.manifests)} manifests match (UUID: {uuid})"
		return result

	final_groups: List[ManifestGroup] = []
	processed_uuids = set()

	sorted_uuids = sorted(uuid_groups.keys(), key=lambda u: len(uuid_groups[u]), reverse=True)

	for uuid in sorted_uuids:
		if uuid in processed_uuids:
			continue

		current_manifests = uuid_groups[uuid]
		merged = list(current_manifests)
		merged_uuids = {uuid}
		match_reason = "UUID match"

		for other_uuid in sorted_uuids:
			if other_uuid in processed_uuids or other_uuid == uuid:
				continue

			other_manifests = uuid_groups[other_uuid]
			ref_manifest = merged[0]
			other_manifest = other_manifests[0]

			match, reason = _manifests_match_pairwise(ref_manifest, other_manifest, full_manifest_lookup)
			if match and "MD5" in reason:
				merged.extend(other_manifests)
				merged_uuids.add(other_uuid)
				match_reason = "MD5 match (same binary)"

		for uid in merged_uuids:
			processed_uuids.add(uid)

		final_groups.append(ManifestGroup(manifests=merged, match_reason=match_reason))

	result.groups = sorted(final_groups, key=lambda g: len(g.manifests), reverse=True)
	result.all_match = len(result.groups) == 1

	# Auto-enrichment: if mismatch and all manifests are MINIMAL, scan for FULL
	if auto_enrich and not result.all_match:
		# Check if any manifest is FULL
		has_full = any(m.is_full for m in result.manifests)
		if not has_full:
			# All manifests are MINIMAL - try to find FULL manifests
			uuids_needed = {m.uuid for m in result.manifests if m.uuid}
			if uuids_needed:
				# Extract parent directories from inputs
				import os
				root_dirs = set()
				for inp in inputs:
					if isinstance(inp, str) and not inp.startswith(BUILD_MANIFEST_MAGIC_STR):
						if os.path.isfile(inp):
							root_dirs.add(os.path.dirname(os.path.abspath(inp)))
				for m in result.manifests:
					if m.source and os.path.isfile(m.source):
						root_dirs.add(os.path.dirname(os.path.abspath(m.source)))

				if root_dirs:
					# Use existing extract infrastructure
					class ScanArgs:
						recursive = True
						all_files = False
						file_hash = False
						debug = False

					args = ScanArgs()
					full_manifests_found = {}

					# Scan root directories using existing _extract_from_file_worker
					for root_dir in root_dirs:
						if not os.path.isdir(root_dir):
							continue
						for dirpath, dirnames, filenames in os.walk(root_dir):
							dirnames[:] = [d for d in dirnames if d not in EXCLUDE_DIRS and not d.startswith('.')]
							for filename in filenames:
								filepath = os.path.join(dirpath, filename)
								if not os.path.isfile(filepath):
									continue
								try:
									results = _extract_from_file_worker(filepath, args, debug=False)
									for r in results:
										data = r['data']
										uuid_val = data.get('uuid')
										if data.get('manifest_type') == MANIFEST_TYPE_FULL and uuid_val in uuids_needed:
											if uuid_val not in full_manifests_found:
												raw_b64 = data.get('raw_base64', '')
												if raw_b64:
													try:
														m = ManifestInfo(raw_b64, source=filepath)
														if m.is_full:
															full_manifests_found[uuid_val] = m
													except:
														pass
								except:
									pass
								# Early exit if found all
								if len(full_manifests_found) == len(uuids_needed):
									break
							if len(full_manifests_found) == len(uuids_needed):
								break
						if len(full_manifests_found) == len(uuids_needed):
							break

					# Replace MINIMAL with FULL where found
					if full_manifests_found:
						for group in result.groups:
							for i, m in enumerate(group.manifests):
								if m.uuid and m.uuid in full_manifests_found:
									full_m = full_manifests_found[m.uuid]
									full_m.source = m.source
									group.manifests[i] = full_m
						for i, m in enumerate(result.manifests):
							if m.uuid and m.uuid in full_manifests_found:
								full_m = full_manifests_found[m.uuid]
								full_m.source = m.source
								result.manifests[i] = full_m
						result.enrichment_performed = True

	# Check if hint needed (mismatch, all MINIMAL, auto_enrich not used or failed)
	if not result.all_match and not result.enrichment_performed:
		has_full = any(m.is_full for m in result.manifests)
		if not has_full:
			result.needs_enrichment_hint = True

	if result.all_match:
		g = result.groups[0]
		result.summary = f"All {len(result.manifests)} manifests match ({g.match_reason})"
	else:
		lines = [f"{RED}Mismatch: {len(result.groups)} distinct builds found{RESET}"]

		for i, group in enumerate(result.groups, 1):
			ts_str = group.timestamp_str or 'unknown time'
			uuid_short = (group.uuid or 'no-uuid')[:8]
			age = group.manifests[0].age_str() if group.manifests else None
			age_part = f", {age}" if age else ""
			lines.append(f"Group {i}: UUID {uuid_short}..., {ts_str}{age_part}")
			for m in group.manifests:
				profile_str = "FULL" if m.is_full else "MINIMAL"
				lines.append(f"{DIM_WHITE}  {m.source or '<unknown>'} ({profile_str}){RESET}")

		result.summary = '\n'.join(lines)

	return result


def format_comparison_report(
	result: 'ManifestComparisonResult',
	attrs: str = 'all',
	show_details: bool = True,
	color: bool = False,
	shorten_paths: bool = False
) -> str:
	"""Format a comparison report from manifest_match() result for display.

	Used by socram analyzer and other tools to print mismatch details.
	Single section: mismatch header (if any) and per-group details with
	UUID, timestamp, age and attributes merged into each group block.
	By default shows all known attributes; use a comma-separated list to limit
	(e.g. build, epi, file).

	@param result	Result from manifest_match().
	@param attrs	Attribute groups to include: 'all' (default) or e.g. 'build,epi,file'.
	@param show_details	If True, include Group N details with attributes.
	@param color	If False, strip ANSI color codes.
	@param shorten_paths	If True, show only basename for source paths.
	@return	Report string.
	"""
	import re
	lines = []
	if result.all_match:
		summary = result.summary or ''
		if not color:
			summary = re.sub(r'\033\[[0-9;]*m', '', summary)
		lines.append(summary)
	else:
		header = f"Mismatch: {len(result.groups)} distinct builds found"
		if color:
			header = f"{RED}{header}{RESET}"
		lines.append(header)
	if not show_details or not result.groups:
		return '\n'.join(lines)
	if shorten_paths:

		def _path_display(source: Optional[str]) -> str:
			if not source:
				return '<unknown>'
			return os.path.basename(source) if os.path.sep in source else source
	else:

		def _path_display(source: Optional[str]) -> str:
			return source or '<unknown>'
	filtered_attrs, _ = filter_attributes_by_group(attrs)
	label_width = 0
	for attr in filtered_attrs:
		label = getattr(attr, 'display_name', None) or attr.name or attr.short_name
		if len(label) > label_width:
			label_width = len(label)

	# Collect per-attribute formatted values across all manifests to detect mismatches
	attr_values_by_name = {}
	for group in result.groups:
		for m in group.manifests:
			data = m.attributes
			for attr in filtered_attrs:
				value = data.get(attr.short_name)
				if attr.short_name == 'file_md5':
					if not m.is_full:
						continue
					if (value is None or value == "unavailable" or
							(isinstance(value, bytes) and value == b'\x00' * 16)):
						fstr = "unavailable"
					elif value is not None:
						attr_rows = attr.format_display_rows(value, data)
						fstr = "\n".join(fv for _, fv in attr_rows)
					else:
						continue
				else:
					if value is None:
						fstr = "<none>"
					else:
						attr_rows = attr.format_display_rows(value, data)
						fstr = "\n".join(fv for _, fv in attr_rows)
				attr_values_by_name.setdefault(attr.short_name, set()).add(fstr)
	mismatch_attrs = {sn for sn, vals in attr_values_by_name.items() if len(vals) > 1}

	def _maybe_red(val: str, short_name: str) -> str:
		if color and short_name in mismatch_attrs:
			return f"{RED}{val}{RESET}"
		return val

	for i, group in enumerate(result.groups, 1):
		ts_str = group.timestamp_str or 'unknown time'
		uuid_short = (group.uuid or 'no-uuid')[:8]
		age = group.manifests[0].age_str() if group.manifests else None
		age_part = f", {age}" if age else ""
		header_suffix = f": UUID {uuid_short}..., {ts_str}{age_part}"
		lines.append('')
		lines.append(f"Group {i} details ({len(group.manifests)} manifest(s)){header_suffix}")
		for m in group.manifests:
			profile_str = "FULL" if m.is_full else "MINIMAL"
			lines.append(f"\tSource: {_path_display(m.source)} ({profile_str})")
			data = m.attributes
			for attr in filtered_attrs:
				value = data.get(attr.short_name)
				if attr.short_name == 'file_md5':
					if not m.is_full:
						continue
					if (value is None or value == "unavailable" or
							(isinstance(value, bytes) and value == b'\x00' * 16)):
						label = getattr(attr, 'display_name', None) or attr.name or attr.short_name
						lines.append(f"\t\t{label:{label_width}}  {_maybe_red('unavailable', attr.short_name)}")
					elif value is not None:
						attr_rows = attr.format_display_rows(value, data)
						for label, formatted_value in attr_rows:
							lines.append(f"\t\t{label:{label_width}}  {_maybe_red(formatted_value, attr.short_name)}")
					continue
				if value is None:
					continue
				attr_rows = attr.format_display_rows(value, data)
				for label, formatted_value in attr_rows:
					lines.append(f"\t\t{label:{label_width}}  {_maybe_red(formatted_value, attr.short_name)}")

	# Add enrichment hint if needed
	if result.needs_enrichment_hint and not result.enrichment_performed:
		lines.append('')
		lines.append('Hint: All manifests are MINIMAL profile. Use auto_enrich=True for more detailed comparison.')
	elif result.enrichment_performed:
		lines.append('')
		lines.append('Note: Manifests were automatically enriched with FULL profile data from build directories.')

	return '\n'.join(lines)


def verify_manifests(
	inputs: List[Any],
	auto_enrich: bool = False,
	attrs: str = 'all',
	show_details: bool = True,
	color: bool = False,
	shorten_paths: bool = False
) -> Tuple[Optional[bool], str]:
	"""One-shot verify manifests and return match status plus report text.

	Convenience for clients that only need to compare inputs and print a report.
	Runs manifest_match() then format_comparison_report(); returns (all_match, report).
	When no manifests are found or comparison is inconclusive, returns (None, report)
	so the caller can still print the report (e.g. errors or hint).

	@param inputs	Same as manifest_match (file paths, ManifestInfo, raw strings, bytes).
	@param auto_enrich	Passed to manifest_match for automatic FULL manifest discovery.
	@param attrs	Passed to format_comparison_report.
	@param show_details	Passed to format_comparison_report.
	@param color	Passed to format_comparison_report.
	@param shorten_paths	Passed to format_comparison_report.
	@return	(all_match, report_string). all_match is True/False when conclusive,
		None when no manifests or inconclusive. report_string is the full report
		to print (always includes errors if any input failed; see module doc or
		build_manifest_regression_investigation.md for all cases).
	"""
	result = manifest_match(inputs, auto_enrich=auto_enrich)

	if not inputs:
		report = "Build manifest verification: no inputs provided."
		return (None, report)

	if not result.manifests:
		lines = ["Build manifest verification: no manifests found."]
		if result.errors:
			lines.append("Errors:")
			for err in result.errors:
				lines.append("  " + err)
		else:
			lines.append("No manifest could be extracted from any input.")
		return (None, '\n'.join(lines))

	# Multiple inputs but only one manifest: inconclusive (e.g. one file had no manifest)
	if len(inputs) > 1 and len(result.manifests) == 1:
		lines = [
			"Build manifest verification: inconclusive (only one manifest from %d input(s); need at least two to compare)." % len(inputs),
			"Single manifest: %s" % (result.manifests[0].source or "<unknown>")
		]
		if result.errors:
			lines.append("Inputs that could not be read or had no manifest:")
			for err in result.errors:
				lines.append("  " + err)
		return (None, '\n'.join(lines))

	report = format_comparison_report(
		result, attrs=attrs, show_details=show_details,
		color=color, shorten_paths=shorten_paths
	)
	if result.errors:
		report = "Input errors (some inputs had no manifest or could not be read):\n" + '\n'.join("  " + e for e in result.errors) + "\n\n" + report
	return (result.all_match, report)


# Directories to exclude during file enumeration
EXCLUDE_DIRS = {
	'.svn', '.vscode', '.cursor', '__pycache__'
}

# Color codes for terminal output)
RED       = '\033[0;31m'  # Errors, failures, critical issues
GREEN     = '\033[0;32m'  # Success, positive confirmation
YELLOW    = '\033[0;33m'  # Warnings, section headers, steps
RESET     = '\033[0m'     # Reset to default
DIM_WHITE = '\033[2;37m'  # Subtext, secondary information, details/info
GRAY      = '\033[0;90m'  # Inactive, less important info

# Color palette for UUID grouping in table (avoiding red which looks like errors)
COLOR_PALETTE = [
	'\033[0;36m', # Cyan
	'\033[0;32m', # Green
	'\033[0;33m', # Yellow
	'\033[0;35m', # Magenta
	'\033[0;34m', # Blue
	'\033[0;91m', # Bright Red
]

# UUID Generation
def generate_uuid() -> uuid_module.UUID:
	"""
	Generate a time-ordered UUID (v7).

	UUID v7 format:
	- 48 bits: Unix timestamp in milliseconds
	- 12 bits: Version (0111) and sequence/random
	- 2 bits: Variant (10)
	- 62 bits: Random data

	This allows the UUID to double as a timestamp, saving space in the manifest.
	"""
	# Current time in milliseconds
	timestamp_ms = int(time.time() * 1000)

	# 48 bits for timestamp
	uuid_int = (timestamp_ms & 0xFFFFFFFFFFFF) << 80

	# Generate 80 bits of random data
	random_bits = int.from_bytes(os.urandom(10), 'big')

	# Merge random bits (we'll replace version/variant bits next)
	uuid_int |= (random_bits & 0xFFFFFFFFFFFFFFFFFFFF)

	# Set Version (7) - bits 48-51
	uuid_int &= ~(0xF << 76)
	uuid_int |= (0x7 << 76)

	# Set Variant (2) - bits 64-65
	uuid_int &= ~(0x3 << 62)
	uuid_int |= (0x2 << 62)

	return uuid_module.UUID(int=uuid_int)

def get_uuid_timestamp(uuid_obj: uuid_module.UUID) -> float:
	"""Extract timestamp from UUID if available, return 0 if not supported."""
	if uuid_obj.version == 7:
		# Extract 48-bit timestamp from top of UUID
		ts_ms = (uuid_obj.int >> 80) & 0xFFFFFFFFFFFF
		return ts_ms / 1000.0
	elif uuid_obj.version == 1:
		# UUID v1 timestamp is 100ns intervals since 1582-10-15
		return (uuid_obj.time - 0x01b21dd213814000) / 1e7
	return 0.0


# Formatted Printing Helpers

def print_info(msg: str, *args, **kwargs):
	print(f"{DIM_WHITE}INFO: {msg}{RESET}", *args, **kwargs)

def print_warning(msg: str, *args, **kwargs):
	print(f"{YELLOW}WARNING: {msg}{RESET}", *args, **kwargs)

def print_error(msg: str, *args, **kwargs):
	print(f"{RED}ERROR: {msg}{RESET}", *args, **kwargs)

def print_debug(msg: str, *args, **kwargs):
	print(f"{DIM_WHITE}[DEBUG] {msg}{RESET}", *args, **kwargs)

def print_success(msg: str, *args, **kwargs):
	print(f"{GREEN}SUCCESS: {msg}{RESET}", *args, **kwargs)

def strip_ansi_codes(text: str) -> str:
	return re.sub(r'\033\[[0-9;]*[a-zA-Z]', '', text)

# Build Manifest structure
#
# Format: [MAGIC:8][base64_payload]
#   - Magic: "MANIFEST" for scanning and identification
#   - Base64 payload follows directly after magic
#
BUILD_MANIFEST_MAGIC = b"MANIFEST"
BUILD_MANIFEST_MAGIC_STR = BUILD_MANIFEST_MAGIC.decode('ascii')
BUILD_MANIFEST_MAGIC_LEN = len(BUILD_MANIFEST_MAGIC)

# Helper Functions (TLV encoding/decoding)

def encode_tlv_binary(type_id: int, value: bytes) -> bytes:
	"""Encode binary value as TLV"""
	return struct.pack('BB', type_id, len(value)) + value

def encode_tlv_int(type_id: int, value: int, size: int) -> bytes:
	"""Encode integer value as TLV"""
	fmt = {1: 'B', 2: '<H', 4: '<I', 8: '<Q'}[size]
	payload = struct.pack(fmt, value)
	return struct.pack('BB', type_id, len(payload)) + payload

def encode_tlv_string(type_id: int, value: str) -> bytes:
	"""Encode string value as TLV"""
	payload = value.encode('utf-8')
	return struct.pack('BB', type_id, len(payload)) + payload

def decode_tlv_int(value_bytes: bytes, size: int) -> int:
	"""Decode integer value (value bytes only, no type/length header)"""
	fmt = {1: 'B', 2: '<H', 4: '<I', 8: '<Q'}[len(value_bytes)]
	return struct.unpack(fmt, value_bytes)[0]

def decode_tlv_string(value_bytes: bytes) -> str:
	"""Decode string value (value bytes only, no type/length header)"""
	return value_bytes.decode('utf-8')

def make_c_define(name: str, value: Any) -> List[Tuple[str, str]]:
	"""Helper to create C define tuple, returning empty list if value is None"""
	if value is None:
		return []
	return [(name, str(value))]

def extract_manifest(text_data: str, max_length: Optional[int] = None) -> str:
	"""Extract base64 manifest from text using header-based length detection.

	Text format: "MANIFEST" (ASCII) + base64(binary_manifest)
	Binary format (base64 decodes to): [VER:1][RES:1][LEN:2][PAYLOAD][CRC:2]

	The "MANIFEST" magic is ASCII text only - NOT encoded in base64.

	Algorithm:
	1. Find "MANIFEST" magic followed by valid base64 character
	2. Extract enough base64 chars to decode the header (8 chars = 6 bytes minimum)
	3. Parse the length field from the decoded header (at bytes 2-3)
	4. Calculate exact base64 length needed for full manifest
	5. Extract exactly that many base64 chars (skipping non-base64 chars)

	Returns base64 characters only (excluding the "MANIFEST" prefix).
	"""
	b64_data_chars = set('ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/')

	# Find magic followed by base64 (not part of an identifier)
	search_start = 0
	while True:
		magic_idx = text_data.find(BUILD_MANIFEST_MAGIC_STR, search_start)
		if magic_idx < 0:
			return ''
		# Verify followed by valid base64 character (data char, not padding)
		if (magic_idx + BUILD_MANIFEST_MAGIC_LEN < len(text_data) and
				text_data[magic_idx + BUILD_MANIFEST_MAGIC_LEN] in b64_data_chars):
			break
		search_start = magic_idx + 1

	# Calculate column offset of MANIFEST on its line (for block-format detection)
	# Handle both LF and CR line endings
	lf_pos = text_data.rfind('\n', 0, magic_idx)
	cr_pos = text_data.rfind('\r', 0, magic_idx)
	line_start = max(lf_pos, cr_pos)
	if line_start < 0:
		line_start = 0
	else:
		line_start += 1  # Skip the line ending character itself
	manifest_column = magic_idx - line_start

	pos = magic_idx + BUILD_MANIFEST_MAGIC_LEN

	# Helper: Extract base64 data chars with block-format support
	def extract_b64_chars(start_pos, count):
		"""Extract exactly 'count' base64 data chars starting from start_pos.

		Handles block-formatted manifests where base64 spans multiple lines.
		When a newline is encountered, skips 'manifest_column' characters on
		the next line (the prefix) before continuing to extract base64 data.

		Supports CR, LF, and CR/LF line endings.
		"""
		chars = []
		i = start_pos
		while len(chars) < count and i < len(text_data):
			c = text_data[i]

			# Handle line endings - skip prefix on continuation lines
			if c in '\r\n':
				# Skip CR, LF, or CR/LF
				if c == '\r' and i + 1 < len(text_data) and text_data[i + 1] == '\n':
					i += 2  # CR/LF
				else:
					i += 1  # CR or LF alone

				# Skip the prefix on the next line (manifest_column characters)
				skipped = 0
				while skipped < manifest_column and i < len(text_data):
					if text_data[i] in '\r\n':
						# Empty line or short line - stop extraction
						break
					i += 1
					skipped += 1
				continue

			if c in b64_data_chars:
				chars.append(c)
			elif c == '=':
				# Padding char - include it and stop extracting data chars
				chars.append(c)
				i += 1
				# Consume remaining padding chars
				while i < len(text_data) and text_data[i] == '=':
					chars.append('=')
					i += 1
				break
			# Skip other chars (whitespace, quotes, etc. on same line)
			i += 1
		return ''.join(chars), i

	# Step 1: Extract enough base64 to decode the header
	# Header is 4 bytes = need 8 base64 chars (decodes to 6 bytes, we only need first 4)
	header_b64, next_pos = extract_b64_chars(pos, 8)
	if len(header_b64) < 8:
		return ''  # Not enough data for header

	# Decode header to get length field
	try:
		header_bytes = base64.b64decode(header_b64)
		if len(header_bytes) < 4:
			return ''
		# Header structure: [VER:1][RES:1][LEN:2]
		# Version at byte 0, reserved at byte 1, length at bytes 2-3
		payload_len = struct.unpack('<H', header_bytes[2:4])[0]
	except Exception:
		return ''

	# Step 2: Calculate total binary size and required base64 chars
	# Total binary = 4 (header) + payload_len + 2 (CRC)
	total_binary_size = 4 + payload_len + 2
	# Base64 chars needed = ceil(total_binary_size * 4 / 3), then round up to multiple of 4
	b64_data_chars_needed = ((total_binary_size + 2) // 3) * 4  # Includes padding

	# Step 3: Extract remaining base64 chars (we already have 8)
	remaining_needed = b64_data_chars_needed - 8
	if remaining_needed > 0:
		remaining_b64, next_pos = extract_b64_chars(next_pos, remaining_needed)
		all_b64 = header_b64 + remaining_b64
	else:
		all_b64 = header_b64[:b64_data_chars_needed]

	# Step 4: Add padding if needed
	padding_needed = (4 - len(all_b64) % 4) % 4
	all_b64 += '=' * padding_needed

	if max_length and len(all_b64) > max_length:
		return all_b64[:max_length]

	return all_b64

# Manifest type constants for header byte 1 (formerly "reserved")
MANIFEST_TYPE_MINIMAL = 0
MANIFEST_TYPE_FULL = 1


def build_manifest(tlv_payload: bytes, manifest_type: int = MANIFEST_TYPE_FULL) -> bytes:
	"""
	Build binary TLV manifest (without magic prefix).

	Returns: [VERSION:1][TYPE:1][LENGTH:2][TLV_PAYLOAD][CRC:2]

	Header byte 0: Version (1 = current)
	Header byte 1: Manifest type (0 = MINIMAL, 1 = FULL)
	Header bytes 2-3: TLV payload length (little-endian uint16)

	The 8-byte "MANIFEST" magic is NOT included in this binary structure.
	It is prepended as ASCII text when embedding in files.

	CRC is calculated over the payload with CRC field as zeros.
	Total binary size: 4 (header) + len(payload) + 2 (CRC) = 6 + len(payload)

	Args:
		tlv_payload: Encoded TLV attribute data
		manifest_type: MANIFEST_TYPE_MINIMAL (0) or MANIFEST_TYPE_FULL (1)
	"""
	version = 1
	length = len(tlv_payload)
	header = struct.pack('<BBH', version, manifest_type, length)

	# CRC calculated over header + payload with CRC field as zeros
	data_for_crc = header + tlv_payload + b'\x00\x00'
	crc = zlib.crc32(data_for_crc) & 0xFFFF

	return header + tlv_payload + struct.pack('<H', crc)

def calculate_file_md5_excluding_manifest(filepath, debug=False):
	"""Calculate MD5 digest over file, excluding embedded manifest regions.

	Embedded format: "MANIFEST" (8 ASCII bytes) + base64([VER:1][RES:1][LEN:2][PAYLOAD][CRC:2])

	Scans for "MANIFEST" magic, decodes the following base64 to get the length,
	then calculates MD5 treating the entire manifest region as zeros.

	Args:
		filepath: Path to binary file
		debug: Enable debug output

	Returns:
		bytes: MD5 digest (16 bytes), or 16 zero bytes on error
	"""
	b64_chars = set(b'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=')

	try:
		with open(filepath, 'rb') as f:
			data = f.read()
	except Exception as e:
		if debug:
			print_debug(f"Failed to read {filepath}: {e}")
		return b'\x00' * 16

	md5 = hashlib.md5()
	offset = 0
	build_manifest_count = 0

	if debug:
		print_debug(f"Calculating file MD5 for {filepath} (size: {len(data)} bytes)")

	# Find all Build Manifests (format: "MANIFEST" + base64)
	while True:
		magic_offset = data.find(BUILD_MANIFEST_MAGIC, offset)
		if magic_offset == -1:
			# No more Build Manifests - process remaining data
			if offset < len(data):
				remaining = len(data) - offset
				md5.update(data[offset:])
				if debug:
					print_debug(f"  MD5 over {remaining} bytes at end (offset {offset:#x})")
			break

		# Process data before Build Manifest
		if magic_offset > offset:
			chunk_size = magic_offset - offset
			md5.update(data[offset:magic_offset])
			if debug:
				print_debug(f"  MD5 over {chunk_size} bytes before Build Manifest at {magic_offset:#x}")

		# Extract base64 following the magic
		try:
			b64_start = magic_offset + BUILD_MANIFEST_MAGIC_LEN

			# Extract base64 characters (skip newlines, quotes, etc.)
			b64_data = bytearray()
			i = b64_start
			while i < len(data) and len(b64_data) < 2000:  # Max reasonable size
				byte = data[i:i+1]
				if byte[0] in b64_chars:
					b64_data.append(byte[0])
					# Stop after we have enough base64 to decode header + reasonable payload
					if byte == b'=' and len(b64_data) >= 8:
						# Count consecutive padding
						j = i + 1
						while j < len(data) and data[j:j+1] == b'=' and len(b64_data) < 2000:
							b64_data.append(data[j])
							j += 1
						i = j
						break
				elif byte[0] in b'\n\r\t "\\':
					# Skip formatting characters
					pass
				else:
					# End of base64
					break
				i += 1

			if len(b64_data) < 8:
				if debug:
					print_debug(f"  Not enough base64 after magic at {magic_offset:#x}")
				offset = magic_offset + 8
				continue

			# Decode first 8 base64 chars to get header (decodes to 6 bytes, need 4)
			try:
				header_bytes = base64.b64decode(bytes(b64_data[:8]))
				if len(header_bytes) < 4:
					offset = magic_offset + 8
					continue
				# Header: [VER:1][RES:1][LEN:2]
				payload_len = struct.unpack('<H', header_bytes[2:4])[0]
			except Exception:
				offset = magic_offset + 8
				continue

			# Calculate binary size and required base64 length
			binary_size = 4 + payload_len + 2  # header + payload + CRC
			b64_len = ((binary_size + 2) // 3) * 4  # with padding

			# Total manifest text size = 8 (magic) + b64_len
			manifest_text_size = 8 + b64_len

			if debug:
				print_debug(f"  Found manifest at {magic_offset:#x}, text size {manifest_text_size} bytes")

			# Treat Build Manifest region as zeros for digest calculation
			md5.update(b'\x00' * manifest_text_size)
			if debug:
				print_debug(f"  MD5 over {manifest_text_size} zero bytes (manifest region)")

			# Move past Build Manifest
			offset = magic_offset + manifest_text_size
			build_manifest_count += 1

		except Exception as e:
			if debug:
				print_debug(f"  Failed to parse Build Manifest at {magic_offset:#x}: {e}")
			# Skip this magic and continue
			offset = magic_offset + 8

	result = md5.digest()
	if debug:
		print_debug(f"  Final MD5: {result.hex()} ({build_manifest_count} manifests excluded)")

	return result

# AttributeBase - Root of Hierarchy

class AttributeBase(ABC):
	"""
	Abstract base class for all Build Manifest attributes.

	Attributes are organized by data source (how they gather information):
	- GeneratedAttribute: Auto-generated (UUID, timestamp)
	- CLIAttribute: From command-line arguments
	- SVNAttribute: From SVN repository (cached at base class level)
	- FileParsingAttribute: Parse files like epivers.h, urev.c (cached at base class level)
	- BinaryAnalysisAttribute: Analyze firmware binaries (CRC, etc.)
	"""

	def __init__(
			self, type_id=None, short_name=None, name=None, enabled=True, allow_multiple=False,
			group='build', profile=Profile.FULL):
		"""
		Initialize attribute.

		Args:
			type_id: TLV type identifier (0x01-0xFF), None for base classes
			short_name: Short identifier (e.g., "uuid", "timestamp")
			name: Human-readable description
			enabled: Whether to include in generation
			allow_multiple: True if attribute can appear multiple times in manifest
			group: Attribute group for display filtering ('minimal', 'build', 'epi', etc.)
			profile: Profile for manifest inclusion - Profile.MINIMAL or Profile.FULL
		"""
		self.type_id = type_id
		self.short_name = short_name
		self.name = name
		self.enabled = enabled
		self.allow_multiple = allow_multiple
		self.group = group
		self.profile = profile

	@abstractmethod
	def gather(self, args):
		"""
		Gather value for this attribute from its data source.

		Args:
			args: argparse.Namespace with CLI arguments

		Returns:
			Value for this attribute, or None if unavailable.
			MUST emit warning message if data unavailable.
		"""
		pass

	@abstractmethod
	def encode(self, value) -> bytes:
		"""
		Encode value to complete TLV: [TYPE:1][LEN:1][VALUE:N]

		Args:
			value: Python value to encode

		Returns:
			Complete TLV bytes (type + length + value)
		"""
		pass

	@abstractmethod
	def decode(self, tlv_bytes: bytes) -> Any:
		"""
		Decode TLV bytes to Python value.

		Args:
			tlv_bytes: Complete TLV bytes (type + length + value)

		Returns:
			Decoded Python value
		"""
		pass

	@property
	def display_name(self) -> str:
		"""Return display name for report output. Defaults to self.name."""
		return self.name or self.short_name.replace('_', ' ').title()

	def format_display(self, value: Any) -> str:
		"""Format value for human-readable display."""
		return str(value) if value is not None else "(unknown)"

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		"""
		Format this attribute as report rows.

		Args:
			value: The decoded value for this attribute
			data: Full manifest data dict (for accessing related fields like dirty flag)

		Returns:
			List of (label, formatted_value) tuples to display in report.
			Default implementation returns a single row using display_name and format_display.
		"""
		if value is None:
			return []
		return [(self.display_name, self.format_display(value))]


	def in_minimal_manifest(self) -> bool:
		"""Return True if this attribute should be in the MINIMAL manifest.

		Attributes with Profile.MINIMAL go into both MINIMAL and FULL manifests.
		Attributes with Profile.FULL go only into the FULL manifest.
		"""
		return self.profile == Profile.MINIMAL

	def format_c_defines(self, value: Any) -> list:
		"""
		Generate C pre-processor defines for this attribute value.

		Each attribute can provide pre-formatted values for direct use in C code,
		eliminating the need for runtime parsing of the build manifest.

		Args:
			value: The attribute value

		Returns:
			List of tuples: [(define_name, define_value), ...]
			Empty list if no defines to generate.
		"""
		# Default: no pre-formatted defines
		return []

	def format_c_print_line(self, value: Any, name_width: int = 28) -> str:
		"""Generate printf line for displaying this attribute."""
		return ""

	def format_table_value(self, value: Any, data: Dict[str, Any], refs: Dict[str, Any]) -> Tuple[str, bool]:
		"""Format value for table display with diff highlighting info.

		Args:
			value: The attribute value
			data: Full manifest data dict
			refs: Reference values for diff highlighting

		Returns:
			Tuple of (formatted_value_string, is_different_from_ref)
		"""
		if value is None:
			return '(unknown)', False
		formatted = self.format_display(value)
		is_diff = refs.get(self.short_name) is not None and value != refs.get(self.short_name)
		return formatted, is_diff

	def get_table_display_name(self) -> str:
		"""Return column header name for table output."""
		return self.display_name

	def get_table_short_name(self) -> str:
		"""Return the short name to use for table column data key.

		Override in subclasses that need a different key (e.g., timestamp_str).
		"""
		return self.short_name

	def format_table_cell(self, value: Any, data: Dict[str, Any]) -> str:
		"""Format value for table cell display.

		Override in subclasses for special formatting (e.g., timestamp with elapsed time).

		Args:
			value: The attribute value
			data: Full result data dict (may contain related fields)

		Returns:
			Formatted string for display
		"""
		if value is None:
			return '(unknown)'
		return self.format_display(value)

	@classmethod
	def add_arguments(cls, parser) -> None:
		"""Add CLI arguments for this attribute class.

		Override in subclasses that need specific CLI arguments.
		"""
		pass

	@classmethod
	def get_description(cls) -> str:
		"""Return a short description of this attribute class."""
		return cls.__doc__ or cls.__name__


# Data Source Base Classes

class GeneratedAttribute(AttributeBase):
	"""
	Base class for auto-generated attributes (UUID, timestamp).

	These attributes generate their values automatically and don't
	require external data sources.
	"""

	# Subclasses must implement generation logic in gather()
	pass


class CLIAttribute(AttributeBase):
	"""
	Base class for attributes sourced from command-line arguments.

	These attributes extract values directly from args namespace.
	"""

	def get_arg_value(self, args, arg_name, default=None):
		"""Helper to safely extract argument value"""
		return getattr(args, arg_name, default)


class SVNAttribute(AttributeBase):
	"""
	Base class for attributes sourced from SVN repository.

	SVN data is cached at class level to avoid multiple `svn` command invocations.
	First SVNAttribute instance triggers data retrieval and caches result.
	"""

	# Class-level cache for SVN data
	_svn_cache: Dict[str, Tuple[Optional[int], Optional[bool]]] = {}

	@classmethod
	def _run_svn_command(cls, cmd: List[str], target_dir: str, fallback_dir: Optional[str] = None) -> Optional[subprocess.CompletedProcess]:
		"""Run SVN command with fallback to current directory if target_dir fails"""
		try:
			result = subprocess.run(cmd + [target_dir], capture_output=True, text=True, timeout=5, check=False)
			if result.returncode == 0:
				return result
			elif fallback_dir:
				print_warning(f"SVN {' '.join(cmd)} failed for '{target_dir}', trying current directory '.'")
				result = subprocess.run(cmd + [fallback_dir], capture_output=True, text=True, timeout=5, check=False)
				if result.returncode == 0:
					return result
				else:
					print_warning(f"SVN {' '.join(cmd)} failed for '.' as well")
			else:
				print_warning(f"SVN {' '.join(cmd)} failed for '{target_dir}' (explicit svn root provided or non-svn dir)")
		except Exception as e:
			print_warning(f"SVN {' '.join(cmd)} command failed with exception ({e})")
		return None

	@classmethod
	def get_svn_info(cls, source_dir: str, svn_root_dir: Optional[str] = None) -> Tuple[Optional[int], Optional[bool]]:
		"""
		Get SVN revision and dirty status with caching.

		Args:
			source_dir: Path to source directory (used if svn_root_dir is None)
			svn_root_dir: Optional. Explicit path to the SVN working copy root.

		Returns:
			(revision, dirty) tuple, each can be None if SVN unavailable or error.
		"""
		target_dir = svn_root_dir if svn_root_dir is not None else source_dir
		if not target_dir:
			return (None, None)

		# Check cache first (cache by target_dir)
		if target_dir in cls._svn_cache:
			return cls._svn_cache[target_dir]

		# Check if svn command exists
		try:
			result = subprocess.run(['which', 'svn'], capture_output=True, timeout=2, check=False)
			if result.returncode != 0:
				print_warning("'svn' command not found - omitting SVN attributes")
				cls._svn_cache[target_dir] = (None, None)
				return (None, None)
		except:
			cls._svn_cache[target_dir] = (None, None)
			return (None, None)

		# Get SVN revision
		revision = None
		fallback_dir = None if svn_root_dir else '.'
		result = cls._run_svn_command(['svn', 'info'], target_dir, fallback_dir)
		if result:
			for line in result.stdout.split('\n'):
				if line.startswith('Revision:'):
					revision = int(line.split(':')[1].strip())
					break
			if not revision and fallback_dir:
				print_warning("No revision found in svn info output")

		# Get SVN dirty status
		dirty = None
		result = cls._run_svn_command(['svn', 'status'], target_dir, fallback_dir)
		if result:
			dirty = bool(result.stdout.strip())

		cls._svn_cache[target_dir] = (revision, dirty)
		return (revision, dirty)


# File Parsing Base Classes with Caching

class FileParsingAttribute(AttributeBase):
	"""
	Abstract base class for attributes that parse files.

	Uses class-level cache to avoid re-parsing the same file multiple times
	across different attribute instances.
	"""
	_cache: Dict[str, Dict[str, Any]] = {}


class EpiVersionFileParser(FileParsingAttribute):
	"""
	Base class for attributes parsed from epivers.h file.

	Parses EPI version defines (major, minor, rc, version_str, custom_vers, bsp_patch).
	Results are cached at module level - multiple attributes reading the same file
	share the parsed data.
	"""

	@staticmethod
	def parse_epivers_file(epivers_path: str) -> Dict[str, Any]:
		"""
		Parse epivers.h file with caching.

		Returns dict with keys: major, minor, rc, version_str, custom_vers, bsp_patch
		"""
		if not epivers_path or not os.path.exists(epivers_path):
			return {}

		# Check cache
		cache_key = f"epivers:{epivers_path}"
		if cache_key in FileParsingAttribute._cache:
			return FileParsingAttribute._cache[cache_key]

		data = {}
		try:
			with open(epivers_path, 'r') as f:
				content = f.read()

			# Use regex for robust parsing that handles whitespace variations and comments
			import re

			# Integer defines: #define NAME value[u] [/* comment */]
			# Pattern matches: optional whitespace, define name, whitespace, digits, optional 'u', rest of line
			int_patterns = {
				'major': r'#define\s+EPI_MAJOR_VERSION\s+(\d+)u?\b',
				'minor': r'#define\s+EPI_MINOR_VERSION\s+(\d+)u?\b',
				'rc': r'#define\s+EPI_RC_NUMBER\s+(\d+)u?\b',
			}

			for key, pattern in int_patterns.items():
				match = re.search(pattern, content)
				if match:
					data[key] = int(match.group(1))

			# String defines: #define NAME "value" [rest]
			# Pattern matches first quoted string, handles escaped quotes
			# Note: This extracts only the first quoted string, not macro concatenations
			str_patterns = {
				'version_str': r'#define\s+EPI_VERSION_STR\s+"((?:[^"\\]|\\.)*)"',
				'custom_vers': r'#define\s+EPI_CUSTOM_VERS\s+"((?:[^"\\]|\\.)*)"',
				'bsp_patch': r'#define\s+EPI_BSP_PATCH\s+"((?:[^"\\]|\\.)*)"',
			}

			for key, pattern in str_patterns.items():
				# Only match if not followed by 'include' (to avoid matching include directives)
				pattern_with_exclude = pattern + r'(?!\s*include)'
				match = re.search(pattern_with_exclude, content, re.IGNORECASE)
				if match:
					value = match.group(1)
					# Empty string becomes None for consistency
					data[key] = value if value else None
		except Exception as e:
			print_warning(f"Failed to parse epivers.h ({e})")

		# Cache result
		FileParsingAttribute._cache[cache_key] = data
		return data



class UCodeVersionFileParser(FileParsingAttribute):
	"""
	Base class for attributes parsed from urev.c file.

	Parses uCode version defines (major, minor, url, diff_ct).
	Results are cached at module level - multiple attributes reading the same file
	share the parsed data.
	"""

	@staticmethod
	def parse_ucode_version_file(ucode_path: str) -> Dict[str, Any]:
		"""
		Parse urev.c file with caching.

		Returns dict with keys: major, minor, url, diff_ct
		"""
		if not ucode_path or not os.path.exists(ucode_path):
			return {}

		# Check cache
		cache_key = f"ucode:{ucode_path}"
		if cache_key in FileParsingAttribute._cache:
			return FileParsingAttribute._cache[cache_key]

		data = {}
		try:
			with open(ucode_path, 'r') as f:
				content = f.read()

			# Use regex for robust parsing
			import re

			# Parse integer values (major, minor, diff_ct)
			# Supports both old format (_bommajor) and new format (urev_major_)
			for label in ['major', 'minor', 'diff_ct']:
				patterns = [
					rf'urev_{label}_\s*=\s*(\d+)',  # New format: urev_major_ = 2072
					rf'(?:_bom{label}|_{label})\s*=\s*(\d+)',  # Old format: _bommajor = 10
				]
				for pattern in patterns:
					match = re.search(pattern, content)
					if match:
						data[label] = int(match.group(1))
						break

			# String value (url): match quoted string after '='
			# Supports both old format (_bomurl) and new format (urev_url_[])
			url_patterns = [
				r'urev_url_\[\]\s*=\s*"((?:[^"\\]|\\.)*)"',  # New format: urev_url_[] = "..."
				r'(?:_bomurl|_url)\s*=\s*"((?:[^"\\]|\\.)*)"',  # Old format
			]
			for pattern in url_patterns:
				match = re.search(pattern, content)
				if match:
					data['url'] = match.group(1)
					break
		except Exception as e:
			print_warning(f"Failed to parse uCode version file ({e})")

		# Cache result
		FileParsingAttribute._cache[cache_key] = data
		return data



class BinaryAnalysisAttribute(AttributeBase):
	"""
	Base class for attributes that analyze firmware binaries (CRC, etc.).

	These attributes require access to the compiled firmware binary.
	"""
	pass


# Concrete Attribute Implementations

# Generated Attributes (0x01-0x02)

class UUIDAttribute(GeneratedAttribute):
	"""Build UUID - Unique identifier for this build, embeds timestamp.

	**Replaces Legacy Mechanisms:**
	- Partially replaces FWID (FD-only) - UUID provides universal unique identification for both NIC and FD
	- FWID limitation: Only available on FD platforms, not on NIC
	- UUID advantage: Works on all platforms, truly unique per build

	**Usage:**
	- Auto-generated: Fresh UUID v7 (RFC 9562) created for each build
	- Contains embedded millisecond-precision timestamp

	**Implementation:**
	- Type ID: 0x01
	- Format: 16 bytes (binary UUID)
	- Profile: MINIMAL (always included)
	- Group: minimal
	"""

	PLACEHOLDER = "00000000-0000-7000-8000-000000000000"

	def __init__(self):
		super().__init__(
			type_id=0x01,
			short_name='uuid',
			name='Build UUID (RFC 9562)',
			group='minimal',
			profile=Profile.MINIMAL
		)
		self._generated_uuid = None

	def gather(self, args):
		if getattr(args, 'placeholder', False):
			return self.PLACEHOLDER
		if self._generated_uuid is None:
			self._generated_uuid = str(generate_uuid())
		return self._generated_uuid

	def encode(self, value):
		uuid_bytes = uuid_module.UUID(value).bytes
		return encode_tlv_binary(self.type_id, uuid_bytes)

	def decode(self, tlv_bytes):
		return str(uuid_module.UUID(bytes=tlv_bytes))

	def format_display(self, value):
		return str(value)

	def format_c_defines(self, value):
		return []

	def format_c_print_line(self, value, name_width=28):
		return ""


class TimestampAttribute(GeneratedAttribute):
	"""Build timestamp - derived from UUID, NOT stored separately in manifest.

	The timestamp is embedded in the UUID v7 (48-bit millisecond precision).
	This attribute exists only to generate C defines for convenient access.
	The timestamp cannot be overridden via command-line; it is always derived
	from the UUID to maintain a single source of truth.

	**C Defines Generated:**
	- BCM_BUILD_TIMESTAMP: Unix epoch seconds (UTC)
	- BCM_BUILD_DATE_LOCAL: Local date string (e.g., "Feb 12 2026")
	- BCM_BUILD_DATE_UTC: UTC date string
	- BCM_BUILD_TIME_LOCAL: Local time with timezone (e.g., "13:25:44 CET")
	- BCM_BUILD_TIME_UTC: UTC time (e.g., "12:25:44 UTC")

	**Implementation:**
	- Type ID: 0x02 (not encoded - timestamp is in UUID)
	- Format: Derived from UUID, generates C defines only
	- Profile: FULL (for C defines, not TLV encoding)
	- Group: minimal
	"""

	def __init__(self):
		super().__init__(
			type_id=0x02,
			short_name='timestamp',
			name='Build timestamp',
			group='minimal',
			profile=Profile.FULL
		)

	PLACEHOLDER_TIMESTAMP = 0

	def gather(self, args):
		if getattr(args, 'placeholder', False):
			return self.PLACEHOLDER_TIMESTAMP
		uuid_attr = UUIDAttribute()
		uuid_str = uuid_attr.gather(args)
		if uuid_str:
			return int(get_uuid_timestamp(uuid_module.UUID(uuid_str)))
		return None

	def encode(self, value):
		# NOT encoded in manifest, but embedded in UUID
		return b''

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=4)

	def format_display(self, value):
		if value is None:
			return '(unknown)'
		dt_local = datetime.fromtimestamp(value)
		dt_utc = datetime.utcfromtimestamp(value)
		tz_name = time.strftime('%Z')
		elapsed = format_elapsed_time(time.time() - value)
		return f"{dt_local.strftime('%Y-%m-%d %H:%M:%S')} {tz_name} / {dt_utc.strftime('%H:%M:%S')} UTC ({elapsed})"

	def format_c_defines(self, value):
		return []

	def format_c_print_line(self, value, name_width=28):
		return ""

	@property
	def display_name(self) -> str:
		return "Build time"

	def get_table_short_name(self) -> str:
		return 'timestamp_str'

	def format_table_cell(self, value: Any, data: Dict[str, Any]) -> str:
		if value is None:
			return '(unknown)'
		elapsed = format_elapsed_time(time.time() - data.get('timestamp_epoch', 0))
		return f"{value} ({elapsed})"

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		if value is None:
			return []
		return [(self.display_name, self.format_display(value))]


# SVN Attributes (0x03-0x04)

class SVNRevisionAttribute(SVNAttribute):
	"""SVN revision number.

	**Replaces Legacy Mechanisms:**
	- Replaces manual SVN revision tracking in version strings
	- Replaces ad-hoc `$Id$` keyword expansion

	**Usage:**
	- Auto-generated: Queried from SVN working copy using `svn info`
	- Data source: SVN repository metadata via `svn info` command
	- Note: Use `--svn-root <path>` to specify SVN working copy path

	**Implementation:**
	- Type ID: 0x03
	- Format: 4 bytes (uint32 revision number)
	- Profile: FULL
	- Group: minimal
	- Note: Omitted if SVN unavailable or not in working copy
	"""

	def __init__(self):
		super().__init__(
			type_id=0x03,
			short_name='svn_revision',
			name='SVN revision number',
			group='minimal',
			profile=Profile.FULL
		)

	def gather(self, args):
		source_dir = getattr(args, 'source_dir', None)
		if source_dir:
			revision, _ = self.get_svn_info(source_dir)
			if revision is None:
				print_warning("SVN revision unavailable - omitting from build manifest")
			return revision
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=4)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=4)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_SVN_REVISION', str(value) if value is not None else None)

	def format_c_print_line(self, value, name_width=28):
		if value is None:
			return ""
		return f'\tprintf("%-{name_width}s %u\\n", "SVN revision:", BCM_BUILD_SVN_REVISION);'

	@property
	def display_name(self) -> str:
		return "SVN revision"

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		if value is None:
			return []
		dirty = data.get('dirty', 0)
		dirty_str = " (dirty)" if dirty else " (clean)"
		return [(self.display_name, f"{value}{dirty_str}")]


class SVNDirtyAttribute(SVNAttribute):
	"""SVN dirty flag (1 if uncommitted changes, 0 if clean).

	**Replaces Legacy Mechanisms:**
	- Replaces manual "modified" indicators in build strings

	**Usage:**
	- Auto-generated: Determined by `svn status` (checks for uncommitted changes)
	- Data source: SVN working copy status via `svn status` command

	**Implementation:**
	- Type ID: 0x04
	- Format: 1 byte (0 = clean, 1 = dirty)
	- Profile: FULL
	- Group: minimal
	- Note: Omitted if SVN unavailable
	"""

	def __init__(self):
		super().__init__(
			type_id=0x04,
			short_name='dirty',
			name='SVN dirty flag',
			group='minimal',
			profile=Profile.FULL
		)

	def gather(self, args):
		source_dir = getattr(args, 'source_dir', None)
		if source_dir:
			_, dirty = self.get_svn_info(source_dir)
			if dirty is None:
				print_warning("SVN dirty status unavailable - omitting from build manifest")
				return None
			return 1 if dirty else 0
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=1)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=1)

	def format_display(self, value):
		return "true" if value else "false"


	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_SVN_DIRTY', '1' if value else '0' if value is not None else None)

	def format_c_print_line(self, value, name_width=28):
		if value is None:
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "SVN dirty:", BCM_BUILD_SVN_DIRTY ? "Yes" : "No");'

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# Dirty flag is displayed as part of SVN Revision row, not separately
		return []


# CLI/String Attributes (0x05-0x09, 0x15)

class ConfigStringAttribute(CLIAttribute):
	"""Build configuration string (e.g., "debug-apdef-stadef" or "6726b0-ram_config_pcie_fdap_internal").

	**Replaces Legacy Mechanisms:**
	- Replaces BUILD_ID_STR variable in makefiles
	- BUILD_ID_STR limitation: Not unique per build, just identifies configuration
	- Config string advantage: Clear separation of config name vs unique build ID (UUID)

	**Usage:**
	- Optional: Use `--build-id-str` argument (default: "unknown")
	- Data source: Command-line argument (configuration name)
	- Example: `build_manifest.py generate --build-id-str debug-apdef-stadef --output header.h`

	**Implementation:**
	- Type ID: 0x05
	- Format: Variable-length string
	- Profile: FULL
	- Group: build
	"""

	def __init__(self):
		super().__init__(
			type_id=0x05,
			short_name='build_id_str',
			name='Build configuration string',

			group='build'
		)

	def gather(self, args):
		return self.get_arg_value(args, 'build_id_str')

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_CONFIG_STR', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Build config:", BCM_BUILD_CONFIG_STR);'


class ImageIDAttribute(CLIAttribute):
	"""Image identifier string (platform + build configuration).

	Provides a human-readable identifier combining platform prefix with build configuration.
	Format: "<platform_prefix> <build_config_string>" (e.g., "NIC debug-apdef-stadef" or
	"FD 6726b0-ram_config_pcie_fdap_internal_airiq").

	**Note**: This is NOT the same as FWID. FWID is a CRC hash (format "01-eb4ea2a3")
	computed over the firmware binary. Image ID is a descriptive string.

	**Usage:**
	- Optional: Use `--image-id-prefix` argument (e.g., "NIC", "FD", default: "unknown")
	- Data source: Command-line arguments (image_id_prefix + build_id_str)
	- Example: `build_manifest.py generate --image-id-prefix NIC --build-id-str debug-apdef-stadef --output header.h`
	- Result: "NIC debug-apdef-stadef"

	**Implementation:**
	- Type ID: 0x06
	- Format: Variable-length string
	- Profile: FULL
	- Group: build
	"""

	def __init__(self):
		super().__init__(
			type_id=0x06,
			short_name='image_id',
			name='Image identifier',

			group='build'
		)

	def gather(self, args):
		# Combine image_id_prefix and build_id_str
		prefix = self.get_arg_value(args, 'image_id_prefix', '')
		build_str = self.get_arg_value(args, 'build_id_str', '')
		if prefix:
			return f"{prefix} {build_str}"
		return build_str

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_IMAGE_ID', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Image ID:", BCM_BUILD_IMAGE_ID);'


class CustomDataAttribute(CLIAttribute):
	"""Custom user-defined key:value data.

	**Replaces Legacy Mechanisms:**
	- Replaces ad-hoc build tags and custom version strings
	- Legacy limitation: No standardized format, hard to parse
	- Custom data advantage: Structured key:value format, multiple entries supported

	**Usage:**
	- Optional: Use `--custom key:value` (can be specified multiple times)
	- Data source: Command-line arguments
	- Example: `--custom experiment_id:42 --custom build_tag:alpha`
	- Format: Each entry stored as "key=value" string

	**Implementation:**
	- Type ID: 0x07
	- Format: Variable-length string ("key=value")
	- Profile: FULL
	- Group: custom
	- Note: Allows multiple instances (use --custom multiple times)
	"""

	def __init__(self):
		super().__init__(
			type_id=0x07,
			short_name='custom',
			name='Custom data',

			allow_multiple=True,
			group='custom'
		)

	def gather(self, args):
		"""Gather all custom key:value pairs from CLI.

		Returns list of "key=value" strings, or None if no custom data.
		"""
		customs = getattr(args, 'custom', None)
		if not customs:
			return None
		# Convert list of "key:value" or "key=value" to normalized "key=value" format
		result = []
		for item in customs:
			if ':' in item and '=' not in item:
				# Convert key:value to key=value
				key, _, value = item.partition(':')
				result.append(f"{key}={value}")
			else:
				result.append(item)
		return result if result else None

	def encode(self, value):
		"""Encode custom data to TLV bytes.

		If value is a list, returns concatenated TLVs for all items.
		"""
		if isinstance(value, list):
			return b''.join(encode_tlv_string(self.type_id, v) for v in value)
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_display(self, value):
		if isinstance(value, list):
			return ', '.join(value)
		return str(value) if value else "(unknown)"


	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		"""Format custom data as multiple rows, one per key=value pair."""
		if value is None:
			return []
		rows = []
		items = value if isinstance(value, list) else [value]
		for item in items:
			item_str = str(item)
			if '=' in item_str:
				key, val = item_str.split('=', 1)
				rows.append((f"Custom ({key})", val))
			elif ':' in item_str:
				key, val = item_str.split(':', 1)
				rows.append((f"Custom ({key})", val))
			else:
				rows.append(("Custom", item_str))
		return rows


class BuildUserAttribute(CLIAttribute):
	"""Build user (username who built the firmware).

	**Usage:**
	- Auto-generated: Current username from environment ($USER)
	- Manual override: Use `--build-user <username>`
	- Data source: Environment variable or command-line

	**Implementation:**
	- Type ID: 0x08
	- Format: Variable-length string
	- Profile: FULL
	- Group: build
	"""

	def __init__(self):
		super().__init__(
			type_id=0x08,
			short_name='build_user',
			name='Build user',

			group='build'
		)

	def gather(self, args):
		return self.get_arg_value(args, 'build_user', os.environ.get('USER', ''))

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_USER', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Build user:", BCM_BUILD_USER);'


class BuildMachineAttribute(CLIAttribute):
	"""Build machine (hostname of the build server).

	**Usage:**
	- Auto-generated: Current hostname from socket.gethostname()
	- Manual override: Use `--build-machine <hostname>`
	- Data source: System hostname or command-line

	**Implementation:**
	- Type ID: 0x09
	- Format: Variable-length string
	- Profile: FULL
	- Group: build
	"""

	def __init__(self):
		super().__init__(
			type_id=0x09,
			short_name='build_machine',
			name='Build machine',

			group='build'
		)

	def gather(self, args):
		import socket
		return self.get_arg_value(args, 'build_machine', socket.gethostname())

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_MACHINE', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Build machine:", BCM_BUILD_MACHINE);'


class BuildDirectoryAttribute(CLIAttribute):
	"""Build directory (path where firmware was built).

	**Usage:**
	- Auto-generated: Current working directory (os.getcwd())
	- Manual override: Use `--build-dir <path>`
	- Data source: Current directory or command-line

	**Implementation:**
	- Type ID: 0x15
	- Format: Variable-length string
	- Profile: FULL
	- Group: build
	"""

	def __init__(self):
		super().__init__(
			type_id=0x15,
			short_name='build_dir',
			name='Build directory',

			group='build'
		)

	def gather(self, args):
		return self.get_arg_value(args, 'build_dir', None)

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_DIR', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Build directory:", BCM_BUILD_DIR);'


# EPI Attributes (0x10-0x13, 0x16-0x17)

class EPIMajorAttribute(EpiVersionFileParser):
	"""EPI major version.

	**Usage:**
	- Auto-generated: Parsed from epivers.h file
	- Data source: `--epivers-file <path>`

	**Implementation:**
	- Type ID: 0x10
	- Format: 1 byte (uint8)
	- Profile: FULL
	- Group: epi
	"""

	def __init__(self):
		super().__init__(
			type_id=0x10,
			short_name='epi_major',
			name='EPI major version',
			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			return data.get('major')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=1)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=1)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_EPI_MAJOR', str(value) if value is not None else None)

	def format_c_print_line(self, value, name_width=28):
		if value is None:
			return ""
		# Print combined EPI version
		return f'\tprintf("%-{name_width}s %u.%u.%u\\n", "EPI Version:", BCM_BUILD_EPI_MAJOR, BCM_BUILD_EPI_MINOR, BCM_BUILD_EPI_RC);'

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		"""Format combined EPI version from all EPI fields."""
		if value is None:
			return []
		# Combine major.minor.rc (version_str)
		parts = [str(value)]
		if 'epi_minor' in data:
			parts.append(str(data['epi_minor']))
		if 'epi_rc' in data:
			parts.append(str(data['epi_rc']))
		epi_str = '.'.join(parts)
		if 'epi_version_str' in data:
			epi_str += f" ({data['epi_version_str']})"
		return [("EPI Version", epi_str)]


class EPIMinorAttribute(EpiVersionFileParser):
	"""EPI minor version.

	**Usage:**
	- Auto-generated: Parsed from epivers.h file
	- Data source: `--epivers-file <path>`

	**Implementation:**
	- Type ID: 0x11
	- Format: 1 byte (uint8)
	- Profile: FULL
	- Group: epi
	"""

	def __init__(self):
		super().__init__(
			type_id=0x11,
			short_name='epi_minor',
			name='EPI minor version',
			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			return data.get('minor')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=1)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=1)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_EPI_MINOR', str(value) if value is not None else None)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# Minor is displayed as part of EPIMajor combined row
		return []


class EPIRCAttribute(EpiVersionFileParser):
	"""EPI release candidate number.

	**Usage:**
	- Auto-generated: Parsed from epivers.h file
	- Data source: `--epivers-file <path>`

	**Implementation:**
	- Type ID: 0x12
	- Format: 1 byte (uint8)
	- Profile: FULL
	- Group: epi
	"""

	def __init__(self):
		super().__init__(
			type_id=0x12,
			short_name='epi_rc',
			name='EPI RC number',
			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			return data.get('rc')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=1)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=1)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_EPI_RC', str(value) if value is not None else None)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# RC is displayed as part of EPIMajor combined row
		return []


class EPIVersionStringAttribute(EpiVersionFileParser):
	"""EPI version string.

	**Usage:**
	- Auto-generated: Parsed from epivers.h file
	- Data source: `--epivers-file <path>`

	**Implementation:**
	- Type ID: 0x13
	- Format: Variable-length string
	- Profile: FULL
	- Group: epi
	"""

	def __init__(self):
		super().__init__(
			type_id=0x13,
			short_name='epi_version_str',
			name='EPI version string',
			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			return data.get('version_str')
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_EPI_VERSION_STR', f'"{value}"' if value else None)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# Version string is displayed as part of EPIMajor combined row
		return []


class EPICustomVersAttribute(EpiVersionFileParser):
	"""EPI custom version suffix."""

	def __init__(self):
		super().__init__(
			type_id=0x16,
			short_name='epi_custom_vers',
			name='EPI custom version',

			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			custom = data.get('custom_vers', '')
			return custom if custom else None
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)


class EPIBSPPatchAttribute(EpiVersionFileParser):
	"""EPI BSP patch level."""

	def __init__(self):
		super().__init__(
			type_id=0x17,
			short_name='epi_bsp_patch',
			name='EPI BSP patch',

			group='epi'
		)

	def gather(self, args):
		epivers_path = getattr(args, 'epivers_file', None)
		if epivers_path:
			data = self.parse_epivers_file(epivers_path)
			bsp = data.get('bsp_patch', '')
			return bsp if bsp else None
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)


# Build Environment Attributes (0x18-0x1B)

class GCCVersionAttribute(CLIAttribute):
	"""GCC compiler version."""

	def __init__(self):
		super().__init__(
			type_id=0x18,
			short_name='gcc_version',
			name='GCC version',

			group='build'
		)

	def gather(self, args):
		# Check CLI first
		gcc_version = self.get_arg_value(args, 'gcc_version', None)
		if gcc_version:
			return gcc_version
		# Try to get from gcc --version command
		try:
			result = subprocess.run(['gcc', '--version'], capture_output=True, text=True, timeout=2, check=False)
			if result.returncode == 0:
				# Extract version from first line (e.g., "gcc (GCC) 4.9.3")
				first_line = result.stdout.split('\n')[0]
				# Match version pattern: digits.digits.digits
				import re
				match = re.search(r'(\d+\.\d+\.\d+)', first_line)
				if match:
					return match.group(1)
		except Exception:
			pass
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_GCC_VERSION', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "GCC version:", BCM_BUILD_GCC_VERSION);'


class LinuxKernelVersionAttribute(CLIAttribute):
	"""Linux kernel version (NIC builds only)."""

	def __init__(self):
		super().__init__(
			type_id=0x1B,
			short_name='linux_kernel_version',
			name='Linux kernel version',

			group='build'
		)

	def gather(self, args):
		# Check CLI first
		linux_version = self.get_arg_value(args, 'linux_kernel_version', None)
		if linux_version:
			return linux_version
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_LINUX_VERSION', f'"{value}"' if value else None)

	def format_c_print_line(self, value, name_width=28):
		# Match the logic from format_c_defines: only generate printf if define is generated
		if not value:  # Reject None, empty string, or any other falsy value
			return ""
		return f'\tprintf("%-{name_width}s %s\\n", "Linux kernel version:", BCM_BUILD_LINUX_VERSION);'


# File Digest Attribute (0x14)

class FileDigestAttribute(BinaryAnalysisAttribute):
	"""MD5 digest over firmware image (excluding build manifests).

	**Replaces Legacy Mechanisms:**
	- **Replaces FWID** (FD-only CRC hash, format "01-eb4ea2a3")
	- FWID limitation: FD-only, CRC32 has weak collision resistance
	- MD5 advantage: Works on NIC and FD, stronger collision resistance (128-bit vs 32-bit)
	- Use for exact binary matching and tamper detection
	- Complements UUID (UUID identifies build, MD5 verifies binary integrity)

	**Usage:**
	- Auto-generated: Calculated from firmware binary
	- Required: Use `--firmware-binary <path>` to specify binary file
	- Data source: MD5 hash of binary file, excluding embedded build manifests
	- Example: `--firmware-binary build/wl.ko`

	**Implementation:**
	- Type ID: 0x14
	- Format: 16 bytes (MD5 hash)
	- Profile: FULL
	- Group: file
	- Note: Manifests are excluded from hash to avoid circular dependency
	- Note: Can be patched later using `build_manifest.py patch` command
	"""

	def __init__(self):
		super().__init__(
			type_id=0x14,
			short_name='file_md5',
			name='File MD5',

			group='file'
		)

	def gather(self, args):
		firmware_binary = getattr(args, 'firmware_binary', None)
		if firmware_binary:
			return b'\x00' * 16
		return None

	def encode(self, value):
		if value is None:
			value = b'\x00' * 16
		if isinstance(value, str):
			value = bytes.fromhex(value)
		return struct.pack('BB', self.type_id, 16) + value

	def decode(self, value_bytes):
		if len(value_bytes) != 16:
			return None
		# All zeros: reserved space, not yet patched - show as "unavailable"
		if value_bytes == b'\x00' * 16:
			return "unavailable"
		# Return hex string for JSON serializability
		return value_bytes.hex()

	def format_display(self, value):
		if value is None:
			return "(unknown)"
		if value == "unavailable":
			return "unavailable"
		if isinstance(value, bytes):
			return value.hex()
		return str(value)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		"""Always show File MD5 row (display "unavailable" if not patched)."""
		return [(self.display_name, self.format_display(value))]

	def format_c_defines(self, value):
		# File MD5 is not available at compile time - it's calculated and patched post-build.
		# Do not generate BCM_BUILD_FILE_MD5 define.
		return []

	def format_c_print_line(self, value, name_width=28):
		# File MD5 is not available at compile time - do not generate printf.
		# The correct MD5 is in the binary manifest and can be extracted by tools.
		return ""


# uCode Attributes (0x20-0x27)

class UCodeMajorAttribute(UCodeVersionFileParser):
	"""uCode major version."""

	def __init__(self):
		super().__init__(
			type_id=0x20,
			short_name='ucode_major',
			name='uCode major version',

			group='ucode'
		)

	def gather(self, args):
		ucode_file = getattr(args, 'ucode_version_file', None)
		if ucode_file:
			data = self.parse_ucode_version_file(ucode_file)
			return data.get('major')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=2)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=2)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_UCODE_MAJOR', str(value) if value is not None else None)

	def format_c_print_line(self, value, name_width=28):
		if value is None:
			return ""
		return f'\tprintf("%-{name_width}s %u.%u\\n", "uCode Version:", BCM_BUILD_UCODE_MAJOR, BCM_BUILD_UCODE_MINOR);'

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		"""Format combined uCode version from all uCode fields."""
		if value is None:
			return []
		# Combine major.minor with optional diff count
		ucode_ver = f"{value}.{data.get('ucode_minor', '?')}"
		diff_ct = data.get('ucode_diff_ct', 0)
		if diff_ct and diff_ct > 0:
			ucode_ver += f" ({diff_ct} local changes)"
		return [("uCode Version", ucode_ver)]


class UCodeMinorAttribute(UCodeVersionFileParser):
	"""uCode minor version."""

	def __init__(self):
		super().__init__(
			type_id=0x21,
			short_name='ucode_minor',
			name='uCode minor version',

			group='ucode'
		)

	def gather(self, args):
		ucode_file = getattr(args, 'ucode_version_file', None)
		if ucode_file:
			data = self.parse_ucode_version_file(ucode_file)
			return data.get('minor')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=2)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=2)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_UCODE_MINOR', str(value) if value is not None else None)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# Minor is displayed as part of UCodeMajor combined row
		return []


class UCodePathAttribute(UCodeVersionFileParser):
	"""uCode repository path."""

	def __init__(self):
		super().__init__(
			type_id=0x22,
			short_name='ucode_path',
			name='uCode repository path',

			group='ucode'
		)

	def gather(self, args):
		ucode_file = getattr(args, 'ucode_version_file', None)
		if ucode_file:
			data = self.parse_ucode_version_file(ucode_file)
			return data.get('url')
		return None

	def encode(self, value):
		return encode_tlv_string(self.type_id, value)

	def decode(self, tlv_bytes):
		return decode_tlv_string(tlv_bytes)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_UCODE_PATH', f'"{value}"' if value else None)


class UCodeDiffCountAttribute(UCodeVersionFileParser):
	"""uCode uncommitted changes count."""

	def __init__(self):
		super().__init__(
			type_id=0x24,
			short_name='ucode_diff_ct',
			name='uCode diff count',

		)

	def gather(self, args):
		ucode_file = getattr(args, 'ucode_version_file', None)
		if ucode_file:
			data = self.parse_ucode_version_file(ucode_file)
			return data.get('diff_ct')
		return None

	def encode(self, value):
		return encode_tlv_int(self.type_id, value, size=2)

	def decode(self, tlv_bytes):
		return decode_tlv_int(tlv_bytes, size=2)

	def format_c_defines(self, value):
		return make_c_define('BCM_BUILD_UCODE_DIFF_CT', str(value) if value is not None else None)

	def format_display_rows(self, value: Any, data: Dict[str, Any]) -> List[Tuple[str, str]]:
		# Diff count is displayed as part of UCodeMajor combined row
		return []


# Attribute Registry - uses introspection to discover all concrete attribute classes

def get_all_attributes():
	"""
	Return list of all concrete attribute instances, ordered by type_id.

	Uses introspection to discover all AttributeBase subclasses in this module.
	Concrete classes are identified by having:
	1. A type_id attribute (not None)
	2. A profile != 'none' (base classes use 'none' to exclude themselves)
	"""
	import inspect

	# Get all classes from current module that inherit from AttributeBase
	current_module = inspect.getmodule(AttributeBase)
	concrete_classes = []

	for name, cls in inspect.getmembers(current_module, inspect.isclass):
		# Must be subclass of AttributeBase
		if not issubclass(cls, AttributeBase):
			continue
		# Must be defined in this module (not imported)
		if inspect.getmodule(cls) != current_module:
			continue
		# Skip abstract classes (those with abstract methods)
		if inspect.isabstract(cls):
			continue
		concrete_classes.append(cls)

	# Instantiate all concrete classes and filter by type_id and profile
	instances = []
	for cls in concrete_classes:
		try:
			instance = cls()
			# Must have a valid type_id (concrete attribute class)
			if hasattr(instance, 'type_id') and instance.type_id is not None:
				instances.append(instance)
		except TypeError:
			# Class requires arguments, skip
			pass

	# Sort by type_id to ensure consistent ordering
	instances.sort(key=lambda a: a.type_id)
	return instances


def get_available_groups():
	"""
	Return sorted list of unique group names from all attribute classes.

	Dynamically discovers groups by inspecting all concrete attribute classes.
	"""
	all_attrs = get_all_attributes()
	groups = set()
	for attr in all_attrs:
		if hasattr(attr, 'group') and attr.group:
			groups.add(attr.group)
	return sorted(groups)


def filter_attributes_by_group(attrs_filter: str):
	"""
	Filter attributes by group specification.

	Args:
		attrs_filter: Comma-separated list of groups (minimal, build, epi, ucode, hw, file, custom, all).

	Returns:
		Tuple of (filtered_attrs, allowed_groups) where allowed_groups is None for 'all'.
	"""
	all_attrs = get_all_attributes()
	show_all = attrs_filter.lower() == 'all'
	if show_all:
		return all_attrs, None
	allowed_groups = set(cat.strip().lower() for cat in attrs_filter.split(','))
	filtered = [attr for attr in all_attrs if attr.group in allowed_groups]
	return filtered, allowed_groups


# Command Implementations

def cmd_generate(args):
	"""Generate build manifest header file.

	CRITICAL: This function is called during the build process (make).
	It MUST NOT fail the build. Any exception is caught and a fallback
	manifest with minimal information is generated instead.

	Dynamic fields (UUID, timestamp) always use placeholders so the
	generated header is stable across builds when static fields are
	unchanged. Post-link patch step finalizes dynamic values.

	Content-based update: Only writes output file if content changed,
	preventing unnecessary recompilation (matches epivers.h pattern).

	Returns:
		0 on success (always returns 0 to not break builds)
	"""
	args.placeholder = True
	verbose = args.verbose

	try:
		if verbose:
			print_info("Starting build manifest generation")
			print_info(f"Output file: {args.output}")

		# Gather values for all attributes
		all_attrs = get_all_attributes()
		attr_values = {}

		# Rest of implementation continues with try block...
		# (except block added at the end of this function)

		if verbose:
			print_info("Gathering attribute values:")

		for attr in all_attrs:
			value = attr.gather(args)
			if value is not None:
				attr_values[attr.short_name] = (attr, value)
				if verbose:
					print_info(f"  {attr.name}: {attr.format_display(value)}")

		# Generate MINIMAL manifest
		if verbose:
			print_info("Building MINIMAL manifest profile:")

		minimal_tlvs = b''
		for attr in all_attrs:
			if attr.short_name in attr_values and attr.in_minimal_manifest():
				_, value = attr_values[attr.short_name]
				minimal_tlvs += attr.encode(value)
				if verbose:
					print_info(f"  Added: {attr.name}")

		# Generate FULL manifest (all attributes)
		if verbose:
			print_info("Building FULL manifest profile:")

		full_tlvs = b''
		for attr in all_attrs:
			if attr.short_name in attr_values:
				_, value = attr_values[attr.short_name]
				full_tlvs += attr.encode(value)
				if verbose:
					print_info(f"  Added: {attr.name}")

		# Build binary manifests with magic/header/CRC
		minimal_desc = build_manifest(minimal_tlvs, MANIFEST_TYPE_MINIMAL)
		full_desc = build_manifest(full_tlvs, MANIFEST_TYPE_FULL)

		if verbose:
			print_info(f"MINIMAL manifest size: {len(minimal_desc)} bytes (TLV only)")
			print_info(f"FULL manifest size: {len(full_desc)} bytes (TLV only)")

		# Format: [MAGIC][base64_payload] where payload is base64 of full binary manifest
		minimal_b64_payload = base64.b64encode(minimal_desc).decode('ascii')
		full_b64_payload = base64.b64encode(full_desc).decode('ascii')

		minimal_b64 = BUILD_MANIFEST_MAGIC_STR + minimal_b64_payload
		full_b64 = BUILD_MANIFEST_MAGIC_STR + full_b64_payload

		if verbose:
			print_info(f"MINIMAL manifest length: {len(minimal_b64)} chars")
			print_info(f"FULL manifest length: {len(full_b64)} chars")

		# Helper function to format manifest as rectangular block in C
		def format_manifest_lines(manifest_str, line_width=60):
			"""Format a manifest string into multiple C string literals for rectangular display."""
			return [f'"{manifest_str[i:i + line_width]}"' for i in range(0, len(manifest_str), line_width)]

		# Format manifests for C header (rectangular block)
		minimal_lines = format_manifest_lines(minimal_b64, line_width=60)
		full_lines = format_manifest_lines(full_b64, line_width=60)

		if verbose:
			print_info(f"MINIMAL formatted as {len(minimal_lines)} line(s)")
			print_info(f"FULL formatted as {len(full_lines)} line(s)")

		# Get UUID for define (special case - also in format_c_defines)
		uuid_value = attr_values.get('uuid', (None, '(unknown)'))[1]

		# Collect all pre-formatted C defines from attributes
		all_defines = []
		all_print_lines = []
		for attr in all_attrs:
			if attr.short_name in attr_values:
				_, value = attr_values[attr.short_name]
				defines = attr.format_c_defines(value)
				all_defines.extend(defines)
				print_line = attr.format_c_print_line(value)
				if print_line:
					all_print_lines.append(print_line)

		if verbose:
			print_info(f"Generating {len(all_defines)} pre-formatted C defines")
			print_info(f"Generating print function with {len(all_print_lines)} attributes")
			print_info(f"Writing C header file: {args.output}")

		# Build defines section
		defines_section = ""
		if all_defines:
			defines_section = """
/*
* Pre-formatted attribute values (for use in C code)
*
* USAGE: Attributes are only defined when available. Always check before use:
*
*   #if defined(BCM_BUILD_UUID)
*       printf("UUID: %s\\n", BCM_BUILD_UUID);
*   #endif
*
*   #if defined(BCM_BUILD_SVN_REVISION)
*       printf("SVN revision: %d\\n", BCM_BUILD_SVN_REVISION);
*   #endif
*/
"""
			for define_name, define_value in all_defines:
				defines_section += f"#define {define_name} {define_value}\n"

		# Build unified print function that uses bcm_bprintf_ex (prints to buf or console if NULL)
		buf_print_lines = [line.replace('printf(', 'bcm_bprintf_ex(buf, ') for line in all_print_lines]
		print_function = """
/* Print all build manifest attributes to buffer (or console if buf is NULL) */
static inline void
bcm_build_manifest_print_attributes(struct bcmstrbuf *buf)
{
	bcm_bprintf_ex(buf, "Build manifest:\\n");
"""
		for line in buf_print_lines:
			print_function += line + "\n"
		print_function += "}\n"

		# Build manifest defines with proper line continuation
		# Each line is indented with tab and ends with backslash-newline except the last
		minimal_define = ' \\\n'.join('\t' + line for line in minimal_lines)
		full_define = ' \\\n'.join('\t' + line for line in full_lines)

		# Write header file
		header_content = f"""/* Auto-generated Build Manifest - DO NOT EDIT */

#ifndef _bcm_build_manifest_gen_h_
#define _bcm_build_manifest_gen_h_
{defines_section}
/* Build Manifest (MINIMAL profile) */
#define BCM_BUILD_MANIFEST_MINIMAL \\
{minimal_define}

/* Build Manifest (FULL profile) */
#define BCM_BUILD_MANIFEST_FULL \\
{full_define}
{print_function}
#endif /* _bcm_build_manifest_gen_h_ */
"""

		# Content-based update: only write if changed (prevents recompilation)
		# This matches the epivers.h generation pattern
		try:
			with open(args.output, 'r', encoding='utf-8') as f:
				existing_content = f.read()
		except (OSError, IOError):
			existing_content = None

		if header_content != existing_content:
			with open(args.output, 'w', encoding='utf-8') as f:
				f.write(header_content)
			if verbose:
				print_info(f"Updated header file: {args.output}")
		else:
			if verbose:
				print_info(f"Header unchanged, preserving timestamp: {args.output}")

		# Write standalone text files for prepending to disassembly files
		output_dir = os.path.dirname(args.output)

		# MINIMAL text file
		minimal_txt = os.path.join(output_dir, 'bcm_build_manifest_minimal.txt')
		if verbose:
			print_info(f"Writing MINIMAL text file: {minimal_txt}")
		with open(minimal_txt, 'w') as f:
			f.write(f"# Build manifest (MINIMAL): {minimal_b64}\n")
			f.write("#\n")

		# FULL text file
		full_txt = os.path.join(output_dir, 'bcm_build_manifest_full.txt')
		if verbose:
			print_info(f"Writing FULL text file: {full_txt}")
		with open(full_txt, 'w') as f:
			f.write(f"# Build manifest (MINIMAL): {minimal_b64}\n")
			f.write(f"# Build manifest (FULL): {full_b64}\n")
			f.write("#\n")

		print_success("Generated build manifest")

		return 0

	except Exception as e:
		print_info("No build manifest was generated")
		if verbose:
			print_error(f"Build manifest generation failed: {e}")
		return 1


# Build Manifest Decoding

def decode_build_manifest(hex_string):
	"""
	Decode a build manifest from hex string.

	Binary format (without magic prefix):
	[VERSION:1][TYPE:1][LENGTH:2][TLV_PAYLOAD][CRC:2]

	Header byte 0: Version (1 = current)
	Header byte 1: Manifest type (0 = MINIMAL, 1 = FULL)
	Header bytes 2-3: TLV payload length (little-endian uint16)

	The "MANIFEST" magic is an ASCII text prefix (not in binary).

	Args:
		hex_string: Hex-encoded build manifest bytes or raw bytes

	Returns:
		Dict with decoded attributes and validation info, or None if invalid.
		Includes 'manifest_type' field (0=MINIMAL, 1=FULL).
	"""
	try:
		# Convert hex to bytes
		if isinstance(hex_string, str):
			binary_data = bytes.fromhex(hex_string)
		else:
			binary_data = hex_string

		# Validate minimum size (header + CRC = 4 + 2 = 6 bytes)
		if len(binary_data) < 6:
			return None

		# Extract header: [VER:1][TYPE:1][LEN:2]
		version = binary_data[0]
		manifest_type = binary_data[1]  # 0=MINIMAL, 1=FULL
		length = struct.unpack('<H', binary_data[2:4])[0]

		expected_size = 4 + length + 2  # header + payload + CRC
		if len(binary_data) < expected_size:
			return None

		# Extract payload and CRC
		payload = binary_data[4:4+length]
		stored_crc = struct.unpack('<H', binary_data[4+length:4+length+2])[0]

		# Verify CRC
		# CRC calculated over header + payload with CRC field as zeros
		data_for_crc = bytearray(binary_data[:4+length])  # Everything before CRC
		data_for_crc.extend(b'\x00\x00')  # CRC field as zeros (2 bytes)
		calculated_crc = zlib.crc32(bytes(data_for_crc)) & 0xFFFF  # 16-bit CRC
		crc_valid = (calculated_crc == stored_crc)

		# Decode TLVs
		attributes = {}
		all_attrs = get_all_attributes()
		attr_map = {attr.type_id: attr for attr in all_attrs}

		offset = 0
		while offset < len(payload):
			if offset + 2 > len(payload):
				break

			type_id = payload[offset]
			tlv_length = payload[offset + 1]

			if offset + 2 + tlv_length > len(payload):
				break

			value_bytes = payload[offset + 2:offset + 2 + tlv_length]

			# Decode using appropriate attribute class
			if type_id in attr_map:
				attr = attr_map[type_id]
				try:
					value = attr.decode(value_bytes)
					short_name = attr.short_name
					# Handle attributes that can appear multiple times
					if hasattr(attr, 'allow_multiple') and attr.allow_multiple:
						# Append to list if already exists
						if short_name in attributes:
							# Convert to list format if not already
							if not isinstance(attributes[short_name]['value'], list):
								attributes[short_name]['value'] = [attributes[short_name]['value']]
								attributes[short_name]['display'] = [attributes[short_name]['display']]
							attributes[short_name]['value'].append(value)
							attributes[short_name]['display'].append(attr.format_display(value))
						else:
							attributes[short_name] = {
								'name': attr.name,
								'value': [value],
								'display': [attr.format_display(value)]
							}
					else:
						attributes[short_name] = {
						'name': attr.name,
						'value': value,
						'display': attr.format_display(value)
					}
				except Exception as e:
					# Skip failed decodes
					pass

			offset += 2 + tlv_length

		# Derive timestamp from UUID if missing
		if 'uuid' in attributes and 'timestamp' not in attributes:
			try:
				uuid_val = uuid_module.UUID(attributes['uuid']['value'])
				ts = get_uuid_timestamp(uuid_val)
				ts_int = int(ts)
				# Find TimestampAttribute to format display
				ts_attr = next((a for a in all_attrs if isinstance(a, TimestampAttribute)), None)
				display_val = ts_attr.format_display(ts_int) if ts_attr else str(ts_int)

				attributes['timestamp'] = {
					'name': 'Build timestamp (derived)',
					'value': ts_int,
					'display': display_val
				}
			except:
				pass

		return {
			'version': version,
			'manifest_type': manifest_type,  # 0=MINIMAL, 1=FULL
			'length': length,  # TLV payload length
			'total_size': expected_size,  # Total manifest size in bytes
			'crc_valid': crc_valid,
			'crc_calculated': f"0x{calculated_crc:08X}",
			'crc_stored': f"0x{stored_crc:08X}",
			'attributes': attributes,
			**{key: info['value'] for key, info in attributes.items()}  # Flatten for easier access
		}

	except Exception as e:
		return None

# Build Manifest Extraction

# Known file extensions that commonly contain Build Manifests
# Uses tuple format to support compound extensions (matched from end of filename)
KNOWN_FILETYPES = (
	# Binary files
	'.ko', '.o', '.bin', '.exe', '.elf',
	# Disassembly files (contain embedded manifests)
	'.dis', '.dis.src',
	# Source and log files
	'.log', '.txt', '.h', '.c',
	# Btrace output files (all formats supported by btracec.py)
	'.jsonl', '.csv', '.fxt',
	# Map files (symbol maps)
	'.map',
)

# Note: EXCLUDE_DIRS is defined at module level (line ~46)


def is_known_filetype(filepath: str) -> bool:
	"""Check if file has a known extension (supports compound extensions)."""
	lower_path = filepath.lower()
	for ext in KNOWN_FILETYPES:
		if lower_path.endswith(ext):
			return True
	return False


def is_excluded_directory(filepath: str) -> bool:
	"""Check if file is in an excluded directory."""
	path_parts = filepath.replace('\\', '/').split('/')
	for part in path_parts[:-1]:  # Exclude filename
		# Skip '.' (current dir) and '..' (parent dir) - these are navigation, not hidden dirs
		if part in ('.', '..'):
			continue
		if part in EXCLUDE_DIRS or part.startswith('.'):
			return True
	return False


def should_scan_file(filepath, scan_all=False):
	"""Determine if a file should be scanned for Build Manifests.

	Returns:
		(should_scan, is_unknown_type, in_excluded_dir) tuple
	"""
	in_excluded_dir = is_excluded_directory(filepath)
	is_unknown_type = not is_known_filetype(filepath)

	if scan_all:
		return (True, is_unknown_type, in_excluded_dir)

	# Don't scan if in excluded directory (unless --all-files)
	if in_excluded_dir:
		return (False, is_unknown_type, in_excluded_dir)

	# Scan if it's a known filetype
	if not is_unknown_type:
		return (True, is_unknown_type, in_excluded_dir)

	return (False, is_unknown_type, in_excluded_dir)


def calculate_line_number(data, byte_offset):
	"""Convert byte offset to line number (1-indexed)."""
	line_count = 1
	for i in range(min(byte_offset, len(data))):
		if data[i:i+1] == b'\n':
			line_count += 1
	return line_count


def is_text_file(filepath, sample_size=8192):
	"""Check if file is likely text by sampling for non-printable characters.

	Reads the first sample_size bytes and checks for non-text bytes.
	A file is considered binary if it contains null bytes or a high ratio
	of non-printable characters.
	"""
	try:
		with open(filepath, 'rb') as f:
			sample = f.read(sample_size)
	except Exception:
		return False

	if not sample:
		return True  # Empty files are considered text

	# Null bytes are a strong indicator of binary
	if b'\x00' in sample:
		return False

	# Count non-printable characters (excluding common text control chars)
	text_bytes = set(range(0x20, 0x7F))  # Printable ASCII
	text_bytes.update([0x09, 0x0A, 0x0D])  # Tab, LF, CR
	non_text_count = sum(1 for b in sample if b not in text_bytes)

	# If more than 10% non-text, treat as binary
	return non_text_count < len(sample) * 0.10


def _extract_manifests_with_offsets(text_data: str) -> List[Tuple[int, str, str]]:
	"""
	Extract all manifests from text data, returning offsets for each.

	This is the core extraction function that handles all formats (single line,
	block formatted), all line endings (CR, LF, CRLF), and various prefixes.
	Used by both the API functions and the multiprocessing worker.

	Optimization: File encoding (binary vs text) is detected once on first MANIFEST,
	then cached for all subsequent manifests in the same file. Binary files never
	use block formatting, so we skip prefix detection after first manifest.

	Args:
		text_data: Text data to search (decoded from bytes with errors='ignore')

	Returns:
		List of (offset, b64_payload, full_manifest_string) tuples
	"""
	results = []
	seen_signatures = set()
	search_pos = 0
	is_binary_file = None  # Cache: None=unknown, True=binary, False=text

	while True:
		idx = text_data.find(BUILD_MANIFEST_MAGIC_STR, search_pos)
		if idx < 0:
			break

		# Binary vs text file detection (performed once on first MANIFEST):
		# - Text files: Use block-format detection (calculate column offset for prefix skipping)
		# - Binary files: No prefix handling (manifests are single-line, no continuation)
		#
		# Once we know the file type, we cache it and skip detection for subsequent manifests.
		# Binary files never have block-formatted manifests, so no need to check again.

		if is_binary_file is None:
			# First MANIFEST - detect file type
			# Search backwards up to 200 chars for line ending
			lf_pos = text_data.rfind('\n', max(0, idx - 200), idx)
			cr_pos = text_data.rfind('\r', max(0, idx - 200), idx)
			line_start = max(lf_pos, cr_pos)

			# Check for binary indicators
			if line_start >= 0:
				# Found line ending before MANIFEST
				context = text_data[line_start + 1:idx]

				# Binary file indicators:
				# 1. Null bytes (text files never have these)
				# 2. Another MANIFEST in context (binary files can have adjacent manifests)
				if '\x00' in context or BUILD_MANIFEST_MAGIC_STR in context:
					is_binary_file = True
				else:
					is_binary_file = False
			else:
				# No line ending found within 200 chars
				# Check if file starts with binary data
				context = text_data[0:idx]
				if '\x00' in context:
					is_binary_file = True
				else:
					is_binary_file = False  # Text file - MANIFEST on first line

		# Determine line start based on cached file type
		if is_binary_file:
			# Binary file - always extract from MANIFEST position (no prefix)
			actual_line_start = idx
		else:
			# Text file - find line start for this specific MANIFEST
			lf_pos = text_data.rfind('\n', max(0, idx - 200), idx)
			cr_pos = text_data.rfind('\r', max(0, idx - 200), idx)
			line_start = max(lf_pos, cr_pos)
			actual_line_start = line_start + 1 if line_start >= 0 else 0

		# Build the slice for extract_manifest
		if actual_line_start < idx:
			# Text file with prefix - replace any other MANIFEST in prefix with spaces
			# to prevent extract_manifest from finding the wrong one
			prefix = text_data[actual_line_start:idx].replace(BUILD_MANIFEST_MAGIC_STR, ' ' * 8)
			slice_for_extract = prefix + text_data[idx:]
		else:
			# Binary file or MANIFEST at start - no prefix
			slice_for_extract = text_data[idx:]

		# Extract manifest
		b64_chars = extract_manifest(slice_for_extract)

		if len(b64_chars) >= 20:
			# Deduplicate using first 32 chars as signature
			signature = b64_chars[:32]
			if signature not in seen_signatures:
				seen_signatures.add(signature)
				full_str = BUILD_MANIFEST_MAGIC_STR + b64_chars
				results.append((idx, b64_chars, full_str))

		search_pos = idx + BUILD_MANIFEST_MAGIC_LEN

	return results


def _read_file_as_text(filepath: str, debug: bool = False) -> Optional[str]:
	"""
	Read file content as text, using mmap for large files.

	Args:
		filepath: Path to file to read
		debug: Enable debug output

	Returns:
		File content as text string, or None on error
	"""
	try:
		file_size = os.path.getsize(filepath)
		if file_size == 0:
			return ''

		# Use mmap for files larger than 64KB
		if file_size > 65536:
			try:
				with open(filepath, 'rb') as f:
					with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as mm:
						return mm[:].decode('utf-8', errors='ignore')
			except (ValueError, OSError):
				pass  # Fall through to regular read

		# Regular file read for small files or mmap fallback
		with open(filepath, 'rb') as f:
			return f.read().decode('utf-8', errors='ignore')
	except Exception as e:
		if debug:
			print_error(f"Failed to read {filepath}: {e}")
		return None


def _extract_from_file_worker(filepath, args, debug=False):
	"""Worker function for multiprocessing - extracts all manifests from a single file."""
	results = []
	scan_all = getattr(args, 'all_files', False)
	should_scan, is_unknown_type, in_excluded_dir = should_scan_file(filepath, scan_all)

	if not should_scan:
		if debug:
			reason = "unknown filetype" if is_unknown_type else "excluded directory"
			print_debug(f"Skipping {filepath} ({reason})")
		return []

	# Read file content using unified function
	text_data = _read_file_as_text(filepath, debug=debug)
	if text_data is None or not text_data:
		return []

	# Extract manifests using unified extraction
	matches = _extract_manifests_with_offsets(text_data)
	if not matches:
		return []

	is_text = is_text_file(filepath)

	# For line number calculation in text files, convert to bytes
	file_data = text_data.encode('utf-8', errors='ignore') if is_text else None

	# Process each match
	for idx, b64_chars, full_str in matches:
		try:
			full_binary = base64.b64decode(b64_chars)
			decoded_data = decode_build_manifest(full_binary.hex())
			if decoded_data and decoded_data.get('crc_valid', False):
				# Calculate exact base64 length from binary manifest size
				manifest_size = decoded_data.get('total_size', len(full_binary))
				exact_b64_len = ((manifest_size + 2) // 3) * 4
				decoded_data['raw_base64'] = BUILD_MANIFEST_MAGIC_STR + b64_chars[:exact_b64_len]
				# Calculate line number for text files
				if is_text and file_data:
					offset_str = f"line {calculate_line_number(file_data, idx)}"
				else:
					offset_str = f"0x{idx:X}"
				manifest = {
					'file': filepath,
					'offset': offset_str,
					'data': decoded_data,
					'unknown_filetype': is_unknown_type,
					'excluded_dir': in_excluded_dir,
				}
				results.append(manifest)
		except Exception as e:
			if debug:
				print_debug(f"Base64 format decode error at {filepath}:0x{idx:X}: {e}")

	# Calculate file MD5 if requested and not already present
	if args.file_hash and results and 'file_md5' not in results[0]['data']:
		try:
			file_md5 = calculate_file_md5_excluding_manifest(filepath, debug=debug)
			for r in results:
				r['data']['file_md5'] = file_md5.hex()
		except Exception as e:
			if debug:
				print_error(f"Failed to calculate MD5 for {filepath}: {e}")

	return results


def _parse_max_age(age_str: str) -> Optional[int]:
	"""
	Parse max age string to seconds.

	Supports: Xm (minutes), Xh (hours), Xd (days), Xw (weeks)
	Returns None if parsing fails.
	"""
	if not age_str:
		return None

	age_str = age_str.strip().lower()
	match = re.match(r'^(\d+)\s*([mhdw])$', age_str)
	if not match:
		return None

	value = int(match.group(1))
	unit = match.group(2)

	multipliers = {
		'm': 60,           # minutes
		'h': 3600,         # hours
		'd': 86400,        # days
		'w': 604800,       # weeks
	}

	return value * multipliers.get(unit, 0)


def _apply_manifest_filters(results: List[Dict], args) -> List[Dict]:
	"""Apply filtering options to manifest results."""
	filtered = results

	# Filter by UUID (partial match)
	if getattr(args, 'filter_uuid', None):
		filter_uuid = args.filter_uuid.lower()
		filtered = [r for r in filtered if filter_uuid in str(r['data'].get('uuid', '')).lower()]

	# Filter by SVN revision (exact match)
	if getattr(args, 'filter_svn', None):
		filtered = [r for r in filtered if r['data'].get('svn_revision') == args.filter_svn]

	# Filter by build user (partial match)
	if getattr(args, 'filter_user', None):
		filter_user = args.filter_user.lower()
		filtered = [r for r in filtered if filter_user in str(r['data'].get('build_user', '')).lower()]

	# Filter by build machine (partial match)
	if getattr(args, 'filter_machine', None):
		filter_machine = args.filter_machine.lower()
		filtered = [r for r in filtered if filter_machine in str(r['data'].get('build_machine', '')).lower()]

	# Filter by max age
	if getattr(args, 'max_age', None):
		max_age_seconds = _parse_max_age(args.max_age)
		if max_age_seconds:
			now = time.time()
			min_timestamp = now - max_age_seconds
			filtered = [r for r in filtered if r['data'].get('timestamp', 0) >= min_timestamp]

	return filtered


def _enrich_minimal_manifests(results: List[Dict]) -> List[Dict]:
	"""Enrich MINIMAL manifests with attributes from matching FULL manifests."""
	# Get attributes that are FULL-only (profile == Profile.FULL)
	all_attrs = get_all_attributes()
	enrichable_names = [attr.short_name for attr in all_attrs if attr.profile == Profile.FULL]

	# Build UUID→FULL manifest mapping
	full_by_uuid = {}
	for r in results:
		data = r['data']
		uuid_val = data.get('uuid')
		if uuid_val and any(name in data for name in enrichable_names):
			full_by_uuid[uuid_val] = data

	# Enrich MINIMAL manifests
	for r in results:
		data = r['data']
		uuid_val = data.get('uuid')
		if uuid_val and uuid_val in full_by_uuid:
			full_data = full_by_uuid[uuid_val]
			if data is full_data:
				continue
			for name in enrichable_names:
				if name not in data and name in full_data:
					data[name] = full_data[name]
					data['_enriched'] = True

	return results


def cmd_verify(args):
	"""Verify and decode a manifest hex string or base64 string.

	Useful for debugging and testing manifest encoding/decoding.

	Returns:
		0 on successful verification
		1 on verification failure
	"""
	hex_string = args.hex_string

	# Try to decode as base64 first
	if hex_string.startswith(BUILD_MANIFEST_MAGIC_STR):
		try:
			b64_data = hex_string[BUILD_MANIFEST_MAGIC_LEN:]
			binary_data = base64.b64decode(b64_data)
			hex_string = binary_data.hex()
			print_info(f"Detected MANIFEST prefix, decoded {len(binary_data)} bytes")
		except Exception:
			print_error("Failed to decode manifest format")
			return 1

	# Decode and verify
	result = decode_build_manifest(hex_string)

	if result is None:
		print_error("Failed to decode manifest")
		return 1

	# Display results
	print("\nManifest verification:")
	print(f"  Version:    {result.get('version', 'unknown')}")
	print(f"  Length:     {result.get('length', 'unknown')} bytes (TLV payload)")
	print(f"  Total size: {result.get('total_size', 'unknown')} bytes")
	print(f"  CRC valid:  {'Yes' if result.get('crc_valid') else 'No'}")

	if result.get('attributes'):
		print("\nAttributes:")
		all_attrs = get_all_attributes()
		attr_map = {attr.short_name: attr for attr in all_attrs}

		for short_name, info in result['attributes'].items():
			attr = attr_map.get(short_name)
			if attr:
				display_val = info.get('display', info.get('value'))
				print(f"  {attr.name}: {display_val}")
			else:
				print(f"  {short_name}: {info.get('value')}")

	if not result.get('crc_valid'):
		print_warning("\nCRC verification failed!")
		print(f"  Stored CRC:     {result.get('crc_stored')}")
		print(f"  Calculated CRC: {result.get('crc_calculated')}")
		return 1

	print_success("\nManifest verified successfully")
	return 0


def cmd_extract(args):
	"""Extract build manifests from files"""
	all_results = []

	# Determine files to scan
	files_to_scan = []
	if not args.files:
		args.files = ['.']

	for path in args.files:
		if os.path.isfile(path):
			files_to_scan.append(path)
		elif os.path.isdir(path):
			if args.recursive:
				for root, dirs, files in os.walk(path):
					dirs[:] = [d for d in dirs if d not in EXCLUDE_DIRS and not d.startswith('.')]
					for fname in files:
						full_path = os.path.join(root, fname)
						if os.path.isfile(full_path):
							files_to_scan.append(full_path)
			else:
				files_to_scan.extend([os.path.join(path, f) for f in os.listdir(path)
									if os.path.isfile(os.path.join(path, f)) and
									f not in EXCLUDE_DIRS and not f.startswith('.')])
		else:
			# Try glob expansion
			matches = glob.glob(path)
			if matches:
				for match in matches:
					if os.path.isfile(match):
						files_to_scan.append(match)
					elif os.path.isdir(match) and args.recursive:
						for root, dirs, files in os.walk(match):
							dirs[:] = [d for d in dirs if d not in EXCLUDE_DIRS and not d.startswith('.')]
							for fname in files:
								full_path = os.path.join(root, fname)
								if os.path.isfile(full_path):
									files_to_scan.append(full_path)
			else:
				print_warning(f"No matches found for pattern: {path}", file=sys.stderr)

	if not files_to_scan:
		print("No files to scan")
		return 1

	# Determine whether to use multiprocessing
	# Benchmarking shows multiprocessing overhead (~300ms) is only worthwhile for large file sets
	# Threshold: 5000 files based on performance testing
	use_parallel = getattr(args, 'parallel', False)
	parallel_threshold = 5000
	file_count = len(files_to_scan)

	if args.debug:
		print_debug(f"Files to scan: {file_count}")

	start_time = time.perf_counter()

	if use_parallel or file_count > parallel_threshold:
		if args.debug:
			print_debug(f"Using multiprocessing ({multiprocessing.cpu_count()} workers)")
		with multiprocessing.Pool(processes=multiprocessing.cpu_count()) as pool:
			results_list = pool.starmap(_extract_from_file_worker, [(f, args, args.debug) for f in files_to_scan])
	else:
		if args.debug:
			print_debug("Using single-threaded search")
		results_list = [_extract_from_file_worker(f, args, args.debug) for f in files_to_scan]

	elapsed = time.perf_counter() - start_time
	if args.debug:
		print_debug(f"Search completed in {elapsed:.2f}s ({file_count} files, {file_count/elapsed:.0f} files/sec)")

	# Flatten results from all processes/files
	for results_from_file in results_list:
		all_results.extend(results_from_file)

	if not all_results:
		print(f"No build manifests found (searched {file_count} files in {elapsed:.2f}s)", file=sys.stderr)
		return 1

	# Apply filtering if specified
	all_results = _apply_manifest_filters(all_results, args)

	if not all_results:
		print(f"No manifests match filter criteria (searched {file_count} files in {elapsed:.2f}s)", file=sys.stderr)
		return 1

	# Enrich MINIMAL manifests with FULL manifest data (if enabled)
	if getattr(args, 'enrich', True):
		all_results = _enrich_minimal_manifests(all_results)

	# Store timing info for summary (printed at end of output)
	search_stats = {
		'manifest_count': len(all_results),
		'file_count': file_count,
		'elapsed': elapsed,
	}

	# Consolidate and format results
	if args.format == 'json':
		import json
		# Apply attribute group filtering
		attrs_filter = getattr(args, 'attrs', 'minimal')
		filtered_attrs, allowed_groups = filter_attributes_by_group(attrs_filter)
		allowed_short_names = {attr.short_name for attr in filtered_attrs}

		json_results = []
		for r in all_results:
			# Filter data keys to only include allowed attributes
			filtered_data = {}
			for key, value in r['data'].items():
				# Always include metadata keys (starting with _) and raw_base64
				if key.startswith('_') or key == 'raw_base64' or key == 'crc_valid':
					filtered_data[key] = value
				elif allowed_groups is None or key in allowed_short_names:
					# Ensure UUID is a string for JSON
					if key == 'uuid':
						filtered_data[key] = str(value)
					else:
						filtered_data[key] = value
			# When groups are explicitly requested, add null for missing attribute values
			if allowed_groups is not None:
				for attr in filtered_attrs:
					if attr.short_name not in filtered_data:
						filtered_data[attr.short_name] = None  # JSON null for missing values
			json_results.append({
				'file': r['file'],
				'offset': r['offset'],
				'unknown_filetype': r.get('unknown_filetype', False),
				'excluded_dir': r.get('excluded_dir', False),
				'data': filtered_data,
			})
		# Include search stats and filter info in JSON output for automation tools
		output = {
			'manifests': json_results,
			'stats': search_stats,
			'filter': attrs_filter if allowed_groups is not None else 'all',
		}
		# Add note about available groups if not showing all
		if allowed_groups is not None:
			available_groups = sorted(get_available_groups())
			output['note'] = f"Use --attrs <group>[,<group>...] to select attributes. Groups: {', '.join(available_groups)}, all"
		print(json.dumps(output, indent=2))
	elif args.format == 'raw':
		# For single file specified on command line, output just the manifest(s)
			# For multiple files, include filename for each manifest
		single_file_mode = len(args.files) == 1 and os.path.isfile(args.files[0])
		for r in all_results:
			if 'raw_base64' in r['data']:
				if single_file_mode:
					print(r['data']['raw_base64'])
				else:
					print(f"{r['file']}: {r['data']['raw_base64']}")
			else:
				print(f"# {r['file']}:{r['offset']}")
	elif args.format == 'report':
		# Human-readable report format with global alignment and UUID-based attribute filling
		RECONSTRUCTED_COLOR = "\033[2;37m"  # Dim gray for reconstructed attributes
		RESET = "\033[0m"

		# Apply attribute group filtering (same as table format)
		attrs_filter = getattr(args, 'attrs', 'minimal')
		filtered_attrs, allowed_groups = filter_attributes_by_group(attrs_filter)

		# Assign UUID indices for correlation (1-based for humans)
		uuid_to_index = {}
		next_uuid_idx = 1
		for r in all_results:
			uuid_val = r['data'].get('uuid')
			if uuid_val and uuid_val not in uuid_to_index:
				uuid_to_index[uuid_val] = next_uuid_idx
				next_uuid_idx += 1

		def build_report_rows(data, r, attrs, uuid_indices, show_offset=False, show_unknown=False):
			"""Build list of (label, value, is_enriched) tuples for a manifest."""
			rows = []
			if show_offset:
				rows.append(("Offset", r['offset'], False))

			is_enriched = data.get('_enriched', False)
			for attr in attrs:
				value = data.get(attr.short_name)
				if value is not None:
					attr_rows = attr.format_display_rows(value, data)
					for label, formatted_value in attr_rows:
						if attr.short_name == 'uuid' and value in uuid_indices:
							formatted_value = f"{formatted_value} ({uuid_indices[value]})"
						rows.append((label, formatted_value, is_enriched))
				elif show_unknown and attr.display_name:
					rows.append((attr.display_name, "(unknown)", False))

			if r.get('unknown_filetype') or r.get('excluded_dir'):
				flags = []
				if r.get('unknown_filetype'):
					flags.append("unknown filetype")
				if r.get('excluded_dir'):
					flags.append("excluded directory")
				rows.append(("Search Flags", ", ".join(flags), False))
			return rows

		enriched_any = any(r['data'].get('_enriched') for r in all_results)

		all_attrs = filtered_attrs

		# Sort results based on sort option
		sort_by = getattr(args, 'sort', 'file')
		sort_desc = getattr(args, 'desc', False)

		def get_sort_key(r):
			if sort_by == 'uuid':
				return (str(r['data'].get('uuid', '')), r.get('file', ''))
			elif sort_by == 'time':
				return (r['data'].get('timestamp', 0) or 0, r.get('file', ''))
			elif sort_by == 'svn':
				svn_rev = r['data'].get('svn_revision', 0) or 0
				dirty = 1 if r['data'].get('dirty') else 0
				return (svn_rev, dirty, r.get('file', ''))
			else:  # 'file' - default
				filepath = r.get('file', '')
				dirname = os.path.dirname(filepath)
				basename = os.path.basename(filepath)
				return (dirname, basename, r.get('offset', ''))

		sorted_all_results = sorted(all_results, key=get_sort_key, reverse=sort_desc)

		global_max_width = 0
		all_manifest_rows = []
		# When groups are explicitly filtered (not 'all'), show '(unknown)' for missing values
		show_unknown_values = allowed_groups is not None
		for r in sorted_all_results:
			rows = build_report_rows(r['data'], r, all_attrs, uuid_to_index, show_offset=args.debug, show_unknown=show_unknown_values)
			all_manifest_rows.append((r, rows))
			for label, _, _ in rows:
				if len(label) > global_max_width:
					global_max_width = len(label)

		for i, (r, rows) in enumerate(all_manifest_rows):
			if i > 0:
				print()
			print(r['file'])
			has_enriched = False
			for label, value, is_enriched in rows:
				if is_enriched:
					print(f"\t{RECONSTRUCTED_COLOR}{label:{global_max_width}}  {value}{RESET}")
					has_enriched = True
				else:
					print(f"\t{label:{global_max_width}}  {value}")
			if has_enriched:
				print(f"\t{RECONSTRUCTED_COLOR}(attributes in gray enriched from FULL manifest){RESET}")

		if enriched_any:
			print(f"\n{RECONSTRUCTED_COLOR}Note: Some MINIMAL manifests were enriched with attributes from matching FULL manifests.{RESET}")

		# Print note about filtered attributes if not showing all
		if allowed_groups is not None:
			available = get_available_groups()
			other_groups = sorted([g for g in available if g != 'minimal'])
			groups_list = ', '.join(['minimal'] + other_groups + ['all'])
			print(f"{DIM_WHITE}Not all attributes are displayed. Use --attrs <group>[,<group>...] to select. Groups: {groups_list}{RESET}")

		print(f"\nFound {search_stats['manifest_count']} build manifest(s) in {search_stats['elapsed']:.2f}s")

	else:  # 'table' format
		# Prepare data for table printing by extracting relevant attributes
		formatted_results = []
		all_attrs = get_all_attributes()
		attr_map_short_name = {attr.short_name: attr for attr in all_attrs}

		for entry in all_results:
			item_data = {
				'file': entry['file'],
				'offset': entry['offset'],
				'unknown_filetype': entry.get('unknown_filetype', False),
				'excluded_dir': entry.get('excluded_dir', False),
			}
			# Flatten nested 'data' attributes into top-level for table display
			for short_name, value in entry['data'].items():
				if short_name in attr_map_short_name:
					attr_instance = attr_map_short_name[short_name]
					item_data[short_name] = attr_instance.format_display(value)
				else:
					item_data[short_name] = value

			# Add timestamp string for display
			if 'timestamp' in entry['data']:
				ts_val = entry['data']['timestamp']
				dt_object = datetime.fromtimestamp(ts_val)
				item_data['timestamp_str'] = dt_object.strftime('%Y-%m-%d %H:%M:%S')
				item_data['timestamp_epoch'] = ts_val  # Keep epoch for sorting/diffing
			formatted_results.append(item_data)

		if formatted_results:
			print_extraction_table(formatted_results, search_stats, args.debug, getattr(args, 'minimal', False), getattr(args, 'full_paths', False), getattr(args, 'attrs', 'minimal'), getattr(args, 'sort', 'file'), getattr(args, 'desc', False))
		else:
			print("No build manifests found after formatting.")

	return 0

def cmd_verify(args):
	"""Verify and decode build manifest from hex string"""
	hex_string = args.hex_string.strip()

	# Allow base64 input as well
	if not all(c in '0123456789abcdefABCDEF' for c in hex_string):
		# Try base64 decode
		try:
			import base64
			binary = base64.b64decode(hex_string)
			hex_string = binary.hex()
			print_info("Decoded manifest string to hex")
		except:
			print_error("Invalid input - not hex or valid manifest string")
			return 1

	print_info(f"Verifying manifest: {hex_string[:32]}...")

	decoded = decode_build_manifest(hex_string)
	if not decoded:
		print_error("Failed to decode build manifest")
		print_warning("Check that input is valid hex or manifest string")
		return 1

	# Display verification results
	print(f"\n{GREEN}✓ Valid build manifest{RESET}")
	print(f"\n{YELLOW}CRC Verification:{RESET}")
	print(f"  Calculated: {decoded['crc_calculated']}")
	print(f"  Stored:     {decoded['crc_stored']}")
	status_msg = f"{GREEN}✓ VALID{RESET}" if decoded['crc_valid'] else f"{RED}✗ INVALID{RESET}"
	print(f"  Status:     {status_msg}")

	print(f"\n{YELLOW}Manifest Info:{RESET}")
	print(f"  Version:     {decoded['version']}")
	print(f"  Payload:     {decoded['length']} bytes")
	print(f"  Total size:  {decoded['total_size']} bytes")

	if decoded['attributes']:
		print(f"\n{YELLOW}Attributes ({len(decoded['attributes'])} total):{RESET}")
		for short_name, attr_info in decoded['attributes'].items():
			print(f"  {attr_info['name']:30s} : {attr_info['display']}")
	else:
		print_info("\nNo attributes found (MINIMAL profile)")

	return 0 if decoded['crc_valid'] else 1

# Output Formatting

def format_elapsed_time(seconds: float) -> str:
	"""Format elapsed time in human-readable format"""
	if seconds < 0:
		return f"in {format_elapsed_time(-seconds)}"

	intervals = [
		(86400, 'day', 'days'),
		(3600, 'hour', 'hours'),
		(60, 'minute', 'minutes'),
		(1, 'second', 'seconds')
	]

	for interval_seconds, singular, plural in intervals:
		if seconds >= interval_seconds:
			count = int(seconds / interval_seconds)
			unit = singular if count == 1 else plural
			return f"{count} {unit} ago"

	return "0 seconds ago"

def print_extraction_table(all_results: List[Dict[str, Any]], search_stats: Dict[str, Any], debug: bool = False, minimal_only: bool = False, full_paths: bool = False, attrs_filter: str = 'minimal', sort_by: str = 'file', sort_desc: bool = False):
	"""Print extraction results in table format with dynamic attribute columns.

	Auto-detects which attributes are present and displays only non-empty columns.
	If minimal_only is True, only shows MINIMAL profile attributes (uuid, timestamp, svn_revision, dirty).
	If full_paths is False (default), groups results by directory and shows only filename in table.
	attrs_filter: Comma-separated list of groups (minimal, build, epi, ucode, hw, file, custom, all).
	sort_by: Sort order - 'file' (default), 'uuid', 'time', or 'svn'.
	sort_desc: Sort in descending order if True.
	"""
	if not all_results:
		print("No build manifests found")
		return

	from collections import Counter

	# Deduplicate manifests: if same file has multiple manifests with same UUID,
	# keep only the one with most attributes (FULL over MINIMAL)
	# Skip deduplication in debug mode to show all manifests
	if not debug:
		file_uuid_seen = {}  # Key: (file, uuid) -> manifest with most attributes
		for r in all_results:
			file_path = r.get('file', '')
			uuid = r.get('uuid', '')
			key = (file_path, uuid)
			# Count non-None attribute values (excluding metadata keys starting with _)
			attr_count = sum(1 for k, v in r.items() if not k.startswith('_') and v is not None and k not in ('file', 'offset', 'unknown_filetype', 'excluded_dir'))
			if key not in file_uuid_seen:
				file_uuid_seen[key] = (r, attr_count)
			else:
				existing_r, existing_count = file_uuid_seen[key]
				if attr_count > existing_count:
					file_uuid_seen[key] = (r, attr_count)
		# Build deduplicated list
		all_results = [r for r, count in file_uuid_seen.values()]

	# Analyze results to determine which attributes are present
	# The input `all_results` is already flattened from _extract_from_file_worker

	all_attrs = get_all_attributes()

	# Build lookup maps using OOD approach: each attribute knows its table column settings
	# Map: table_short_name -> attribute (using get_table_short_name())
	# Map: original_short_name -> attribute
	attr_by_table_short_name = {}
	attr_by_short_name = {}
	for attr in all_attrs:
		attr_by_short_name[attr.short_name] = attr
		attr_by_table_short_name[attr.get_table_short_name()] = attr

	available_short_names = set()
	for r in all_results:
		available_short_names.update(r.keys())

	# Check if any results have filtering flags (from --all-files mode)
	has_unknown_filetypes = any(r.get('unknown_filetype') for r in all_results)
	has_excluded_dirs = any(r.get('excluded_dir') for r in all_results)

	# Parse group filter (lowercase)
	show_all_attrs = attrs_filter.lower() == 'all'
	# explicitly_filtered: True when user specified ANY filter (including 'all')
	# This is used to decide whether to show columns with no values
	explicitly_filtered = attrs_filter.lower() != 'minimal'  # Default is 'minimal'
	if show_all_attrs:
		allowed_groups = None  # Show all
	else:
		allowed_groups = set(cat.strip().lower() for cat in attrs_filter.split(','))

	# Display order is derived from attribute definition order in get_all_attributes()
	# Build priority list dynamically - each attribute knows its table short name
	display_order_priority = []
	for attr in all_attrs:
		# If minimal_only, skip attributes not in MINIMAL manifest
		if minimal_only and not attr.in_minimal_manifest():
			continue
		# Filter by group if not showing all
		if allowed_groups is not None and attr.group not in allowed_groups:
			continue
		# Use OOD: each attribute knows its table short name
		display_order_priority.append(attr.get_table_short_name())

	displayed_columns = []
	displayed_columns.append(('file', 'File'))
	if debug:
		displayed_columns.append(('offset', 'Offset'))

	if has_unknown_filetypes or has_excluded_dirs:
		displayed_columns.append(('_flags', 'Flags'))

	# Add UUID column FIRST - always show for manifest correlation
	uuid_attr = attr_by_short_name.get('uuid')
	if uuid_attr:
		displayed_columns.append((uuid_attr.get_table_short_name(), uuid_attr.get_table_display_name()))

	# Add attributes in definition order based on group filter
	# When a group is explicitly requested, show ALL attributes in that group (even if values are unknown)
	# Use OOD: get display name from attribute's get_table_display_name()
	for table_short_name in display_order_priority:
		# Skip UUID - already added above
		if table_short_name == 'uuid':
			continue
		# Always show column if user explicitly filtered (including 'all')
		# Only hide column if it has no values AND user is using default filtering
		has_value = table_short_name in available_short_names and any(r.get(table_short_name) for r in all_results)
		if has_value or explicitly_filtered:
			attr = attr_by_table_short_name.get(table_short_name)
			if attr:
				display_name = attr.get_table_display_name()
			else:
				display_name = table_short_name.replace('_', ' ').title()
			displayed_columns.append((table_short_name, display_name))

	# Find reference values (most common value for each field for diff highlighting)
	refs = {}
	for short_name, _ in displayed_columns[2:]:  # Exclude 'File', 'Offset'
		if short_name == '_flags':
			continue
		values = [r.get(short_name) for r in all_results if r.get(short_name) not in [None, '', '(unknown)']]
		if values:
			refs[short_name] = Counter(values).most_common(1)[0][0]

	# Sort results based on sort_by option
	# When sorting by non-file attributes, force full_paths mode and disable directory grouping
	if sort_by != 'file':
		full_paths = True  # Override to show full paths when not sorting by file

	def get_sort_key(r):
		if sort_by == 'uuid':
			return (str(r.get('uuid', '')), r.get('file', ''))
		elif sort_by == 'time':
			# Use timestamp_epoch for sorting (numeric)
			return (r.get('timestamp_epoch', 0) or 0, r.get('file', ''))
		elif sort_by == 'svn':
			# Sort by SVN revision, then by dirty flag (dirty after clean)
			svn_rev = r.get('svn_revision', 0) or 0
			dirty = 1 if r.get('dirty') else 0
			return (svn_rev, dirty, r.get('file', ''))
		else:  # 'file' - default
			filepath = r.get('file', '')
			dirname = os.path.dirname(filepath)
			basename = os.path.basename(filepath)
			return (dirname, basename, r.get('offset', ''))

	sorted_results = sorted(all_results, key=get_sort_key, reverse=sort_desc)

	# Preprocess results to add _dirname and _basename for grouping
	for r in sorted_results:
		filepath = r.get('file', '')
		r['_dirname'] = os.path.dirname(filepath)
		r['_basename'] = os.path.basename(filepath)

	# Calculate column widths dynamically, considering ANSI codes for coloring
	col_widths = [len(header_label) for _, header_label in displayed_columns]

	# Assign a global UUID index for consistent coloring and easier human correlation
	# Index starts at 1 (human-friendly)
	uuid_to_index = {}
	next_uuid_index = 1

	# Helper to get flags display value
	def get_flags_display(r):
		flags = []
		if r.get('unknown_filetype'):
			flags.append('U')  # Unknown filetype
		if r.get('excluded_dir'):
			flags.append('X')  # Excluded directory
		return ','.join(flags) if flags else ''

	# First pass: assign UUID indices
	for r in sorted_results:
		uuid_val = r.get('uuid')
		if uuid_val and uuid_val not in uuid_to_index:
			uuid_to_index[uuid_val] = next_uuid_index
			next_uuid_index += 1

	# Second pass: calculate column widths
	for r in sorted_results:
		for i, (short_name, _) in enumerate(displayed_columns):
			if short_name == '_flags':
				value_to_display = get_flags_display(r)
			elif short_name == 'file':
				value_to_display = r.get('file', '(unknown)') if full_paths else r.get('_basename', '(unknown)')
			elif short_name == 'offset':
				value_to_display = str(r.get(short_name, '(unknown)'))
			elif short_name == 'uuid' and r.get('uuid'):
				# UUID includes index suffix for width calculation
				uuid_val = r['uuid']
				idx = uuid_to_index[uuid_val]
				attr = attr_by_table_short_name.get(short_name)
				base_val = attr.format_table_cell(uuid_val, r) if attr else str(uuid_val)
				value_to_display = f"{base_val} ({idx})"
			else:
				attr = attr_by_table_short_name.get(short_name)
				if attr:
					value_to_display = attr.format_table_cell(r.get(short_name), r)
				else:
					value_to_display = str(r.get(short_name, '(unknown)'))

			raw_value_len = len(strip_ansi_codes(value_to_display))
			col_widths[i] = max(col_widths[i], raw_value_len)

	# Print header row
	print()
	header_line = ' | '.join(f'{header_label:<{col_widths[i]}}' for i, (_, header_label) in enumerate(displayed_columns))
	print(header_line)
	print('-' * len(header_line))

	current_dir = None
	current_file = None
	for r in sorted_results:
		# Print directory header when directory changes (only when not using full_paths)
		if not full_paths and r.get('_dirname') != current_dir:
			current_dir = r.get('_dirname')
			if current_dir:
				print(f"\n{DIM_WHITE}{current_dir}/{RESET}")

		row_values = []
		for i, (short_name, _) in enumerate(displayed_columns):
			if short_name == '_flags':
				value_to_display = get_flags_display(r)
				row_values.append(value_to_display)
				continue

			if short_name == 'file':
				if full_paths:
					value_to_display = str(r.get('file', '(unknown)'))
				else:
					value_to_display = str(r.get('_basename', '(unknown)'))

				if value_to_display == current_file:
					row_values.append('')  # Only print filename once per group
				else:
					row_values.append(value_to_display)
					current_file = value_to_display
				continue

			if short_name == 'offset':
				row_values.append(str(r.get(short_name, '(unknown)')))
				continue

			# Use OOD: get formatted value from attribute's format_table_cell()
			attr = attr_by_table_short_name.get(short_name)
			if attr:
				value_to_display = attr.format_table_cell(r.get(short_name), r)
			else:
				value_to_display = str(r.get(short_name, '(unknown)'))

			is_enriched = r.get('_enriched', False)
			if short_name == 'uuid' and r.get('uuid'):
				idx = uuid_to_index[r['uuid']]
				color = COLOR_PALETTE[(idx - 1) % len(COLOR_PALETTE)]
				row_values.append(f"{color}{value_to_display} ({idx}){RESET}")
			elif is_enriched:
				row_values.append(f"{DIM_WHITE}{value_to_display}{RESET}")
			else:
				row_values.append(value_to_display)

		# Print the row, adjusting for ANSI escape code lengths
		formatted_cols = []
		for i, col_val in enumerate(row_values):
			# Calculate true display length (excluding ANSI codes)
			display_len = len(strip_ansi_codes(col_val))

			# Apply padding accounting for color codes (check all color constants)
			has_color = RESET in col_val or any(code in col_val for code in COLOR_PALETTE + [RED, YELLOW, GREEN, DIM_WHITE, GRAY])
			if has_color:
				formatted_cols.append(col_val.ljust(col_widths[i] + len(col_val) - display_len))
			else:
				formatted_cols.append(col_val.ljust(col_widths[i]))

		print(' | '.join(formatted_cols))

	print()

	# Summary with search stats
	unique_uuids = len(set(r.get('uuid') for r in all_results if 'uuid' in r))
	if unique_uuids > 1:
		print_warning(f"Multiple UUIDs detected ({unique_uuids} unique values)")

	has_enriched = any(r.get('_enriched') for r in all_results)

	if has_unknown_filetypes or has_excluded_dirs:
		print(f"{DIM_WHITE}Flags: U=unknown filetype, X=excluded directory{RESET}")

	if has_enriched:
		print(f"{DIM_WHITE}Note: Dim values were enriched from FULL manifest with matching UUID{RESET}")

	# Show message about limited attributes if not showing ALL
	if allowed_groups is not None:
		available = get_available_groups()
		# Order: minimal first, then other groups alphabetically, then 'all'
		other_groups = sorted([g for g in available if g != 'minimal'])
		groups_list = ', '.join(['minimal'] + other_groups + ['all'])
		print(f"{DIM_WHITE}More attributes available. Use --attrs <group>[,<group>...] to select. Groups: {groups_list}{RESET}")

	print(f"Found {search_stats['manifest_count']} build manifest(s) in {search_stats['elapsed']:.2f}s ({search_stats['file_count']} files searched)")

	return 0


# Patch Command Implementation

def cmd_patch(args):
	"""Patch attributes in firmware binary after it's built

	SAFETY: All exceptions are caught to ensure builds never break.
	The Makefile also uses '|| true' for additional safety.
	"""
	try:
		return _cmd_patch_impl(args)
	except Exception as e:
		print_error(f"Patch error: {e}")
		return 1

def _cmd_patch_impl(args):
	"""Internal implementation of cmd_patch with multi-file support.

	Generates a single UUID for all binaries, then patches UUID and MD5
	TLVs inside the embedded manifest strings.
	"""
	firmware_binaries = args.firmware_binary if isinstance(args.firmware_binary, list) else [args.firmware_binary]
	verbose = args.verbose
	debug = args.debug

	args._finalize_uuid = str(generate_uuid())

	total_files = len(firmware_binaries)
	success_count = 0
	error_count = 0

	for file_idx, firmware_binary in enumerate(firmware_binaries, 1):
		try:
			if total_files > 1 and verbose:
				print_info(f"[{file_idx}/{total_files}] Processing: {firmware_binary}")

			result = _patch_single_file(firmware_binary, args, verbose, debug, total_files == 1)
			if result == 0:
				success_count += 1
			else:
				error_count += 1
		except Exception as e:
			print_error(f"Error processing {firmware_binary}: {e}")
			if debug:
				import traceback
				traceback.print_exc()
			error_count += 1

	# Summary for multiple files
	if total_files > 1 and verbose:
		print()
		print_info(f"Patch summary: {success_count}/{total_files} files patched successfully")
		if error_count > 0:
			print_warning(f"{error_count} file(s) had errors or no patches applied")

	return 0 if error_count == 0 else 1

def _patch_manifest_tlv(payload, tlv_type_id, new_tlv, debug=False):
	"""Find and replace a TLV in a manifest payload by type ID.

	Returns (patched_payload, True) if found and replaced, (payload, False) otherwise.
	"""
	tlv_offset = 0
	while tlv_offset < len(payload):
		if tlv_offset + 2 > len(payload):
			break
		tlv_type = payload[tlv_offset]
		tlv_len = payload[tlv_offset + 1]
		if tlv_type == tlv_type_id:
			if len(new_tlv) != 2 + tlv_len:
				if debug:
					print_debug(f"TLV 0x{tlv_type_id:02X} size mismatch: "
						f"old {2+tlv_len}, new {len(new_tlv)}")
				return payload, False
			payload[tlv_offset:tlv_offset + 2 + tlv_len] = new_tlv
			return payload, True
		tlv_offset += 2 + tlv_len
	return payload, False


def _rebuild_manifest_b64(manifest_binary, payload):
	"""Rebuild manifest binary from header + payload, recalculate CRC, encode to base64."""
	rebuilt = bytearray(manifest_binary[:2])
	rebuilt.extend(struct.pack('<H', len(payload)))
	rebuilt.extend(payload)
	crc_data = bytearray(rebuilt) + b'\x00\x00'
	crc = zlib.crc32(bytes(crc_data)) & 0xFFFF
	rebuilt.extend(struct.pack('<H', crc))
	return base64.b64encode(bytes(rebuilt)).decode('ascii')


def _patch_single_file(firmware_binary, args, verbose, debug, is_only_file):
	"""Patch manifest strings in a firmware binary.

	Patches UUID TLV and file MD5 TLV inside all base64-encoded manifest
	strings found in the binary. No globals or ELF symbol lookups needed.
	"""
	if not os.path.exists(firmware_binary):
		print_error(f"Firmware binary not found: {firmware_binary}")
		return 1

	if verbose and is_only_file:
		print_info(f"Patching firmware binary: {firmware_binary}")

	with open(firmware_binary, 'rb') as f:
		binary_data = bytearray(f.read())

	original_size = len(binary_data)
	patches_applied = 0

	real_uuid = args._finalize_uuid
	uuid_attr = UUIDAttribute()
	real_uuid_tlv = uuid_attr.encode(real_uuid)

	if verbose:
		print_info(f"UUID: {real_uuid}")

	# Phase 1: patch UUID TLV in all manifest strings
	search_from = 0
	while True:
		idx = binary_data.find(BUILD_MANIFEST_MAGIC, search_from)
		if idx < 0:
			break

		text_data = binary_data[idx:idx+2000].decode('ascii', errors='ignore')
		b64_chars = extract_manifest(text_data)
		if len(b64_chars) < 20:
			search_from = idx + 1
			continue

		old_full = BUILD_MANIFEST_MAGIC_STR + b64_chars
		try:
			manifest_binary = bytearray(base64.b64decode(b64_chars))
		except Exception:
			search_from = idx + 1
			continue

		if len(manifest_binary) < 6:
			search_from = idx + 1
			continue

		length = struct.unpack('<H', manifest_binary[2:4])[0]
		payload = bytearray(manifest_binary[4:4+length])

		payload, uuid_patched = _patch_manifest_tlv(payload, 0x01, real_uuid_tlv, debug)
		if uuid_patched:
			new_b64 = _rebuild_manifest_b64(manifest_binary, payload)
			new_full = BUILD_MANIFEST_MAGIC_STR + new_b64

			if len(new_full) < len(old_full):
				new_full += '=' * (len(old_full) - len(new_full))
			if len(new_full) != len(old_full):
				print_error(f"Manifest size changed at 0x{idx:X}")
				search_from = idx + 1
				continue

			binary_data[idx:idx+len(new_full)] = new_full.encode('ascii')
			patches_applied += 1
			if debug:
				print_debug(f"Patched UUID in manifest at 0x{idx:X}")

		search_from = idx + 1

	# Write intermediate result so MD5 calculation reads updated manifests
	if patches_applied > 0:
		with open(firmware_binary, 'wb') as f:
			f.write(binary_data)
		uuid_patches = patches_applied
		patches_applied = 0
		if verbose:
			print_info(f"Patched UUID in {uuid_patches} manifest(s)")

	# Phase 2: calculate MD5 (excluding manifest regions) and patch MD5 TLV
	md5_digest = calculate_file_md5_excluding_manifest(firmware_binary, debug=debug)
	if md5_digest is None:
		print_error("Failed to calculate file MD5")
		return 1

	file_digest_attr = FileDigestAttribute()
	digest_tlv = file_digest_attr.encode(md5_digest)

	# Re-read binary (UUID patches already written)
	with open(firmware_binary, 'rb') as f:
		binary_data = bytearray(f.read())

	search_from = 0
	while True:
		idx = binary_data.find(BUILD_MANIFEST_MAGIC, search_from)
		if idx < 0:
			break

		text_data = binary_data[idx:idx+2000].decode('ascii', errors='ignore')
		b64_chars = extract_manifest(text_data)
		if len(b64_chars) < 20:
			search_from = idx + 1
			continue

		old_full = BUILD_MANIFEST_MAGIC_STR + b64_chars
		try:
			manifest_binary = bytearray(base64.b64decode(b64_chars))
		except Exception:
			search_from = idx + 1
			continue

		if len(manifest_binary) < 6:
			search_from = idx + 1
			continue

		length = struct.unpack('<H', manifest_binary[2:4])[0]
		payload = bytearray(manifest_binary[4:4+length])

		# Only patch MD5 in FULL manifests (more than 4 TLVs)
		tlv_count = 0
		off = 0
		while off < len(payload):
			if off + 2 > len(payload):
				break
			off += 2 + payload[off + 1]
			tlv_count += 1

		if tlv_count <= 4:
			search_from = idx + 1
			continue

		payload, md5_patched = _patch_manifest_tlv(payload, 0x14, digest_tlv, debug)
		if not md5_patched:
			payload.extend(digest_tlv)

		new_b64 = _rebuild_manifest_b64(manifest_binary, payload)
		new_full = BUILD_MANIFEST_MAGIC_STR + new_b64

		if len(new_full) < len(old_full):
			new_full += '=' * (len(old_full) - len(new_full))
		if len(new_full) > len(old_full):
			print_error(f"Manifest grew at 0x{idx:X}: {len(old_full)} -> {len(new_full)}")
			search_from = idx + 1
			continue

		binary_data[idx:idx+len(new_full)] = new_full.encode('ascii')
		patches_applied += 1
		if debug:
			print_debug(f"Patched MD5 in FULL manifest at 0x{idx:X}")

		search_from = idx + 1

	if patches_applied > 0:
		with open(firmware_binary, 'wb') as f:
			f.write(binary_data)

		if len(binary_data) != original_size:
			print_error(f"Binary size changed! Original: {original_size}, New: {len(binary_data)}")
			return 1

		short_name = os.path.basename(firmware_binary)
		print_success(f"Patched {short_name}: UUID={real_uuid}, MD5={md5_digest.hex()}")
	else:
		print_warning(f"No MD5 patches applied for {os.path.basename(firmware_binary)}")

	return 0


def cmd_list_attributes(args):
	"""List all defined attribute classes with their descriptions.

	Returns:
		0 on success
	"""
	attrs = get_all_attributes()

	print("\nBuild manifest attributes:")
	print(f"{'Type ID':<10}{'Short Name':<20}{'Name':<35}{'Group':<10}{'In MINIMAL':<12}")

	for attr in attrs:
		in_minimal = 'yes' if attr.in_minimal_manifest() else 'no'
		print(f"0x{attr.type_id:02X}      {attr.short_name:<20}{attr.name:<35}{attr.group:<10}{in_minimal:<12}")

	print(f"\nTotal: {len(attrs)} attributes")
	print(f"Available groups: {', '.join(get_available_groups())}")
	return 0


def main():
	import argparse

	parser = argparse.ArgumentParser(
		description="Build manifest tool - generate and extract build metadata",
		epilog="""
Examples:
	Generate manifest:  build_manifest.py generate --output header.h --build-id-str "debug"
	Extract manifests:  build_manifest.py extract wl.ko --format report
	Search by UUID:     build_manifest.py extract build/ -r --filter-uuid "019c2340"
	List attributes:    build_manifest.py list-attributes

Exit codes:
	0: Success
	1: Error (missing files, no manifests found, filter matched nothing)
""",
		formatter_class=argparse.RawDescriptionHelpFormatter
	)
	subparsers = parser.add_subparsers(dest='command', required=True)

	# Generate command
	gen_parser = subparsers.add_parser('generate', help='Generate build manifest header file')
	gen_parser.add_argument('--source-dir', default='.', help='SVN source directory for revision detection (default: current directory)')
	gen_parser.add_argument('--build-id-str', default='unknown', help='Build configuration string (default: unknown)')
	gen_parser.add_argument('--image-id-prefix', default='unknown', help='Image ID prefix, e.g. NIC or FD (default: unknown)')
	gen_parser.add_argument('--output', required=True, help='Output header file path')
	gen_parser.add_argument('--firmware-binary', help='Path to firmware binary for MD5 calculation')
	gen_parser.add_argument('--epivers-file', help='Path to epivers.h for version info')
	gen_parser.add_argument('--ucode-version-file', help='Path to urev.c for uCode version info')
	gen_parser.add_argument('--build-user', help='Build user name (default: current user)')
	gen_parser.add_argument('--build-machine', help='Build machine hostname (default: current hostname)')
	gen_parser.add_argument('--build-dir', help='Build output directory')
	gen_parser.add_argument('--gcc-version', help='GCC compiler version (e.g., "4.9.3")')
	gen_parser.add_argument('--linux-kernel-version', help='Linux kernel version (NIC builds only, e.g., "3.11.1-200.fc19.x86_64")')
	gen_parser.add_argument('--custom', action='append', help='Custom attribute (format: key:value)')
	gen_parser.add_argument('--svn-root', help='Explicit path to SVN working copy root (overrides --source-dir for SVN commands)')
	gen_parser.add_argument('--verbose', '-v', action='store_true', default=False, help='Enable verbose output (disabled by default)')

	# Extract command
	ext_parser = subparsers.add_parser('extract', help='Extract build manifests from files')
	ext_parser.add_argument('files', nargs='*', default=['.'], help='Files/directories to search (default: current directory)')
	ext_parser.add_argument('--recursive', '-r', action='store_true', help='Search directories recursively')
	ext_parser.add_argument('--all-files', action='store_true', help='Search all files (not just known types)')
	ext_parser.add_argument('--file-hash', action='store_true', help='Calculate and display file MD5 hash for extracted manifests')
	ext_parser.add_argument('--format', choices=['table', 'json', 'raw', 'report'], default='table', help='Output format (table=columnar, report=human-readable, json=structured, raw=manifest)')
	ext_parser.add_argument('--parallel', '-p', action='store_true', help='Force parallel search (auto-enabled for >5000 files)')
	ext_parser.add_argument('--debug', action='store_true', help='Enable debug output')
	# Filtering options
	ext_parser.add_argument('--filter-uuid', help='Filter manifests by UUID (partial match)')
	ext_parser.add_argument('--filter-svn', type=int, help='Filter manifests by SVN revision')
	ext_parser.add_argument('--filter-user', help='Filter manifests by build user (partial match)')
	ext_parser.add_argument('--filter-machine', help='Filter manifests by build machine (partial match)')
	ext_parser.add_argument('--max-age', help='Filter manifests by max age (e.g., "1h", "30m", "2d", "1w")')
	ext_parser.add_argument('--no-enrich', action='store_false', dest='enrich', help='Disable manifest enrichment')
	# Build dynamic help for --attrs with available groups from attribute classes
	available_groups = get_available_groups()
	attrs_help = f"Attribute groups to display: {', '.join(available_groups)}, all, or comma-separated list (default: minimal)"
	ext_parser.add_argument('--attrs', default='minimal', help=attrs_help)
	ext_parser.add_argument('--full-paths', action='store_true', help='Show full file paths in table output (default: group by directory)')
	ext_parser.add_argument('--sort', choices=['file', 'uuid', 'time', 'svn'],
		default='file', help='Sort order: file=directory/filename (default), uuid=by UUID, time=by build time, svn=by SVN revision/dirty')
	ext_parser.add_argument('--desc', action='store_true', help='Sort in descending order (default: ascending)')

	# Verify command
	ver_parser = subparsers.add_parser('verify', help='Verify and decode a manifest hex string')
	ver_parser.add_argument('hex_string', help='Hex-encoded or manifest string to verify')

	# Patch command
	patch_parser = subparsers.add_parser('patch', help='Patch attributes in firmware binary')
	patch_parser.add_argument('firmware_binary', nargs='+', help='Firmware binary(s) to patch (can specify multiple files)')
	patch_parser.add_argument('--attribute', action='append', nargs=2, metavar=('NAME', 'VALUE'),
							help='Patch specific attribute (name value)')
	patch_parser.add_argument('--verbose', '-v', action='store_true', help='Enable verbose output')
	patch_parser.add_argument('--debug', action='store_true', help='Enable debug output')

	# List-attributes command
	list_parser = subparsers.add_parser('list-attributes', help='List all defined attribute classes')

	args = parser.parse_args()

	# Dispatch to command handlers and propagate exit codes
	exit_code = 0
	if args.command == 'generate':
		exit_code = cmd_generate(args)
	elif args.command == 'extract':
		exit_code = cmd_extract(args)
	elif args.command == 'verify':
		exit_code = cmd_verify(args)
	elif args.command == 'patch':
		exit_code = cmd_patch(args)
	elif args.command == 'list-attributes':
		exit_code = cmd_list_attributes(args)

	sys.exit(exit_code if exit_code is not None else 0)

if __name__ == '__main__':
	main()
