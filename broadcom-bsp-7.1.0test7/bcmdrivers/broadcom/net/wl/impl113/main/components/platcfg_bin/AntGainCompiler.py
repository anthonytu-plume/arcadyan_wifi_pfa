#!/usr/bin/env python3
#
# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

"""
Process antenna gain YAML source file, and compile
the contents into binary format for download.

Before compiling, we should first use antgain_checker.py on
the YAML source file, ensuring the expected fields and format are
present.
"""

import argparse
import datetime
import os.path as op
import site
import struct
import sys

# Update sys.path to find yaml module
site.addsitedir(op.dirname(op.realpath(__file__)))

import yaml  # pylint: disable=wrong-import-position

COMPILER_VERSION = 'v1.3'

# Rev 1 2x2 with all the subbands (6)
ANTGAIN_REV1 = 1
# Rev 2 to support 4x4
ANTGAIN_REV2 = 2
# Rev 3 to only UNII5/6/7 bands
ANTGAIN_REV3 = 3

ANTGAIN_BIN_FORMAT_V2 = 2
ANTGAIN_BIN_FORMAT_V3 = 3

ANTGAIN_TLV_6G_VALUES = 0
ANTGAIN_TLV_EOF = 1

ANTGAIN_NUM_SUBBANDS = 6
# For ANTGAIN_ACCESS_REV3
ANTGAIN_NUM_SUBBANDS_FOR_REV3 = 3


def check_antyaml(ant_header, antgains):
    """ Sanity check antenna gain yaml. """

    revision = ant_header['revision']
    for key, value in ant_header.items():
        # For ACCESS, variant in header means the number of antennas.
        # So empty isn't allowed.
        if key == 'variant' and revision not in (
                ANTGAIN_REV2, ANTGAIN_REV3):
            continue  # allow empty field SKU-less platforms

        if value is None:
            raise ValueError(f"""
               Antenna gain header param cannot be empty. {ant_header}
               """)

    if ant_header['data_type'] != '6gAntGain':
        raise ValueError(f'Wrong data type: {ant_header["data_type"]}')

    # check revision to decide bin format.
    if revision not in (
            ANTGAIN_REV1, ANTGAIN_REV2, ANTGAIN_REV3):
        raise ValueError(f'Unsupported revision {revision}')

    # check variant for the number of antennas
    if revision in (ANTGAIN_REV2, ANTGAIN_REV3):
        num_ants = ant_header['variant']
        if num_ants not in (2, 3, 4):
            raise ValueError(f'Wrong revision for ACCESS {num_ants}')

    if revision == ANTGAIN_REV3:
        num_subbands = ANTGAIN_NUM_SUBBANDS_FOR_REV3
    else:
        num_subbands = ANTGAIN_NUM_SUBBANDS

    if len(antgains) != num_subbands:
        raise ValueError('Number of AntGains should be {num_subbands}.')


def proc_antyaml(antgains, subbands, outputbin, version, revision, ants):
    """ Process antenna gain yaml items and fill output binary. """

    # List of keys for mandatory dictionaries in antenna gain
    # YAML and subbands YAML files.
    if revision == ANTGAIN_REV3:
        sbkeys = ['subband_unii5', 'subband_unii6', 'subband_unii7']
    else:
        sbkeys = [
            'subband_unii5_1', 'subband_unii5_2', 'subband_unii5_3',
            'subband_unii6', 'subband_unii7', 'subband_unii8'
        ]

    for sbkey in sbkeys:
        antgain = antgains[sbkey]
        subband = subbands[sbkey]

        ag_vals = antgain['wf']
        calc_corr = antgain['calc_corr']
        calc_uncorr = antgain['calc_uncorr']
        start_freq = subband['start_freq']
        end_freq = subband['end_freq']

        if version == ANTGAIN_BIN_FORMAT_V3:
            # Scale ant gain 100x to avoid float.
            conv_corr = [int(calc_cor * 100) for calc_cor in calc_corr]
            conv_uncorr = [
                int(calc_uncor * 100) for calc_uncor in calc_uncorr]
            # Set tlv data length.
            tlv_len = 4 + ants * 2 + (ants - 1) * 2 * 2
        else:
            # Scale ant gain 100x to avoid float.
            conv_corr = int(calc_corr * 100)
            conv_uncorr = int(calc_uncorr * 100)
            # Set tlv data length.
            tlv_len = 12

        # Scale ant gain 100x to avoid float.
        conv_ag = [int(ag_val * 100) for ag_val in ag_vals]

        # Pack data into TLV in little endian byte order.
        outputbin += struct.pack('< H', ANTGAIN_TLV_6G_VALUES)
        outputbin += struct.pack('< H', tlv_len)
        outputbin += struct.pack('< H', start_freq)
        outputbin += struct.pack('< H', end_freq)

        if version == ANTGAIN_BIN_FORMAT_V3:
            outputbin += struct.pack(
                '< {}h'.format(len(conv_corr)), *conv_corr)
            outputbin += struct.pack(
                '< {}h'.format(len(conv_uncorr)), *conv_uncorr)
            outputbin += struct.pack(
                '< {}h'.format(len(conv_ag)), *conv_ag)
        else:
            outputbin += struct.pack('< h', conv_corr)
            outputbin += struct.pack('< h', conv_uncorr)
            outputbin += struct.pack('< 2h', *conv_ag)

    return outputbin


def main():
    """ Main entry point for standalone use. """

    print(f'Antenna Gain Compiler version: {COMPILER_VERSION}\n')

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        '-o', '--outputfile', default='dev/stdout',
        help='output bin filename')
    parser.add_argument(
        '-y', '--yamldir', default='',
        help='specify yaml config files directory YAMLDIR')
    parser.add_argument(
        'ant_yaml',
        help='antenna gain yaml filename')
    parser.add_argument(
        'subband_yaml',
        help='6g subband yaml filename')

    args = parser.parse_args()

    # Set input file path.
    if args.yamldir:
        antyaml_path = op.join(args.yamldir, args.ant_yaml)
        subbandyaml_path = op.join(args.yamldir, args.subband_yaml)
    else:
        antyaml_path = args.ant_yaml
        subbandyaml_path = args.subband_yaml

    print(f'YAML files: {antyaml_path}, {subbandyaml_path}')

    # Open input files.
    with open(antyaml_path, encoding='utf-8') as fi:
        ant_data = yaml.load(fi, Loader=yaml.SafeLoader)
        ant_header = ant_data['6gAntGain_Header']
        antgains = ant_data['6gAntGains']
        check_antyaml(ant_header, antgains)

    with open(subbandyaml_path, encoding='utf-8') as fi:
        subband_data = yaml.load(fi, Loader=yaml.SafeLoader)
        subbands = subband_data['6gAntGainSubbands']
        revision = ant_header['revision']

        if revision == ANTGAIN_REV3:
            num_subbands = ANTGAIN_NUM_SUBBANDS_FOR_REV3
        else:
            num_subbands = ANTGAIN_NUM_SUBBANDS

        if len(subbands) != num_subbands:
            raise ValueError(f"""
                Number of subbands should be {ANTGAIN_NUM_SUBBANDS}.
                """)

    # Prepare output binary header.
    # MOBILITY uses revision as 1 and uses format as 2.
    # ACCESS uses revision as 2 and use format as 3.
    if revision == ANTGAIN_REV1:
        bin_format_version = ANTGAIN_BIN_FORMAT_V2
        ants = 2
    else:
        bin_format_version = ANTGAIN_BIN_FORMAT_V3
        # For ACCESS, variant in header means the number of antennas.
        ants = ant_header['variant']

    flags = 0
    binary = b''
    binary += struct.pack('< 4s', b'ATGN')
    binary += struct.pack('< H', bin_format_version)
    binary += struct.pack('< H', flags)
    binary += struct.pack('< 63s', ant_header['title'].encode())
    binary += struct.pack('< 1s', b'\0')
    binary += struct.pack('< 63s', datetime.datetime.today().strftime(
                          '%Y-%m-%d %H:%M:%S').encode())
    binary += struct.pack('< 1s', b'\0')
    if bin_format_version == ANTGAIN_BIN_FORMAT_V3:
        binary += struct.pack('< H', ants)

    # Process yaml and construct output binary.
    binary = proc_antyaml(
        antgains, subbands, binary, bin_format_version, revision, ants)

    # Append zero-length EOF TLV for efficient parsing.
    binary += struct.pack('< H', ANTGAIN_TLV_EOF)
    binary += struct.pack('< H', 0)

    # Write to output file.
    with open(args.outputfile, mode='wb') as fo:
        fo.write(binary)

    print(f'Compiled binary: {args.outputfile}')


if __name__ == '__main__':
    sys.exit(main())

# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=79:cc=+1
