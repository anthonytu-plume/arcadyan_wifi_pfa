#!/usr/bin/env python3
"""
Process an epivers.h header file and print relevant values.

EXAMPLES:

Dump version data for a specified file:

    %(prog)s epivers.h

Use the data in a shell script:

    eval $(%(prog)s -DWLTEST epivers.h)
    echo $EPI_VERSION_STR

All epivers.h in the same build should have the same data so
dump the first one found:

    %(prog)s $(find build -name epivers.h -print -quit)
"""

# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary>>

import argparse
import hashlib
import os
import os.path as op
import subprocess
import sys
import tempfile

LB, RB = '{', '}'

C_PROG_TEMPLATE = r"""
#include <stdio.h>
#include "{header}"
#define _PASTE(a, b) a##b
#define PASTE(a, b) _PASTE(a, b)
int
main(void)
{lb}
    (void)printf("EPI_MAJOR_VERSION=%u\n", EPI_MAJOR_VERSION);
    (void)printf("EPI_MINOR_VERSION=%u\n", EPI_MINOR_VERSION);
    (void)printf("EPI_RC_NUMBER=%u\n", EPI_RC_NUMBER);
    (void)printf("EPI_INCREMENTAL_NUMBER=%u\n", EPI_INCREMENTAL_NUMBER);
    (void)printf("EPI_VERSION=\"%u, %u, %u, %u\"\n", EPI_VERSION);
    (void)printf("EPI_VERSION_NUM=%p\n", EPI_VERSION_NUM);
#if defined(EPI_UNIQUE_NUM)
    (void)printf("EPI_UNIQUE_NUM=%p\n", EPI_UNIQUE_NUM);
#endif
    (void)printf("%s_VERSION_STR=\"%s\"\n", "EPI", PASTE(EPI, _VERSION_STR));
#if defined(ROUTER_MAJOR_VERSION)
    (void)printf("ROUTER_MAJOR_VERSION=%u\n", ROUTER_MAJOR_VERSION);
    (void)printf("ROUTER_MINOR_VERSION=%u\n", ROUTER_MINOR_VERSION);
    (void)printf("ROUTER_RC_NUMBER=%u\n", ROUTER_RC_NUMBER);
    (void)printf("ROUTER_INCREMENTAL_NUMBER=%u\n", ROUTER_INCREMENTAL_NUMBER);
    (void)printf("ROUTER_BUILD_NUMBER=%u\n", ROUTER_BUILD_NUMBER);
    (void)printf("ROUTER_VERSION=\"%u, %u, %u, %u\"\n", ROUTER_VERSION);
    (void)printf("ROUTER_VERSION_NUM=%p\n", ROUTER_VERSION_NUM);
    (void)printf("%s_VERSION_STR=\"%s\"\n", "ROUTER", PASTE(ROUTER, _VERSION_STR));
    (void)printf("%s_PACKAGE_VERSION=\"%s\"\n", "ROUTER", PASTE(ROUTER, _VERSION_STR));
#endif
    return 0;
{rb}
"""


def main():
    """Entry point for standalone use."""

    parser = argparse.ArgumentParser(
        epilog=__doc__.strip(),
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument(
        '-D', '--dflag', default=[], action='append',
        metavar='OPT',
        help="compiler -D options (may be repeated)")
    parser.add_argument(
        '--hash', action='store_true',
        help="print only a hash of the data")
    parser.add_argument(
        'header', nargs='?',
        help="epivers.h file, or '-' to read from stdin")
    opts = parser.parse_args()

    dflags = [f'-D{d}' for d in opts.dflag]

    with tempfile.TemporaryDirectory(prefix=f'{op.basename(__file__)}.') as tmp_dir:
        tmp_base = op.join(tmp_dir, 'epidump')
        hdr = opts.header
        if (hdr or '-') == '-':
            hdr = f'{tmp_base}.h'
            with open(hdr, mode='w', encoding='utf-8') as f:
                f.write(sys.stdin.read())
        exe = f'{tmp_base}.exe'

        ccmd = ['cc', '-o', exe, '-xc'] + dflags + ['-']
        c_prog = C_PROG_TEMPLATE.format(header=hdr, lb=LB, rb=RB)
        subprocess.run(ccmd, check=True, input=c_prog, encoding='utf-8')
        if opts.hash:
            proc = subprocess.run([exe], check=True, stdout=subprocess.PIPE, encoding='utf-8')
            print(hashlib.sha1(proc.stdout.encode()).hexdigest())
        else:
            subprocess.run([exe], check=True)


if __name__ == '__main__':
    main()

# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# fill-column: 100
# End:
#
# vim: sw=4:et:tw=100:cc=+1
