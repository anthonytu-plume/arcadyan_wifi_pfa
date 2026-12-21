#!/usr/bin/env python3
# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
#
"""
Write a header file containing a git hash and print that hash to stdout.

The header is not updated if it already exists with identical contents.
"""

import argparse
import logging
import os
import os.path as op
import subprocess
import sys

import epishared

HEADER = 'epicustomvers.h'

EPICUSTOMVER_H_TEMPLATE = """
#ifndef _{name}_
#define _{name}_
#undef EPI_CUSTOM_VERS
#define EPI_CUSTOM_VERS "[{custom_ver}]"
#endif /* _{name}_ */
"""


def main():
    """Conventional entry point for command line use."""

    # Option parsing.
    parser = argparse.ArgumentParser(
        epilog=__doc__.strip(),
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser_verbosity = parser.add_mutually_exclusive_group()
    parser.add_argument(
        '-f', '--force', action='count', default=0,
        help='force header file update')
    parser_verbosity.add_argument(
        '-q', '--quiet', action='count', default=0,
        help='decrement verbosity')
    parser.add_argument(
        '-w', '--workspace-base',
        default=op.dirname(op.normpath(__file__)),
        metavar='BASEDIR',
        help='path to base dir of checkout')
    parser_verbosity.add_argument(
        '-V', '--verbosity', action='count',
        default=int(os.getenv('EPIVERS_VERBOSITY') or '1'),
        help='print more detailed output')
    parser.add_argument(
        'header',
        default=HEADER,
        nargs='?',
        help='path to generated header file')
    opts = parser.parse_args()

    # Configure logging according to verbosity level.
    loglevel = logging.WARNING - ((opts.verbosity - opts.quiet) * 10)
    logging.basicConfig(format=f'{epishared.PROG}: %(message)s', level=loglevel)

    cmd = ['git', 'describe', '--always']
    if epishared.find_up(op.dirname(op.normpath(__file__)), ['.svn', '.wlbase']):
        cmd.append('--dirty')
    proc = subprocess.run(cmd, capture_output=True, check=False, encoding='utf-8')
    if loglevel > 1:
        sys.stderr.write(proc.stderr)

    # It's not an error if no git context is found.
    if proc.returncode:
        return 0

    # When git context is found, generate a header describing it.
    custom_ver = proc.stdout.strip()
    contents_new = EPICUSTOMVER_H_TEMPLATE.lstrip().format(
        custom_ver=custom_ver,
        name=op.basename(opts.header).replace('.', '_'),
    )

    try:
        with open(opts.header, encoding='utf-8') as f:
            contents_old = f.read()
    except FileNotFoundError:
        contents_old = None

    if opts.force or contents_new != contents_old:
        with open(opts.header, mode='w', encoding='utf-8') as f:
            f.write(contents_new)
        print(epishared.CMDLINE)
        logging.warning('created %s from git', opts.header)

    print(f'git hash is "{custom_ver}"')
    return 0


if __name__ == '__main__':
    sys.exit(main())

# Local Variables:
# mode: Python
# fill-column: 100
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=100:cc=+1
