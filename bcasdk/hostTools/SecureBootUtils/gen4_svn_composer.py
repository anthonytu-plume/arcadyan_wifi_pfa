#!/usr/bin/env python3
"""
Generate Wrapped SVN (Security Version Number) Certificate

This script:
1. Reads SVN manifest file (svn.manifest)
2. Accepts image list via command line (--image=name,file)
3. Calculates SHA256 hash values directly from image files
4. Generates raw SVN certificate (fixed-length binary format)
5. Wraps certificate with encryption and signature for secure deployment

Certificate Structure:
    - Header (512 bytes):    Plaintext metadata (certificate info, approver, wrapper)
    - Subject (512 bytes):   Encrypted SVN certificate data (padded)
    - Signature (256/512):   RSA signature over header + encrypted subject

Usage:
    ./gen4_svn_composer.py \\
        --manifest=svn.manifest \\
        --image=bootfs,path/to/bootfs.bin \\
        --image=armbl,path/to/armbl.bin \\
        --output=certificate-svn-sec.bin \\
        --build_dir=obj/binaries \\
        --key_map=keys/key_map.sh \\
        --approver=r4k1 \\
        --wrapper=a2k1 \\
        --encryptor=scripts/gen4_encrypt_openssl_simple.sh \\
        --encryptor_args="-aes-256-cbc" \\
        --signer=scripts/gen4_sign_openssl_simple.sh \\
        --signature_scheme=pkcs1

Note: All parameters require '=' (e.g., --manifest=file, --image=name,file)
"""

import sys
import os
import argparse
import struct
import hashlib
import subprocess
import datetime
import random
import string
from typing import Dict, List, Optional, Tuple


class SVNManifest:
    """Parse and manage SVN manifest data"""
    
    def __init__(self, manifest_path: str):
        self.manifest_path = manifest_path
        self.svn_data: Dict[str, int] = {}
        self._parse_manifest()
    
    def _parse_manifest(self):
        """Parse SVN manifest file"""
        if not os.path.exists(self.manifest_path):
            raise FileNotFoundError(f"SVN manifest not found: {self.manifest_path}")
        
        with open(self.manifest_path, 'r') as f:
            for line_num, line in enumerate(f, 1):
                line = line.strip()
                if not line or line.startswith('#'):
                    continue
                
                if ':' not in line:
                    print(f"Warning: Invalid line {line_num} in manifest: {line}")
                    continue
                
                parts = line.split(':', 1)
                if len(parts) != 2:
                    print(f"Warning: Invalid format at line {line_num}: {line}")
                    continue
                
                image_name = parts[0].strip()
                svn_str = parts[1].strip()
                
                try:
                    # Support both decimal and hex formats
                    if svn_str.startswith('0x') or svn_str.startswith('0X'):
                        svn_value = int(svn_str, 16)
                    else:
                        svn_value = int(svn_str)
                    
                    self.svn_data[image_name] = svn_value
                except ValueError:
                    print(f"Warning: Invalid SVN value at line {line_num}: {svn_str}")
                    continue
        
        print(f"Loaded {len(self.svn_data)} SVN entries from manifest")
    
    def get_svn(self, image_name: str) -> Optional[int]:
        """Get SVN for a specific image"""
        return self.svn_data.get(image_name)
    
    def get_all_svns(self) -> Dict[str, int]:
        """Get all SVN data"""
        return self.svn_data.copy()


class ImageListProcessor:
    """Process image list and calculate hashes"""
    
    def __init__(self, image_list: List[Tuple[str, str]]):
        """
        Initialize with list of (image_name, image_file) tuples
        """
        self.image_list = image_list
        self.images: Dict[str, Dict] = {}
    
    def process_images(self):
        """Process all images and calculate their hashes"""
        print(f"\nProcessing {len(self.image_list)} requested image(s):")
        print("-" * 80)
        
        errors = []
        
        for image_name, image_file in self.image_list:
            # Validate image name length (max 16 characters)
            if len(image_name) > 16:
                error_msg = f"Image name '{image_name}' exceeds 16 characters (length: {len(image_name)})"
                print(f"  ✗ {image_name:15s} ERROR: Name too long (max 16 chars)")
                errors.append(error_msg)
                continue
            
            # Use the path as provided (absolute or relative to current directory)
            image_path = image_file
            
            if not os.path.exists(image_path):
                error_msg = f"Image file not found: {image_path}"
                print(f"  ✗ {image_name:15s} ERROR: File not found")
                errors.append(error_msg)
                continue
            
            # Calculate SHA256 hash
            hash_value = self._calculate_hash(image_path)
            if hash_value:
                file_size = os.path.getsize(image_path)
                self.images[image_name] = {
                    'name': image_name,
                    'file': image_file,
                    'path': image_path,
                    'hash': hash_value,
                    'size': file_size,
                    'hash_algo': 'sha256'
                }
                print(f"  ✓ {image_name:15s} Size={file_size:<8} {hash_value[:16]}... ({os.path.basename(image_file)})")
            else:
                error_msg = f"Failed to calculate hash for '{image_name}' ({image_file})"
                print(f"  ✗ {image_name:15s} ERROR: Hash calculation failed")
                errors.append(error_msg)
        
        print("-" * 80)
        print(f"Successfully processed: {len(self.images)} image(s)")
        
        # Raise exception if there were any errors
        if errors:
            print("\n" + "=" * 80)
            print("ERRORS DETECTED:")
            print("=" * 80)
            for i, error in enumerate(errors, 1):
                print(f"  {i}. {error}")
            print("=" * 80)
            raise RuntimeError(f"Image processing failed with {len(errors)} error(s). See details above.")
    
    def _calculate_hash(self, file_path: str) -> Optional[str]:
        """Calculate SHA256 hash for a file"""
        try:
            hasher = hashlib.sha256()
            with open(file_path, 'rb') as f:
                while True:
                    chunk = f.read(8192)
                    if not chunk:
                        break
                    hasher.update(chunk)
            return hasher.hexdigest()
        except Exception as e:
            print(f"  Error calculating hash: {e}")
            return None
    
    def get_all_images(self) -> Dict[str, Dict]:
        """Get all processed image information"""
        return self.images.copy()


class SVNCertificateGenerator:
    """Generate SVN certificate binary file"""
    
    def __init__(self, manifest: SVNManifest, image_processor: 'ImageListProcessor'):
        """Initialize with manifest and ImageListProcessor"""
        self.manifest = manifest
        self.image_processor = image_processor
        self.entries: List[Tuple[str, int, str]] = []
    
    def build_certificate_data(self):
        """Build certificate entries by matching manifest with processed images"""
        svn_data = self.manifest.get_all_svns()
        processed_images = self.image_processor.get_all_images()
        
        print("\nBuilding SVN certificate subject's entries:")
        print("-" * 80)
        
        # Track errors
        errors = []
        
        # Iterate through provided images (not all manifest entries)
        for image_name, image_info in processed_images.items():
            # Validate image name length (max 16 characters for fixed-length format)
            if len(image_name) > 16:
                error_msg = f"Image name '{image_name}' exceeds 16 characters (length: {len(image_name)})"
                print(f"  ✗ {image_name:15s} ERROR: {error_msg}")
                errors.append(error_msg)
                continue
            
            # Get SVN value from manifest for this image
            svn_value = svn_data.get(image_name)
            
            if svn_value is not None:
                hash_value = image_info.get('hash')
                image_size = image_info.get('size', 0)
                if hash_value:
                    self.entries.append((image_name, svn_value, image_size, hash_value))
                    print(f"  ✓ {image_name:15s} SVN={svn_value:4d}  Size={image_size:<8} Hash={hash_value[:16]}...")
                else:
                    error_msg = f"Hash calculation failed for '{image_name}'"
                    print(f"  ✗ {image_name:15s} ERROR: {error_msg}")
                    errors.append(error_msg)
            else:
                error_msg = f"Image '{image_name}' not found in manifest"
                print(f"  ✗ {image_name:15s} ERROR: {error_msg}")
                errors.append(error_msg)
        
        print("-" * 80)
        print(f"Total entries: {len(self.entries)}")
        
        # Raise exception if there were any errors
        if errors:
            print("\n" + "=" * 80)
            print("ERRORS DETECTED:")
            print("=" * 80)
            for i, error in enumerate(errors, 1):
                print(f"  {i}. {error}")
            print("=" * 80)
            raise RuntimeError(f"Certificate generation failed with {len(errors)} error(s). See details above.")
    
    def generate_certificate(self, output_path: str):
        """Generate binary SVN certificate file with fixed-length format"""
        if not self.entries:
            raise RuntimeError("No certificate entries to write. Run build_certificate_data() first.")
        
        # Build certificate data in binary format
        # Fixed-length format: name(16 bytes) + svn(2 bytes) + size(4 bytes) + hash(32 bytes) = 54 bytes per entry
        cert_data = bytearray()
        
        for image_name, svn_value, image_size, hash_value in self.entries:
            # Validate image name length
            if len(image_name) > 16:
                raise ValueError(f"Image name '{image_name}' exceeds 16 characters (length: {len(image_name)})")
            
            # 1. Image name as ASCII, padded/truncated to exactly 16 bytes with null bytes
            name_bytes = image_name.encode('ascii')
            name_bytes = name_bytes[:16]  # Truncate if longer (shouldn't happen due to check above)
            name_bytes = name_bytes.ljust(16, b'\x00')  # Pad with nulls to 16 bytes
            cert_data.extend(name_bytes)
            
            # 2. SVN value as 2-byte unsigned integer (little-endian)
            cert_data.extend(struct.pack('<H', svn_value))

            # 3. DATA Size as 4-byte unsigned integer (little-endian)
            cert_data.extend(struct.pack('<I', image_size))
            
            # 4. Hash as binary array (32 bytes for SHA256)
            hash_bytes = bytes.fromhex(hash_value)
            if len(hash_bytes) != 32:
                raise ValueError(f"Invalid hash length for {image_name}: {len(hash_bytes)} bytes")
            cert_data.extend(hash_bytes)
        
        # Write to file
        with open(output_path, 'wb') as f:
            f.write(cert_data)
        
        file_size = os.path.getsize(output_path)
        print(f"\n✓ SVN certificate generated: {output_path}")
        print(f"  Format: Binary (fixed-length entries)")
        print(f"  - name: 16-byte ASCII string (null-padded)")
        print(f"  - svn:  2-byte unsigned integer (little-endian)")
        print(f"  - size: 4-byte unsigned integer (little-endian)")
        print(f"  - hash: 32-byte binary array (SHA256)")
        print(f"  Entry size: 54 bytes")
        print(f"  File size: {file_size} bytes")
        print(f"  Entries: {len(self.entries)}")
    
    def print_certificate_info(self, output_path=None, header_size=0, subject_size=0, signature_size=0, total_size=0):
        """Print certificate information in human-readable format"""
        print("\n" + "=" * 80)
        print("SVN CERTIFICATE SUMMARY")
        print("=" * 80)
        
        # Certificate entries
        print(f"Number of Entries: {len(self.entries)}")
        print("\nEntries:")
        print("-" * 90)
        print(f"{'Image Name':<20} {'SVN':<8} {'Size':<10} {'SHA256 Hash'}")
        print("-" * 90)
        
        for image_name, svn_value, image_size, hash_value in self.entries:
            print(f"{image_name:<20} {svn_value:<8} {image_size:<10} {hash_value}")
        
        # Wrapped certificate details (if provided)
        if output_path:
            print("-" * 80)
            print(f"\nOutput: {output_path}")
            print(f"Format: SVN Certificate")
            print(f"  - Header:    {header_size:4d} bytes (plaintext)")
            print(f"  - Subject:   {subject_size:4d} bytes (encrypted)")
            print(f"  - Signature: {signature_size:4d} bytes")
            print(f"  Total Size:  {total_size:4d} bytes")
        
        print("=" * 80)


def generate_random_filename(length: int = 32) -> str:
    """Generate unique random filename for concurrent execution"""
    return ''.join(random.choices(string.ascii_letters + string.digits, k=length))


class SVNCertificateComposer:
    """Compose wrapped SVN certificate with header, encrypted subject, and signature"""
    
    HEADER_SIZE = 512
    SUBJECT_SIZE = 1024
    
    def __init__(self, raw_svn_cert_data: bytes, args):
        """
        Initialize composer with raw SVN certificate data and arguments
        
        Args:
            raw_svn_cert_data: Raw SVN certificate binary data
            args: Command line arguments containing crypto parameters
        """
        self.raw_svn_cert_data = raw_svn_cert_data
        self.args = args
        self.header = None
        self.encrypted_subject = None
        self.signature = None
        self.temp_files = []  # Track temporary files for cleanup
    
    def create_header(self) -> bytes:
        """Create 512-byte plaintext header"""
        # Get current date in the required format
        current_date = datetime.datetime.now().strftime('%a %b %d %H:%M:%S %Z %Y')
        
        header_lines = [
            "certificate:>>KSM-CERT<<",
            "version:1.1",
            "type:svn",
            f"date:{current_date}",
            f"approver:{self.args.approver}",
            f"wrapper:{self.args.wrapper}",
        ]
        
        header_text = '\n'.join(header_lines) + '\n'
        header_bytes = header_text.encode('ascii')
        
        # Validate size
        if len(header_bytes) > self.HEADER_SIZE:
            raise ValueError(f"Header size {len(header_bytes)} exceeds {self.HEADER_SIZE} bytes")
        
        # Pad to exactly 512 bytes with null bytes
        padding_size = self.HEADER_SIZE - len(header_bytes)
        self.header = header_bytes + (b'\x00' * padding_size)
        
        return self.header
    
    def pad_subject(self) -> bytes:
        """Pad raw SVN certificate to 512 bytes"""
        if len(self.raw_svn_cert_data) > self.SUBJECT_SIZE:
            raise ValueError(f"Raw SVN certificate size {len(self.raw_svn_cert_data)} exceeds {self.SUBJECT_SIZE} bytes")
        
        # Pad to exactly 512 bytes with null bytes
        padding_size = self.SUBJECT_SIZE - len(self.raw_svn_cert_data)
        padded_subject = self.raw_svn_cert_data + (b'\x00' * padding_size)
        
        return padded_subject
    
    def encrypt_subject(self) -> bytes:
        """Encrypt padded SVN certificate using wrapper key via external encryptor"""
        # Create temporary files for encryption
        temp_padded_file = os.path.join(self.args.build_dir, generate_random_filename())
        temp_encrypted_file = os.path.join(self.args.build_dir, generate_random_filename())
        self.temp_files.extend([temp_padded_file, temp_encrypted_file])
        
        # Pad subject to 512 bytes
        padded_subject = self.pad_subject()
        
        # Write padded subject to temp file
        with open(temp_padded_file, 'wb') as f:
            f.write(padded_subject)
        
        # Call external encryptor script
        cmd = [
            self.args.encryptor,
            self.args.key_map,
            self.args.encryptor_args,
            self.args.wrapper,  # EK hint
            self.args.wrapper,  # IV hint (same as EK hint)
            temp_padded_file,   # Input: padded SVN certificate
            temp_encrypted_file # Output: encrypted SVN certificate
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True)
        
        if result.returncode != 0:
            error_msg = f"Encryption failed:\n"
            error_msg += f"  Command: {' '.join(cmd)}\n"
            error_msg += f"  Return code: {result.returncode}\n"
            if result.stdout:
                error_msg += f"  Stdout: {result.stdout}\n"
            if result.stderr:
                error_msg += f"  Stderr: {result.stderr}\n"
            raise RuntimeError(error_msg)
        
        # Read encrypted data
        with open(temp_encrypted_file, 'rb') as f:
            self.encrypted_subject = f.read()
        
        return self.encrypted_subject
    
    def sign_certificate(self) -> bytes:
        """Sign (header + encrypted_subject) using approver key via external signer"""
        # Create temporary files for signing
        temp_data_to_sign_file = os.path.join(self.args.build_dir, generate_random_filename())
        temp_signature_file = os.path.join(self.args.build_dir, generate_random_filename())
        self.temp_files.extend([temp_data_to_sign_file, temp_signature_file])
        
        # Concatenate header and encrypted subject for signing
        data_to_sign = self.header + self.encrypted_subject
        
        # Write data to sign to temp file
        with open(temp_data_to_sign_file, 'wb') as f:
            f.write(data_to_sign)
        
        # Call external signer script
        cmd = [
            self.args.signer,
            self.args.key_map,
            self.args.signature_scheme,
            self.args.approver,        # ROT hint
            temp_data_to_sign_file,    # Input: header + encrypted subject
            temp_signature_file        # Output: signature
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True)
        
        if result.returncode != 0:
            error_msg = f"Signing failed:\n"
            error_msg += f"  Command: {' '.join(cmd)}\n"
            error_msg += f"  Return code: {result.returncode}\n"
            if result.stdout:
                error_msg += f"  Stdout: {result.stdout}\n"
            if result.stderr:
                error_msg += f"  Stderr: {result.stderr}\n"
            raise RuntimeError(error_msg)
        
        # Read signature
        with open(temp_signature_file, 'rb') as f:
            self.signature = f.read()
        
        return self.signature
    
    def compose(self, output_path: str, generator=None):
        """Compose final wrapped certificate: header + encrypted + signature"""
        try:
            print(f"\n{'='*80}")
            print(f"Composing SVN Certificate")
            print(f"{'='*80}")
            
            # Step 1: Create header
            print("\n[1/3] Creating plaintext header...")
            self.create_header()
            print(f"  ✓ Header created: {len(self.header)} bytes")
            
            # Step 2: Encrypt subject
            print("\n[2/3] Encrypting SVN certificate subject...")
            self.encrypt_subject()
            print(f"  ✓ Subject encrypted: {len(self.encrypted_subject)} bytes")
            
            # Step 3: Sign certificate
            print("\n[3/3] Signing certificate (header + encrypted subject)...")
            self.sign_certificate()
            print(f"  ✓ Certificate signed: {len(self.signature)} bytes")
            
            # Compose final certificate
            final_cert_data = self.header + self.encrypted_subject + self.signature
            
            # Write to output file
            with open(output_path, 'wb') as f:
                f.write(final_cert_data)
            
            # Print consolidated SVN certificate summary (if generator provided)
            if generator:
                generator.print_certificate_info(
                    output_path=output_path,
                    header_size=len(self.header),
                    subject_size=len(self.encrypted_subject),
                    signature_size=len(self.signature),
                    total_size=len(final_cert_data)
                )
            
        finally:
            # Always clean up temporary files
            self.cleanup()
    
    def cleanup(self):
        """Remove all temporary files"""
        for temp_file in self.temp_files:
            if os.path.exists(temp_file):
                try:
                    os.remove(temp_file)
                except Exception as e:
                    print(f"Warning: Failed to remove temp file {temp_file}: {e}", file=sys.stderr)


def process_image_list(manifest_path: str, image_list: List[Tuple[str, str]], 
                       args):
    """Process image list and generate wrapped SVN certificate"""
    print(f"\n{'='*80}")
    print(f"Generating SVN Certificate's Subject")
    print(f"{'='*80}")
    
    # Load manifest
    manifest = SVNManifest(manifest_path)
    
    # Process images and calculate hashes
    processor = ImageListProcessor(image_list)
    processor.process_images()
    
    # Generate certificate
    generator = SVNCertificateGenerator(manifest, processor)
    generator.build_certificate_data()
    
    # Generate raw SVN certificate data in memory (not written to file)
    print(f"\nGenerating raw SVN certificate data...")
    cert_data = bytearray()
    
    for image_name, svn_value, image_size, hash_value in generator.entries:
        # 1. Image name as ASCII, padded to exactly 16 bytes with null bytes
        name_bytes = image_name.encode('ascii')
        name_bytes = name_bytes[:16]
        name_bytes = name_bytes.ljust(16, b'\x00')
        cert_data.extend(name_bytes)
        
        # 2. SVN value as 2-byte unsigned integer (little-endian)
        cert_data.extend(struct.pack('<H', svn_value))

        # 3. DATA Size as 4-byte unsigned integer (little-endian)
        cert_data.extend(struct.pack('<I', image_size))
        
        # 4. Hash as binary array (32 bytes for SHA256)
        hash_bytes = bytes.fromhex(hash_value)
        cert_data.extend(hash_bytes)
    
    print(f"  ✓ Raw SVN certificate: {len(cert_data)} bytes ({len(generator.entries)} entries)")
    
    # Compose wrapped certificate
    composer = SVNCertificateComposer(bytes(cert_data), args)
    composer.compose(args.output, generator)
    
    return args.output


def main():
    parser = argparse.ArgumentParser(
        description='Generate wrapped SVN certificates from manifest and image files',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Generate wrapped SVN certificate
  %(prog)s \\
      --manifest=svn.manifest \\
      --image=armbl,obj/binaries/loader.bin \\
      --image=smcos,obj/binaries/smc_os.bin \\
      --output=certificate-svn-sec.bin \\
      --build_dir=obj/binaries \\
      --key_map=keys/demo/GEN4/key_map.sh \\
      --approver=r4k1 \\
      --wrapper=a2k1 \\
      --encryptor=build/scripts/gen4_encrypt_openssl_simple.sh \\
      --encryptor_args="-aes-256-cbc" \\
      --signer=build/scripts/gen4_sign_openssl_simple.sh \\
      --signature_scheme=pkcs1
        """
    )
    
    # SVN manifest and image arguments
    parser.add_argument('--manifest', metavar='FILE', required=True,
                       help='Path to SVN manifest file')
    parser.add_argument('--image', action='append', dest='images', metavar='NAME,FILE', required=True,
                       help='Image specification: name,file (can be specified multiple times)')
    
    # Output arguments
    parser.add_argument('--output', metavar='FILE', required=True,
                       help='Output path for wrapped certificate')
    parser.add_argument('--build_dir', metavar='DIR', required=True,
                       help='Build directory for temporary files')
    
    # Cryptographic parameters
    parser.add_argument('--key_map', metavar='FILE', required=True,
                       help='Path to key map configuration file')
    parser.add_argument('--approver', metavar='HINT', required=True,
                       help='Approver key name hint (e.g., r4k1)')
    parser.add_argument('--wrapper', metavar='HINT', required=True,
                       help='Wrapper key name hint (e.g., a2k1)')
    
    # External crypto scripts
    parser.add_argument('--encryptor', metavar='SCRIPT', required=True,
                       help='Path to encryptor script')
    parser.add_argument('--encryptor_args', metavar='ARGS', required=True,
                       help='Encryptor arguments (e.g., "-aes-256-cbc")')
    parser.add_argument('--signer', metavar='SCRIPT', required=True,
                       help='Path to signer script')
    parser.add_argument('--signature_scheme', metavar='SCHEME', required=True,
                       help='Signature scheme (pkcs1 or pss)')
    
    args = parser.parse_args()
    
    # Validate arguments
    if not args.images or len(args.images) == 0:
        parser.error("Must specify at least one --image")
    
    # Validate build_dir exists
    if not os.path.exists(args.build_dir):
        parser.error(f"Build directory does not exist: {args.build_dir}")
    
    if not os.path.isdir(args.build_dir):
        parser.error(f"Build directory is not a directory: {args.build_dir}")
    
    try:
        # Parse image specifications
        image_list = []
        for img_spec in args.images:
            if ',' not in img_spec:
                print(f"Warning: Invalid image specification '{img_spec}' (expected name,file)", file=sys.stderr)
                continue
            parts = img_spec.split(',', 1)
            if len(parts) == 2:
                image_list.append((parts[0].strip(), parts[1].strip()))
        
        if not image_list:
            parser.error("No valid image specifications provided")
        
        process_image_list(args.manifest, image_list, args)
        
        return 0
    
    except Exception as e:
        print("\n" + "=" * 80, file=sys.stderr)
        print("FATAL ERROR: SVN Certificate Generation Failed", file=sys.stderr)
        print("=" * 80, file=sys.stderr)
        print(f"Error: {e}", file=sys.stderr)
        print("=" * 80, file=sys.stderr)
        print("\nBuild cannot continue. Please fix the errors above and retry.", file=sys.stderr)
        print("=" * 80, file=sys.stderr)
        # Uncomment below for detailed traceback during debugging
        # import traceback
        # traceback.print_exc()
        return 1


if __name__ == '__main__':
    sys.exit(main())
