# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

""" This helper module contains common functions used by dump modules. """

import os.path as op
import struct


def blob_unpack(blob, offset, fmt):
    """
    Unpack binary data blob at offset using specified format, advance
    offset by data length and return data and new offset to caller.

    Parameters:
        blob:    binary data blob
        offset:  starting position at which to unpack
        fmt:     format (as per struct module) of binary data, does not contain
                  little endian mark
    Returns:
        unpacked contents
        updated offset
    """

    fmt = ('< ') + fmt
    format_len = struct.calcsize(fmt)
    error_if(
        (offset + format_len) > len(blob),
        'Invalid platcfg file structure (file too short)')
    ret = struct.unpack_from(fmt, blob, offset)
    new_offset = offset + format_len
    return ret[0], new_offset


def error_if(condition, errmsg):
    """ If given condition met - print given error message and exit. """

    if not condition:
        return
    raise RuntimeError('%s: Error: %s' % (op.basename(__file__), errmsg))


def str_strip(s):
    """ Return given string with trailing zeroes (if any) removed. """

    return s.rstrip('\x00')


# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=79:cc=+1
