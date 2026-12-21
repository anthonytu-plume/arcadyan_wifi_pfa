#!/usr/bin/env python3
#
# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

"""
Dump contents from Platform Config blob file.
"""

import argparse
import sys

from dump_antgain_lib import AntgainParser


def dump_platcfg(obj, indent):
    """ Recursively dump text of platcfg segment (e.g. antgain) dictionary.

    Arguments:
    obj    -- Object to dump
    indent -- Indent for dictionary elements
    Returns list of lines, representing given object
    """
    ret = []
    if isinstance(obj, dict):
        for k, v in obj.items():
            vd = dump_platcfg(v, indent)
            if len(vd) <= 1:
                ret.append('%s: %s' % (k, vd[0] if vd else ''))
            else:
                ret.append('%s:' % k)
                ret += [indent * ' ' + x for x in vd]
    elif isinstance(obj, list):
        if any(isinstance(e, (dict, list)) for e in obj):
            ret += sum([dump_platcfg(e, indent) for e in obj], [])
        else:
            ret.append(' '.join(dump_platcfg(e, indent)[0] for e in obj))
    else:
        ret.append(str(obj))
    return ret


def main():
    """ Serve as main entry point for standalone use. """

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        '-o', '--outputfile', default='/dev/stdout',
        help='dump output filename')
    parser.add_argument(
        'plcfg_blob',
        help='platform config blob filename')

    args = parser.parse_args()
    filename = args.plcfg_blob

    with open(filename, 'rb') as fi:
        blob_data = fi.read()

    antgain_parser = AntgainParser(blob_data)
    antgain = antgain_parser.antgain
    dump = f'\nAntenna Gain blob Parser {AntgainParser.VERSION}\n'
    dump += '\n'.join(dump_platcfg(antgain, indent=2))
    dump += '\n'

    # Call next parser here

    with open(args.outputfile, mode='w', encoding='utf-8') as fo:
        fo.write(dump)


if __name__ == '__main__':
    sys.exit(main())

# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=79:cc=+1
