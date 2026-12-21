#!/usr/bin/env python3
#
# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

"""
Validate antenna gain YAML file and output results.
"""
import argparse
import os.path as op
import site
import sys

# Update sys.path to find yaml module
site.addsitedir(op.dirname(op.realpath(__file__)))

import yaml  # pylint: disable=wrong-import-position

FW_MAP_YAML = 'src/tools/build/rename_fw_cfg.yaml'
CHECKER_VERSION = 'v1.3'
DASHLINE = '-' * 15
MAXGAIN = 31.75
MINGAIN = -32.0
# This is a disclaimer banner as required by the customer.
DISCLAIMER = [
    '# Platform specific 6GHz antenna gain data',
    '# This file is to be used for 6GHz AP TPE handling usage only'
]


class AntgainChecker:
    """
    Validate antenna gain YAML file.
    """

    tests = {1: 'Validate YAML filename: format, chipID and program name',
             2: 'Validate file header content',
             3: 'Validate AntGain data for all subbands',
             4: 'Validate no trailing whitespaces',
             5: 'Validate disclaimer banner'
             }

    def __init__(self):
        """ Class constructor, and parses user input. """

        self._info = {}
        self._errors = {}

        self._testcases = {
            'filename': {
                'name': 'File name',
                'description': 'Validate YAML filename: format, '
                               'chipID and program name.',
                'results': []
            },
            'header': {
                'name': 'Header content',
                'description': 'Validate file header content.',
                'results': []
            },
            'ag_data': {
                'name': 'Antenna gain data',
                'description': 'Validate AntGain data for all subbands',
                'results': []
            },
            'whitespaces': {
                'name': 'Trailing whitespaces',
                'description': 'Validate no trailing whitespaces',
                'results': []
            },
            'disclaimer': {
                'name': 'Disclaimer banner',
                'description': 'Validate disclaimer banner',
                'results': []
            }
        }

    def get_yaml(self, yamlfile):
        """ Load file for processing and check for trailing whitespace. """

        with open(yamlfile, encoding='utf-8') as fi:
            self._info['ag_data'] = yaml.load(fi, Loader=yaml.SafeLoader)

            self.validate_whitespace(fi)

            self.validate_disclaimer(fi)

    def get_program_from_platform_variant(self, mapping):
        """
        Search for the specified platform in the mapping dictionary. If found,
        check if there is a list of SKUs associated with it. If such a list
        exists and there is a match with the program variant, return the
        program dictionary. Otherwise, return None.
        """

        skus = ''
        program = mapping.get(self._info['platform'])
        if program is not None:
            for k1 in program:
                for k2 in program[k1]:
                    if k2 == 'skus':
                        skus = program[k1][k2]

        if skus:
            for sku in skus[0].split(','):
                if sku.strip() == self._info['variant'].upper():
                    return program
        return None

    def validate_filename_prog(self, errors, fw_map):
        """
        Construct <platform>-<variant> program name, and validate it
        in master list rename_fw_cfg.yaml.
        """

        if self._info['variant']:
            program_name = (
                self._info['platform'] + '-' +
                self._info['variant'].upper())
        else:
            program_name = self._info['platform']

        with open(fw_map, encoding='utf-8') as fi:
            map_yaml = yaml.load(fi, Loader=yaml.SafeLoader)

        # Search rename_fw_cfg_yaml for chipID and program name.
        mapping = map_yaml['path_name_mapping']['olympic']
        program = mapping.get(program_name)

        if program is None:
            # Look up program (platform + variant) separately in case this is a
            # branch that uses a skus list
            program = self.get_program_from_platform_variant(mapping)

            # Log the error if program is still not found.
            if program is None:
                errors.append('chipID/program not found in rename_fw_cfg.yaml')
                return

        chipid = list(program.keys())[0]
        if chipid[:len(self._info['chipid'])] != self._info['chipid']:
            errors.append('different chipID than in rename_fw_cfg.yaml')

    def update_results(self, test_case, results):
        """
        Update results of specified test case.
        """

        self._testcases[test_case]['results'] = results

    def validate_filename(self, yamlfile, skip_program, fw_map):
        """
        Test case: Validate YAML filename format and program name.

        This function does the following:
        - mandatory check for antenna gain YAML filename format
        - optional check for program name against rename_fw_cfg.yaml
        """

        errors = []

        print(f'\nYAML file: {yamlfile}')
        print(DASHLINE * 4)

        # Extract chipID and program portions from filename.
        chip_program = op.basename(yamlfile).split('.')
        seg = chip_program[0].split('_')

        # Validate filename format.
        if (len(chip_program) > 2 or (len(seg) < 2) or
                seg[0] != 'antgain'):
            errors.append(
                f'Invalid filename format: {yamlfile}, '
                'it should be antgain_<chip>.yaml or '
                'antgain_<chip>_<program>.yaml')
        else:
            # Store chipID and program (platform + variant) info.
            self._info['chipid'] = seg[1]
            self._info['platform'] = seg[2] if len(seg) > 2 else ''
            self._info['variant'] = seg[3] if len(seg) > 3 else ''

            if not skip_program:
                self.validate_filename_prog(errors, fw_map)

        if errors:
            self.update_results('filename', ['FAIL'] + errors)
        else:
            if not skip_program:
                self.update_results('filename', ['PASS'])
            else:
                self.update_results('filename',
                                    ['PASS - skip program name check'])

    def validate_header(self):
        """
        Test case: Validate antgain yaml header section

        - all required fields are present
        - no blank fields
        """

        errors = []

        # List of required header parameters and expected values.
        header_params = [
            {'name': 'data_type', 'compare': '6gAntGain'},
            {'name': 'chipid', 'compare': self._info['chipid']},
            {'name': 'project_name', 'compare': ''},
            {'name': 'variant', 'compare': ''},
            {'name': 'revision', 'compare': ''},
            {'name': 'radar', 'compare': ''},
            {'name': 'title', 'compare': ''},
        ]

        header = self._info['ag_data']['6gAntGain_Header']
        revision = header.get('revision')

        for header_param in header_params:
            val = header.get(header_param['name'])

            # For ACCESS, 'radar' is no longer necessary.
            if revision in (2, 3) and \
                    (header_param['name'].lower() == 'radar'
                     and val is None):
                continue

            # For ACCESS, 'variant' has the number of antennas.
            if revision not in (2, 3) and \
                    (header_param['name'].lower() == 'variant'):
                continue

            if val is None or \
                    (header_param['compare'] and
                     str(val).lower() != header_param['compare'].lower()):
                errors.append(f'Invalid {header_param["name"]}: {val}')

        if errors:
            self.update_results('header', ['FAIL'] + errors)
        else:
            self.update_results('header', ['PASS'])

    def check_gain_range(self, args, errors, sbkey, agkey):
        """
        Perform range check on the gain value(s).
        """

        if not isinstance(args, list):
            args = [args]

        for arg in args:
            if not MINGAIN <= arg <= MAXGAIN:
                errors.append(
                    f'Out of range: {arg} in {sbkey}'
                    f': {agkey}')

    def validate_6gantgains(self):
        """
        Test case: Validate 6GHz antenna gains data section

        - checks required fields are present for all subbands
        - no blank fields
        - gain values are within allowable range
        """

        errors = []

        header = self._info['ag_data']['6gAntGain_Header']
        revision = header.get('revision')

        # List of dictionary keys representing all subbands.
        if revision == 3:
            sbkeys = ['subband_unii5', 'subband_unii6', 'subband_unii7']
        else:
            sbkeys = [
                'subband_unii5_1', 'subband_unii5_2', 'subband_unii5_3',
                'subband_unii6', 'subband_unii7', 'subband_unii8'
            ]

        # List of antenna gain keys for each subband.
        agkeys = ['wf', 'calc_corr', 'calc_uncorr']

        # Check the presence of required subband and antgain keys,
        # as well as the values.  Furthermore, verify that the values
        # are within the allowable range.
        antgains = self._info['ag_data'].get('6gAntGains')
        if antgains is not None:
            for sbkey in sbkeys:
                antgain = antgains.get(sbkey)
                if antgain is None:
                    errors.append(f'Missing subband dictionary: {sbkey}')
                    continue

                for agkey in agkeys:
                    args = antgain.get(agkey)
                    if args is None:
                        errors.append(
                            f'Missing antgain param: {agkey} in {sbkey} '
                            'dictionary')
                        continue

                    self.check_gain_range(args, errors, sbkey, agkey)
        else:
            errors.append('Missing key: 6gAntGains')

        if errors:
            self.update_results('ag_data', ['FAIL'] + errors)
        else:
            self.update_results('ag_data', ['PASS'])

    def validate_whitespace(self, fi):
        """
        Test case: Validate no trailing whitespaces.
        """

        errors = []

        fi.seek(0)
        for line_num, line in enumerate(fi, start=1):
            if line.rstrip() + '\n' != line:
                errors.append(
                    f'Trailing whitespaces found in line {line_num}.')

        if errors:
            self.update_results('whitespaces', ['FAIL'] + errors)
        else:
            self.update_results('whitespaces', ['PASS'])

    def validate_disclaimer(self, fi):
        """
        Test case: Presence of required disclaimer banner
        """

        fi.seek(0)
        if '\n'.join(DISCLAIMER) in fi.read():
            self.update_results('disclaimer', ['PASS'])
        else:
            self.update_results(
                'disclaimer', ['FAIL'] + ['Missing required disclaimer'])

    def report(self):
        """ Dump results from testing. """

        for idx, (_, test) in enumerate(self._testcases.items(), start=1):
            if test:
                print(f'Test {idx}: {test["name"]}')
                print(f'- Description: {test["description"]}')
                print('- Result:', end=' ')
                print('\n\t'.join(test["results"]) + '\n')


def main():
    """ Main entry point for standalone use. """

    print(f'Antenna Gain YAML Checker version: {CHECKER_VERSION}')

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        '-m', '--fw_map', default=FW_MAP_YAML,
        help='fw map yaml')
    parser.add_argument(
        '-s', '--skip_program', action='store_true',
        help='skip verifying program name in filename against fw_map file')
    parser.add_argument(
        '-y', '--yamldir', default='',
        help='specify yaml config files directory')
    parser.add_argument(
        'yamlfiles', nargs='+',
        help='antenna gain yaml filenames')

    args = parser.parse_args()

    checker = AntgainChecker()
    for yamlfile in args.yamlfiles:
        yamlfile = op.join(args.yamldir, yamlfile)
        checker.get_yaml(yamlfile)
        checker.validate_filename(yamlfile, args.skip_program, args.fw_map)
        checker.validate_header()
        checker.validate_6gantgains()
        checker.report()


if __name__ == '__main__':
    sys.exit(main())

# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=79:cc=+1
