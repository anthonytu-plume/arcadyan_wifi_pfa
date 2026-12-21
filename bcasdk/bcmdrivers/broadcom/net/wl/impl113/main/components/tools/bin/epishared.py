"""
Code shared between svn and git epivers.h gen scripts.
"""

# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
#

import argparse
import json
import logging
import os
import os.path as op
import sys
import tempfile
import time

NOW = time.time()

CORP = 'Broadcom'
COPYRIGHT_STR = f'Copyright (C) {time.gmtime(NOW).tm_year}, {CORP}.'
IPTAG_STR = f'<<{CORP}-WL-IPTag/Dual:>>'

PROG = op.basename(sys.argv[0])
CMDLINE = PROG + ' ' + ' '.join(sys.argv[1:])

MAX_VERSION_LEN = 72

INCLUDE_GUARD_HEADER = """
#ifndef _{guard}_
#define _{guard}_

"""

INCLUDE_GUARD_FOOTER = """
#endif /* _{guard}_ */
"""

# The copyright is spelled out because this header is generated
# post-mogrification with no opportunity for copyright expansion.
BANNER_TEMPLATE = """
/*
 * {copyright}
 *
 *      Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed to you
 * under the terms of the GNU General Public License version 2 (the "GPL"),
 * available at http://www.broadcom.com/licenses/GPLv2.php, with the
 * following added to such license:
 *
 *      As a special exception, the copyright holders of this software give you
 * permission to link this software with independent modules, and to copy and
 * distribute the resulting executable under terms of your choice, provided that
 * you also meet, for each linked independent module, the terms and conditions of
 * the license of that module.  An independent module is a module which is not
 * derived from this software.  The special exception does not apply to any
 * modifications of the software.
 *
 *
 * {iptag}
 *
 * + {cmdline}
 *
 * FILE-CSTYLED
 *
 */

"""

WLAN_CONTENTS_TEMPLATE = """
/* TAG={wl_tag} */

#define EPI_MAJOR_VERSION\t{epi_major_version}u

#define EPI_MINOR_VERSION\t{epi_minor_version}u

#define EPI_RC_NUMBER\t\t{epi_rc_number}u

#define EPI_INCREMENTAL_NUMBER\t{epi_incremental_number}u

#define EPI_VERSION\t\t{epi_version}

#define EPI_VERSION_NUM\t\t{epi_version_num}u

#define EPI_UNIQUE_NUM\t\t{epi_unique_num}u

#define EPI_VERSION_DEV\t\t{epi_version_dev}
"""

CUSTOM_VERS_TEMPLATE = """
#define EPI_CUSTOM_VERS\t\t""
#if defined __has_include
#if __has_include ("epicustomvers.h")
#include "epicustomvers.h"
#endif
#endif /* EPI_CUSTOM_VERS */
"""

BSP_PATCH_TEMPLATE = """
#define EPI_BSP_PATCH\t\t""
#if defined __has_include
#if __has_include ("epibsppatch.h")
#include "epibsppatch.h"
#endif
#endif /* EPI_BSP_PATCH */
"""

ACCESS_DRIVER_TEMPLATE = """
/* Driver Version String, ASCII, 32 chars max */
#ifdef BCMINTERNAL
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} BCMINT{extver})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#else
#if defined(WLTEST) && defined(BCMDBG)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} WLTEST BCMDBG{extver})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(WLTEST)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} WLTEST{extver})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(BCMDBG)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} BCMDBG{extver})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#else
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state}{extver})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#endif
#endif /* BCMINTERNAL */
"""  # nopep8 (E501 line too long)

MOBILITY_DRIVER_TEMPLATE = """
/* Driver Version String, ASCII, 32 chars max */
#if defined(WLTEST)
#define EPI_VERSION_STR\t\t"{epi_compound}{extver} ({scm_state} WLTEST)"
#elif (defined(BCMDBG_ASSERT) && \\
\t!defined(BCMDBG_ASSERT_DISABLED) && \\
\t!defined(ASSERT_FP_DISABLE))
#define EPI_VERSION_STR\t\t"{epi_compound}{extver} ({scm_state} ASSRT)"
#else
#define EPI_VERSION_STR\t\t"{epi_compound}{extver} ({scm_state})"
#endif
"""

COEX_CONTENTS_TEMPLATE = """
/* Macros for coex firmware. */
#define CXFW_MAJOR_VERSION\t{epi_major_version}u

#define CXFW_MINOR_VERSION\t{epi_minor_version}u

#define CXFW_RC_NUMBER\t\t{epi_rc_number}u

#define CXFW_INCREMENTAL_NUMBER\t{epi_incremental_number}u

#define CXFW_VERSION\t\t{epi_version}

#define CXFW_VERSION_NUM\t{epi_version_num}u

#define CXFW_UNIQUE_NUM\t\t{epi_unique_num}u

/* COEX Firmware Version String, ASCII */
#define CXFW_VERSION_STR\t"{epi_compound}{extver} ({scm_state})"
"""

ROUTER_TEMPLATE = """
#define ROUTER_MAJOR_VERSION\t\t{router_major_version}

#define ROUTER_MINOR_VERSION\t\t{router_minor_version}

#define ROUTER_RC_NUMBER\t\t{router_rc_number}

#define ROUTER_INCREMENTAL_NUMBER\t{router_incremental_number}

#define ROUTER_BUILD_NUMBER\t\t0

#define ROUTER_VERSION\t\t\t{router_version}

#define ROUTER_VERSION_NUM\t\t{router_version_num}

/* Version String, ASCII, 32 chars max */
#ifdef BCMINTERNAL
#define ROUTER_VERSION_STR\t\t"{router_compound} (BCM INTERNAL)"
#else
#define ROUTER_VERSION_STR\t\t"{router_compound}"
#endif

#define ROUTER_PACKAGE_VERSION\t\t{router_compound}
"""


class LogMsg():
    """An extensible log message."""

    def __init__(self, text=None):
        self.message = [text] if text else []

    def __str__(self):
        return ' '.join(self.message)

    __repr__ = __str__  # for debugging convenience

    def add(self, text):
        """Extend the message."""
        self.message.append(text)


class TagInfo():
    """Extract information from trunk/branch/tag string."""

    def __init__(self, tag):
        self.tag = tag

        if self.tag in ('trunk', 'main'):
            # Can't derive branch/tag version data from ToT so use time instead.
            if int(os.getenv('BINCMP') or '0'):
                # Normalize to the epoch for stability in binary comparisons.
                gmt = time.gmtime(0.0)
            else:
                gmt = time.gmtime(NOW)
            self.epi_compound = time.strftime('%Y.%m.%d', gmt)
            self.rtr_compound = self.epi_compound + '.0'
            self.epi_major_version = int(gmt.tm_year)
            self.epi_minor_version = int(gmt.tm_mon)
            self.epi_rc_number = int(gmt.tm_mday)
            self.epi_incremental_number = 0
            self.epi_version = f'{gmt.tm_year}, {gmt.tm_mon}, {gmt.tm_mday}, 0'
        else:
            # First two fields are assumed alphabetic, the rest numerical.
            flds = self.tag.split('_')[2:6]

            self.epi_compound = '.'.join(flds)
            if '_REL_' not in self.tag:
                self.epi_compound += ' (TOB)'
            self.rtr_compound = self.epi_compound
            # Pad with zeroes out to 4 numerical fields.
            while len(flds) < 4:
                flds.append('0')
            self.epi_major_version = int(flds[0])
            self.epi_minor_version = int(flds[1])
            self.epi_rc_number = int(flds[2])
            self.epi_incremental_number = int(flds[3])
            self.epi_version = ', '.join(flds)

    def __str__(self):
        return self.epi_version_dev

    __repr__ = __str__  # for debugging convenience

    @property
    def epi_version_dev(self):
        """Return a decimal string: 'major.minor.rc'."""
        return f'{self.epi_major_version}.{self.epi_minor_version}.{self.epi_rc_number}'

    @property
    def epi_unique_num(self):
        """Return a hex-coded string: '<major><minor><rc><incremental>'.

        May exceed 32 bits.
        """

        return '0x%02x%02x%02x%02x' % (
            self.epi_major_version,
            self.epi_minor_version,
            self.epi_rc_number,
            self.epi_incremental_number)

    @property
    def epi_version_num(self):
        """Return epi_unique_num truncated to 32 bits."""
        return self.epi_unique_num[:10]


def find_up(path, names):
    """Search upward from path looking for one of the named files, in order."""

    path = op.abspath(path)
    names = [names] if isinstance(names, str) else names
    root_ino = os.stat('/').st_ino
    while os.stat(path).st_ino != root_ino:
        for name in names:
            attempt = op.join(path, name)
            if op.exists(attempt):
                logging.debug('%s found in %s', name, path)
                return attempt
        path = op.dirname(path)
    return None


def json_contents(wl_tag, wl_scm_state):
    """Return the collected version data in JSON format."""

    contents = json.dumps({
        'copyright': [COPYRIGHT_STR, IPTAG_STR],
        'incremental': wl_tag.epi_incremental_number,
        'major': wl_tag.epi_major_version,
        'minor': wl_tag.epi_minor_version,
        'rc': wl_tag.epi_rc_number,
        'str': f'{wl_tag.epi_compound} ({wl_scm_state})',
        'version': (wl_tag.epi_major_version, wl_tag.epi_minor_version,
                    wl_tag.epi_rc_number, wl_tag.epi_incremental_number),
        'version_num': int(wl_tag.epi_version_num, base=16),
        'unique_num': int(wl_tag.epi_unique_num, base=16),
    }, indent=4) + '\n'
    return contents


def header_contents(wl_tag, wl_scm_state, coex_tag, coex_scm_state, opts):
    """Return the collected version data in C header file format."""

    # Generate text of the banner from template.
    contents = BANNER_TEMPLATE.lstrip().format(
        copyright=COPYRIGHT_STR,
        iptag=IPTAG_STR,
        cmdline='' if 'EPICMP' in os.environ else CMDLINE)

    contents += INCLUDE_GUARD_HEADER.lstrip().format(guard='epivers_h')

    template = WLAN_CONTENTS_TEMPLATE
    if opts.custom_vers_support:
        template += CUSTOM_VERS_TEMPLATE
    if opts.bsp_patch_support:
        template += BSP_PATCH_TEMPLATE
    if opts.legacy:
        template += ACCESS_DRIVER_TEMPLATE
        extver = f' {opts.extver}' if opts.extver else ''
    else:
        template += MOBILITY_DRIVER_TEMPLATE
        extver = f'.{opts.extver}' if opts.extver else ''

    # Generate wlan section contents from template.
    contents += template.lstrip().format(
        wl_tag=wl_tag.tag,
        epi_major_version=wl_tag.epi_major_version,
        epi_minor_version=wl_tag.epi_minor_version,
        epi_rc_number=wl_tag.epi_rc_number,
        epi_incremental_number=wl_tag.epi_incremental_number,
        epi_version=wl_tag.epi_version,
        epi_version_dev=wl_tag.epi_version_dev,
        epi_version_num=wl_tag.epi_version_num,
        epi_unique_num=wl_tag.epi_unique_num,
        epi_compound=wl_tag.epi_compound,
        scm_state=wl_scm_state,
        extver=extver,
    )

    # Generate coex section contents if applicable.
    if coex_tag:
        contents += COEX_CONTENTS_TEMPLATE.format(
            epi_compound=coex_tag.epi_compound,
            epi_incremental_number=coex_tag.epi_incremental_number,
            epi_major_version=coex_tag.epi_major_version,
            epi_minor_version=coex_tag.epi_minor_version,
            epi_rc_number=coex_tag.epi_rc_number,
            epi_version=coex_tag.epi_version,
            epi_version_num=wl_tag.epi_version_num,
            epi_unique_num=wl_tag.epi_unique_num,
            scm_state=coex_scm_state,
            extver=extver,
        )

    # Additional router data.
    if opts.router_target:
        # This interior include guard is for compatibility with router_version.h.
        contents += '\n/* Router section */'
        contents += INCLUDE_GUARD_HEADER.format(guard='version_h')
        contents += ROUTER_TEMPLATE.lstrip().format(
            router_major_version=wl_tag.epi_major_version,
            router_minor_version=wl_tag.epi_minor_version,
            router_rc_number=wl_tag.epi_rc_number,
            router_incremental_number=wl_tag.epi_incremental_number,
            router_version=wl_tag.epi_version,
            router_version_num=wl_tag.epi_unique_num,
            router_compound=wl_tag.rtr_compound,
        )
        contents += INCLUDE_GUARD_FOOTER.format(guard='version_h')

    contents += INCLUDE_GUARD_FOOTER.format(guard='epivers_h')

    return contents


def parse_args(description):
    """Get command line arguments."""

    class Formatter(argparse.ArgumentDefaultsHelpFormatter,
                    argparse.RawDescriptionHelpFormatter):
        """Print help defaults, do not format description."""

    parser = argparse.ArgumentParser(
        formatter_class=Formatter, description=description)
    parser_verbosity = parser.add_mutually_exclusive_group()
    parser.add_argument(
        '--bsp-patch-support', action='store_true',
        help='provide support for BSP patching')
    parser.add_argument(
        '--chiprev',
        help='chip revision')
    parser.add_argument(
        '--coex-target',
        help='coex firmware target option')
    parser.add_argument(
        '--curdir',
        help='invocation directory (for debugging)')
    parser.add_argument(
        '--custom-vers-support', action='store_true',
        help='provide support for git versioning')
    parser.add_argument(
        '--extra-cmd',
        help='invoke the specified command also')
    # Potentially used by routers via eg "make -C src/include EXTRAVER=ESDK".
    parser.add_argument(
        '--extver', default=os.environ.get('EXTRAVER'),
        help='extra/extended version information')
    parser.add_argument(
        '-f', '--force', action='store_true',
        help='force header file update')
    parser.add_argument(
        '--key-coex-component',
        metavar='PATH',
        help='workspace-relative path to key component for coex data')
    parser.add_argument(
        '-k', '--key-wlan-component',
        metavar='PATH',
        help="workspace path into key component")  # believed mostly obsolete
    parser.add_argument(
        '--legacy', action='store_true',
        help='generate older and/or Access style')
    parser.add_argument(
        '--live', action='store_true',
        help=argparse.SUPPRESS)  # for devel work
    parser_verbosity.add_argument(
        '-q', '--quiet', action='count', default=0,
        help='decrement verbosity')
    # Potentially used by routers via eg "make -C src/include REUSE_VERSION=1".
    parser.add_argument(
        '--reuse-version', default=os.environ.get('REUSE_VERSION'),
        help='if header exists, leave it alone')
    parser.add_argument(
        '-r', '--router-target', action='store_true',
        help='include additional router versioning data')
    parser.add_argument(
        '--tag-override',
        help=argparse.SUPPRESS)  # for devel work
    parser.add_argument(
        '--target',
        help='build target option')
    parser_verbosity.add_argument(
        '-V', '--verbosity', action='count',
        default=int(os.getenv('EPIVERS_VERBOSITY') or '1'),
        help='print more detailed output')
    parser.add_argument(
        '-w', '--workspace-base',
        default=op.dirname(op.normpath(__file__)),
        metavar='BASEDIR',
        help='path to base dir of deps checkout')
    parser.add_argument(
        'header',
        help='path to generated header file')

    # TODO: obsolete options, retained for transitional testing/compatibility, remove.
    parser.add_argument('--key-comp-dir', help=argparse.SUPPRESS)
    parser.add_argument('--key-comp-url', help=argparse.SUPPRESS)
    parser.add_argument('--svn-kw-file', help=argparse.SUPPRESS)
    parser.add_argument('--coex-comp-dir', help=argparse.SUPPRESS)

    opts = parser.parse_args()

    # TODO: transitional backward compatibility, remove.
    if not opts.key_wlan_component and opts.key_comp_dir:
        opts.key_wlan_component = op.abspath(opts.key_comp_dir)
    opts.key_coex_component = opts.key_coex_component or opts.coex_comp_dir

    # Configure logging according to verbosity level.
    loglevel = logging.WARNING - ((opts.verbosity - opts.quiet) * 10)
    logging.basicConfig(format=f'{PROG}: %(message)s', level=loglevel)

    return opts


def write_header(header, wl_tag, wl_scm_state, coex_tag, coex_scm_state, logmsg, rev, opts):
    """Write header file contents iff they've changed."""

    if header.endswith('.json'):
        contents = json_contents(wl_tag, wl_scm_state)
    else:
        contents = header_contents(wl_tag, wl_scm_state, coex_tag, coex_scm_state, opts)

    # Potentially useful shortcut for dev/debug use.
    if header == '-':
        sys.stdout.write(contents)
        return

    # If target file exists and is unchanged, skip it.
    if not opts.force:
        try:
            with open(header, encoding='utf-8') as fi:
                if fi.read() == contents:
                    logging.debug(CMDLINE)
                    return
        except OSError:
            pass

    # Use tempfile+rename in CWD for atomic update.
    headerdir = op.dirname(header) or os.curdir
    if headerdir != os.curdir:
        # Create the dir= directory first to protect against a mkdir
        # race with an unrelated build in the same workspace.
        os.makedirs(headerdir, exist_ok=True)
    with tempfile.NamedTemporaryFile(delete=False, dir=headerdir,
                                     prefix=op.basename(header)) as f:
        f.write(contents.encode('utf-8'))
        tempname = f.name
    # Set file mode based on directory mode.
    try:
        mode = (os.stat(headerdir).st_mode ^ 0o111) & 0o000777
    except OSError as e:
        print(e, file=sys.stderr)
        mode = 0o644
    os.chmod(tempname, mode)
    os.rename(tempname, header)

    # Allow "make V=0" to override normal verbosity.
    if os.getenv('V') != '0' and not opts.quiet:
        # Some legacy Access infrastructure may depend on grepping this from the log.
        if opts.legacy:
            print(f'Revision: {rev}')
        print(CMDLINE)  # replace make verbosity
        logging.warning(logmsg)


# Local Variables:
# mode: Python
# fill-column: 100
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=100:cc=+1
