#!/usr/bin/env python3

#
# From ./build/prebuild_checks.mk
#   python3 version must be 3.7.0 or greater
#

import os
import random
import string
import subprocess
import argparse
import struct



SBI_VER_GEN4 = 0x04
SBI_AUTH_HDR_VER = 0x01
SBI_AUTH_HDR_VER_PQC = 0x02

SBI_UNAUTH_MGC_NUM_1 = 0x0002CE92
SBI_UNAUTH_MGC_NUM_2 = 0x00023769

CERT_ROOM_VERSION = 0x01
CERT_ROOM_VERSION_PQC = 0x02
MFG_MAT_ROOM_VERSION = 0x01
MFG_MAT_ROOM_VERSION_PQC = 0x02
FLD_MAT_ROOM_VERSION = 0x01
FLD_MAT_ROOM_VERSION_PQC = 0x02

# --mfg_pqc_rot / --fld_pqc_rot may each reference an ML-DSA-44, ML-DSA-65,
# or ML-DSA-87 key. The trailer's pqc_signature field is a single fixed-size
# slot on the device side (BA_SBI_SIGNATURE_PQC_MAX_SIZE, compile-time
# constant - sizeof() can't vary per image), so this is a MAX size, sized
# for the largest variant (ML-DSA-87, FIPS 204). Whichever variant is
# actually used, its real signature (2420/3309/4627B for 44/65/87
# respectively) is zero-padded up to this fixed slot - exactly mirroring
# how BA_SBI_SIGNATURE_MAX_SIZE fits both RSA-2048 and RSA-4096 today.
MLDSA_SIG_MAX_LEN = 4627

'''
enum room_type {
   CERTIFICATE = 0xAAA1,
   MFG_MATERIALS = 0xAAA2,
   FLD_MATERIALS = 0xAAA3,
};
'''
CERTIFICATE = 0xAAA1
MFG_MATERIALS = 0xAAA2
FLD_MATERIALS = 0xAAA3

'''
enum sec_action {
	NO_ACTION = 0xAC01,
	MOVE_TO_MFG = 0xAC02,
	MOVE_TO_FLD = 0xAC03,
};
'''
NO_ACTION = 0xAC01
MOVE_TO_MFG = 0xAC02
MOVE_TO_FLD = 0xAC03

'''
enum sec_config {
	IS_SBI_ENCRYPTED = (1 << 0),
};
'''
IS_SBI_ENCRYPTED = 0x1

'''
enum SEC_STATE {
   MODE_UNSECURE = 0x1,
   MODE_MFG_SECURE = 0x2,
   MODE_FLD_SECURE = 0x4,
};
'''
MODE_UNSECURE = 0x1
MODE_MFG_SECURE = 0x2
MODE_FLD_SECURE = 0x4



def generate_random_string(length):
    letters = string.ascii_letters
    random_string = ''.join(random.choice(letters) for _ in range(length))
    return random_string



def save_to_file(content, filename):
    with open(filename, 'wb') as f:
        f.write(content)



# Key Name Hints placed into MFG/FLD materials rooms are packed, as ASCII,
# into one 32-bit room field, so they are limited to 4 characters (e.g. r4k1).
ROOM_NAME_HINT_MAX_LEN = 4

def key_name_hint_to_int(hint, option):
    if (not hint) or (not hint.isascii()) or (ROOM_NAME_HINT_MAX_LEN < len(hint)):
        print("Gen4 SBI Composer: Key Name Hint '" + str(hint) + "' for " + option +
              " is not usable in a materials room, it must be 1-" + str(ROOM_NAME_HINT_MAX_LEN) +
              " ASCII characters (it is packed into a 32-bit field)")
        exit(1)
    return int(''.join(hex(ord(char))[2:] for char in hint), 16)



def prepare_arguments():

    print("Gen4 SBI Composer: prepare arguments")

    parser = argparse.ArgumentParser(description='Process some parameters.')
    parser.add_argument('--key_map', type=str, help='Path to Key Map Configuration File')
    parser.add_argument('--eligibility', type=str, help='Eligibility options, one of the following: MODE_UNSECURE / MODE_MFG_SECURE / MODE_FLD_SECURE / MODE_MFG_FLD_SECURE')
    parser.add_argument('--action', type=str, help='Action options, one of the following: NO_ACTION / MOVE_TO_MFG / MOVE_TO_FLD')
    parser.add_argument('--certificate', type=str, help='Path to the certificate file, obtained from Broadcom')
    parser.add_argument('--mfg_rot', type=str, help='Key Name Hint to be used for MFG SBI Signing (priv) and Verification (pub)')
    parser.add_argument('--mfg_pqc_rot', type=str, help='Key Name Hint (ML-DSA-44/65/87) to be used, in addition to --mfg_rot, for hybrid PQC MFG SBI Signing (priv) and Verification (pub)')
    parser.add_argument('--mfg_encryptor_args', type=str, help='Options used for encryption')
    parser.add_argument('--mfg_roe_ek', type=str, help='AES EK used to encrypt MFG SBI or Key Store Blob when composing Security Switch SBI')
    parser.add_argument('--mfg_roe_iv', type=str, help='AES IV used to encrypt MFG SBI or Key Store Blob when composing Security Switch SBI')
    parser.add_argument('--fld_rot', type=str, help='Key Name Hint to be used for FLD SBI Signing (priv) and Verification (pub)')
    parser.add_argument('--fld_pqc_rot', type=str, help='Key Name Hint (ML-DSA-44/65/87) to be used, in addition to --fld_rot, for hybrid PQC FLD SBI Signing (priv) and Verification (pub)')
    parser.add_argument('--fld_encryptor_args', type=str, help='Options used for encryption')
    parser.add_argument('--fld_roe_ek', type=str, help='AES EK used to encrypt FLD SBI')
    parser.add_argument('--fld_roe_iv', type=str, help='AES EK used to encrypt FLD SBI')
    parser.add_argument('--blob', type=str, help='Path to the payload file, ARM BL or Key Store Blob when composing Security Switch SBI')
    parser.add_argument('--encryptor', type=str, help='Path to BASH script, invoked by this utility to encrypt content')
    parser.add_argument('--signer', type=str, help='Path to BASH script, invoked by this utility to sign content')
    parser.add_argument('--signature_scheme', type=str, help='Signature Scheme, one of the following: pkcs1 / pss')
    parser.add_argument('--output', type=str, help='Result file, full path including the folders')
    parser.add_argument('--build_dir', type=str, help='Path to build directory, used by this utility to store intermediate data and computations')
    parser.add_argument('--crc_calculator', type=str, help='Path to CRC Calculator')

    print("Gen4 SBI Composer: arguments - ", parser.parse_args())

    return parser.parse_args()



def create_sbi_unauth_hdr(args, sbi_auth_hdr_sbi_payload):

    print("Gen4 SBI Composer: prepare sbi_unauth_hdr")

    sandbox_file = args.build_dir + "/" + generate_random_string(32)

    fmt = '<' + 'IIIIIIII'
    fmt_no_crc = '<' + 'IIIIIII'

    magic_1 = SBI_UNAUTH_MGC_NUM_1
    magic_2 = SBI_UNAUTH_MGC_NUM_2

    ver = SBI_VER_GEN4

    # Hybrid PQC mode is requested by supplying an ML-DSA Key Name Hint,
    # in addition to the RSA one, for whichever side (MFG/FLD) applies.
    is_hybrid_pqc = bool(args.mfg_pqc_rot) or bool(args.fld_pqc_rot)

    # Gen4 Unsecured SBI is Backward Compatible to Gen3 Boot Flow
    sbi_len_extra = (512 + 4)

    eligible = MODE_UNSECURE
    if ('MODE_UNSECURE' == args.eligibility) and (('MOVE_TO_MFG' == args.action) or ('MOVE_TO_FLD' == args.action)):
        sbi_len_extra += (512)
        if is_hybrid_pqc:
            sbi_len_extra += MLDSA_SIG_MAX_LEN
    elif 'MODE_MFG_SECURE' == args.eligibility:
        sbi_len_extra += (512)
        if is_hybrid_pqc:
            sbi_len_extra += MLDSA_SIG_MAX_LEN
        eligible = MODE_MFG_SECURE
    elif 'MODE_FLD_SECURE' == args.eligibility:
        sbi_len_extra += (512)
        if is_hybrid_pqc:
            sbi_len_extra += MLDSA_SIG_MAX_LEN
        eligible = MODE_FLD_SECURE
    elif 'MODE_MFG_FLD_SECURE' == args.eligibility:
        sbi_len_extra += (512)
        if is_hybrid_pqc:
            sbi_len_extra += MLDSA_SIG_MAX_LEN
        eligible = (MODE_MFG_SECURE | MODE_FLD_SECURE)

    hdr_len = struct.calcsize(fmt)

    sbi_len = hdr_len + len(sbi_auth_hdr_sbi_payload) + sbi_len_extra

    action = NO_ACTION
    if 'MOVE_TO_MFG' == args.action:
            action = MOVE_TO_MFG
    elif 'MOVE_TO_FLD' == args.action:
            action = MOVE_TO_FLD

    save_to_file(struct.pack(fmt_no_crc, magic_1, magic_2, ver, eligible, hdr_len, sbi_len, action), sandbox_file)
    crc = (subprocess.run([args.crc_calculator, sandbox_file], capture_output=True, text=True)).stdout

    sbi_unauth_hdr = struct.pack(fmt, magic_1, magic_2, ver, eligible, hdr_len, sbi_len, action, int(crc, 16))
 
    print("Gen4 SBI Composer: sbi_unauth_hdr - ready")

    if os.path.exists(sandbox_file):
        os.remove(sandbox_file)

    return sbi_unauth_hdr



def __create_certificate_room(args):

    print("Gen4 SBI Composer: prepare certificate_room")

    if (not os.path.exists(args.certificate)):
        print("Gen4 SBI Composer: certificate file was not found by specified path - ", args.certificate)
        exit(1)

    with open(args.certificate, 'rb') as f:
        data = f.read()

    fmt = '<' + 'HHHH' + str(len(data)) + 's'

    room_type = CERTIFICATE
    room_ver = CERT_ROOM_VERSION_PQC if (args.mfg_pqc_rot or args.fld_pqc_rot) else CERT_ROOM_VERSION
    room_len = struct.calcsize(fmt)
    room_config = IS_SBI_ENCRYPTED

    room = struct.pack(fmt, room_type, room_ver, room_len, room_config, data)

    print("Gen4 SBI Composer: prepare certificate_room - ready")

    return room



def __create_mfg_materials_room(args):

    print("Gen4 SBI Composer: prepare mfg_materials_room")

    room_type = MFG_MATERIALS
    room_ver = MFG_MAT_ROOM_VERSION_PQC if (args.mfg_pqc_rot or args.fld_pqc_rot) else MFG_MAT_ROOM_VERSION

    # The PQC version of the room carries one more Key Name Hint, the ML-DSA
    # RoT (bcm_sec_switch_pqc_rot), right after the RoE one.
    if (MFG_MAT_ROOM_VERSION_PQC == room_ver):
        if (not args.mfg_pqc_rot):
            print("Gen4 SBI Composer: mfg_materials_room version", room_ver, "requires --mfg_pqc_rot (bcm_sec_switch_pqc_rot), it was not specified")
            exit(1)
        fmt = '<' + 'HHHHIII'
    else:
        fmt = '<' + 'HHHHII'

    room_len = struct.calcsize(fmt)
    room_rot = key_name_hint_to_int(args.mfg_rot, "--mfg_rot")
    room_roe = 0
    if (len(args.mfg_roe_ek)):
        room_roe = key_name_hint_to_int(args.mfg_roe_ek, "--mfg_roe_ek")

    if (room_roe):
         room_config = IS_SBI_ENCRYPTED
    else:
         room_config = 0x0000

    if (MFG_MAT_ROOM_VERSION_PQC == room_ver):
        room_rot_pqc = key_name_hint_to_int(args.mfg_pqc_rot, "--mfg_pqc_rot (bcm_sec_switch_pqc_rot)")
        room = struct.pack(fmt, room_type, room_ver, room_len, room_config, room_rot, room_roe, room_rot_pqc)
    else:
        room = struct.pack(fmt, room_type, room_ver, room_len, room_config, room_rot, room_roe)

    print("Gen4 SBI Composer: prepare mfg_materials_room - ready")

    return room



def __create_fld_materials_room(args):

    print("Gen4 SBI Composer: prepare fld_materials_room")

    room_type = FLD_MATERIALS
    room_ver = FLD_MAT_ROOM_VERSION_PQC if (args.mfg_pqc_rot or args.fld_pqc_rot) else FLD_MAT_ROOM_VERSION

    # The PQC version of the room carries one more Key Name Hint, the ML-DSA
    # RoT (bcm_sec_tpl_pqc_rot), right after the RoE one.
    if (FLD_MAT_ROOM_VERSION_PQC == room_ver):
        if (not args.fld_pqc_rot):
            print("Gen4 SBI Composer: fld_materials_room version", room_ver, "requires --fld_pqc_rot (bcm_sec_tpl_pqc_rot), it was not specified")
            exit(1)
        fmt = '<' + 'HHHHIII'
    else:
        fmt = '<' + 'HHHHII'

    room_len = struct.calcsize(fmt)
    room_rot = key_name_hint_to_int(args.fld_rot, "--fld_rot")
    room_roe = 0
    if (len(args.fld_roe_ek)):
        room_roe = key_name_hint_to_int(args.fld_roe_ek, "--fld_roe_ek")

    if (room_roe):
         room_config = IS_SBI_ENCRYPTED
    else:
         room_config = 0x0000

    if (FLD_MAT_ROOM_VERSION_PQC == room_ver):
        room_rot_pqc = key_name_hint_to_int(args.fld_pqc_rot, "--fld_pqc_rot (bcm_sec_tpl_pqc_rot)")
        room = struct.pack(fmt, room_type, room_ver, room_len, room_config, room_rot, room_roe, room_rot_pqc)
    else:
        room = struct.pack(fmt, room_type, room_ver, room_len, room_config, room_rot, room_roe)

    print("Gen4 SBI Composer: prepare fld_materials_room - ready")

    return room



def create_sbi_auth_hdr(args, sbi_payload):

    print("Gen4 SBI Composer: prepare sbi_auth_hdr")

    fmt = '<' + 'IIIIIIIIIII'

    ver = SBI_AUTH_HDR_VER_PQC if (args.mfg_pqc_rot or args.fld_pqc_rot) else SBI_AUTH_HDR_VER
    # hdr_len
    # auth_len
    certificate_offs = 0
    mfg_materials_offs = 0
    fld_materials_offs = 0
    reserved_0_offs = 0
    reserved_1_offs = 0
    reserved_2_offs = 0
    reserved_3_offs = 0
    reserved_4_offs = 0

    rooms = struct.pack('')

    if ('MODE_UNSECURE' == args.eligibility) and (('MOVE_TO_MFG' == args.action) or ('MOVE_TO_FLD' == args.action)):
        certificate_offs = 0x2C
        rooms += __create_certificate_room(args)
    elif ('MODE_MFG_SECURE' == args.eligibility):
        mfg_materials_offs = 0x2C
        rooms += __create_mfg_materials_room(args)
    elif ('MODE_FLD_SECURE' == args.eligibility):
        fld_materials_offs = 0x2C
        rooms += __create_fld_materials_room(args)
    elif ('MODE_MFG_FLD_SECURE' == args.eligibility):
        # The FLD room follows the MFG one, whose size depends on its version
        mfg_room = __create_mfg_materials_room(args)
        mfg_materials_offs = 0x2C
        fld_materials_offs = mfg_materials_offs + len(mfg_room)
        rooms += mfg_room
        rooms += __create_fld_materials_room(args)

    hdr_len = struct.calcsize(fmt) + len(rooms)

    auth_len = 0
    if not (('MODE_UNSECURE' == args.eligibility) and ('NO_ACTION' == args.action)):
        auth_len = hdr_len + len(sbi_payload)

    if (len(rooms)):
        fmt += str(len(rooms)) + 's'
        sbi_auth_hdr = struct.pack(fmt, ver, hdr_len, auth_len, certificate_offs, mfg_materials_offs, fld_materials_offs, 
                                reserved_0_offs, reserved_1_offs, reserved_2_offs, reserved_3_offs, reserved_4_offs, 
                                rooms)
    else:
        sbi_auth_hdr = struct.pack(fmt, ver, hdr_len, auth_len, certificate_offs, mfg_materials_offs, fld_materials_offs, 
                                reserved_0_offs, reserved_1_offs, reserved_2_offs, reserved_3_offs, reserved_4_offs)

    print("Gen4 SBI Composer: sbi_auth_hdr - ready")

    return sbi_auth_hdr



def create_sbi_payload(args):

    print("Gen4 SBI Composer: prepare sbi_payload")

    if (not os.path.exists(args.blob)):
        print("Gen4 SBI Composer: payload file was not found by specified path - ", args.blob)
        exit(1)

    sandbox_file = args.build_dir + "/" + generate_random_string(32)

    if (len(args.mfg_roe_ek)):
        result = subprocess.run([args.encryptor, args.key_map, args.mfg_encryptor_args, args.mfg_roe_ek, args.mfg_roe_iv, args.blob, sandbox_file], capture_output=True, text=True)
        if (result.returncode):
            print("Gen4 SBI Composer: utility failure - ", result.stderr)
            exit(1)
        print(result.stdout)
        with open(sandbox_file, 'rb') as f:
            data = f.read()
    elif (len(args.fld_roe_ek)):
        result = subprocess.run([args.encryptor, args.key_map, args.fld_encryptor_args, args.fld_roe_ek, args.fld_roe_iv, args.blob, sandbox_file], capture_output=True, text=True)
        if (result.returncode):
            print("Gen4 SBI Composer: utility failure - ", result.stderr)
            exit(1)
        print(result.stdout)
        with open(sandbox_file, 'rb') as f:
            data = f.read()
    else:
        with open(args.blob, 'rb') as f:
            data = f.read()

    fmt = '<' + str(len(data)) + 's'

    sbi_payload = struct.pack(fmt, data)

    print("Gen4 SBI Composer: sbi_payload - ready")

    if os.path.exists(sandbox_file):
        os.remove(sandbox_file)

    return sbi_payload



def create_sbi_trailer(args, sbi_auth_hdr_sbi_payload):

    print("Gen4 SBI Composer: prepare sbi_trailer")

    sandbox_file = args.build_dir + "/" + generate_random_string(32)
    signature_file = args.build_dir + "/" + generate_random_string(32)

    save_to_file(sbi_auth_hdr_sbi_payload, sandbox_file)

    # Calculate CRC over Authenticated Header and the Payload
    crc = (subprocess.run([args.crc_calculator, sandbox_file], capture_output=True, text=True)).stdout

    def sign_and_pad(rot_hint, pad_len):
        signature = bytes()
        if (rot_hint):
            result = subprocess.run([args.signer, args.key_map, args.signature_scheme, rot_hint, sandbox_file, signature_file], capture_output=True, text=True)
            if (result.returncode):
                print("Gen4 SBI Composer: utility failure - ", result.stderr)
                exit(1)
            print(result.stdout)
            with open(signature_file, 'rb') as f:
                signature = f.read()
        if (len(signature) > pad_len):
            print("Gen4 SBI Composer: signature for '", rot_hint, "' is", len(signature),
                  "bytes, exceeds the", pad_len, "byte slot - wrong key type/variant for this hint?")
            exit(1)
        padding_len = (pad_len - len(signature))
        if (padding_len):
            signature += bytearray(b'\x00' * padding_len)
        return signature

    # Prepare MFG/FLD RSA Signatures if needed, add/place padding if needed
    mfg_signature = sign_and_pad(args.mfg_rot, 512)
    fld_signature = sign_and_pad(args.fld_rot, 512)

    # Hybrid PQC mode: a single ML-DSA signature, over the same
    # Authenticated Header + Payload region as the RSA signature(s), signed
    # with whichever *_pqc_rot was supplied (only one is ever populated for
    # a given image, matching how only one of mfg_rot/fld_rot is real).
    # Either side may reference an ML-DSA-44/65/87 key; whichever is used,
    # its real signature is zero-padded up to the fixed MLDSA_SIG_MAX_LEN
    # slot (see the comment above that constant's definition).
    is_hybrid_pqc = bool(args.mfg_pqc_rot) or bool(args.fld_pqc_rot)
    if (is_hybrid_pqc):
        pqc_rot_hint = args.mfg_pqc_rot if args.mfg_pqc_rot else args.fld_pqc_rot
        pqc_signature = sign_and_pad(pqc_rot_hint, MLDSA_SIG_MAX_LEN)

    # Compose Trailer according to requested Eligibility and Actions
    if ('MODE_UNSECURE' == args.eligibility) and ('NO_ACTION' == args.action):
        fmt = '<' + str(len(fld_signature)) + 's' + 'I'
        sbi_trailer = struct.pack(fmt, fld_signature, int(crc, 16))
    else:
        if (is_hybrid_pqc):
            fmt = '<' + str(len(fld_signature)) + 's' + 'I' + str(len(mfg_signature)) + 's' + str(len(pqc_signature)) + 's'
            sbi_trailer = struct.pack(fmt, fld_signature, int(crc, 16), mfg_signature, pqc_signature)
        else:
            fmt = '<' + str(len(fld_signature)) + 's' + 'I' + str(len(mfg_signature)) + 's'
            sbi_trailer = struct.pack(fmt, fld_signature, int(crc, 16), mfg_signature)

    print("Gen4 SBI Composer: sbi_trailer - ready")

    if os.path.exists(sandbox_file):
        os.remove(sandbox_file)

    if os.path.exists(signature_file):
        os.remove(signature_file)

    return sbi_trailer



def compose_sbi(args):

    sbi_payload = create_sbi_payload(args)
    sbi_auth_hdr = create_sbi_auth_hdr(args, sbi_payload)
    sbi_unauth_hdr = create_sbi_unauth_hdr(args, sbi_auth_hdr + sbi_payload)
    sbi_trailer = create_sbi_trailer(args, sbi_auth_hdr + sbi_payload)
    sbi = sbi_unauth_hdr + sbi_auth_hdr + sbi_payload + sbi_trailer

    return sbi



def main():
    '''
    This utility creates Gen4 SBI Files
        - Unsecured Mode
        - Manufacture Secured Mode
        - Field Secured Mode
    '''

    print("Gen4 SBI Composer: started")

    # Parse command line arguments
    args = prepare_arguments()

    # Do some initial arguments check
    if (not args.eligibility) or (not args.action) or (not args.blob) or (not args.output) or (not args.build_dir) or (not args.crc_calculator):
        print("Gen4 SBI Composer: missing arguments, use '-h' for options")
        exit(1)

    if (not os.path.exists(args.crc_calculator)):
        print("Gen4 SBI Composer: crc calculator utility was not found by specified path - ", args.crc_calculator)
        exit(1)

    if os.path.exists(args.output):
        os.remove(args.output)

    # Compose the Gen4 SBI File
    sbi = compose_sbi(args)

    # Save the Gen4 SBI File
    save_to_file(sbi, args.output)

    if ((1024 < len(sbi)) and (os.path.exists(args.output))):
        print("Gen4 SBI Composer: completed")
    else:
        print("Gen4 SBI Composer: failed")
        exit(1)



if __name__ == '__main__':
    main()
