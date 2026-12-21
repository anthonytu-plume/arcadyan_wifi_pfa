#!/usr/bin/env python3

# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
#
"""
Generate a .h or .json file describing the branch or tag version.

NOTE: this script is abandoned, replaced by make_epivers.py/svnvers.py
which generate the same output.

The idea here is to generate a header file which characterizes the
current build as well as possible. Most data is derived from the tag
or branch name with an assist from the SCM tool. No version data can be
derived on ToT (trunk, main, ...)  so the date as of header generation
time is used instead.

This script will update its target file only if the result differs
unless the --force option is used.

Normally, branch/revision data is queried from the current workspace
which will almost always be present in developer scenarios. In automated
build situations there may be no SCM context available locally in
which case a repo (server) query may be made to a passed-in URL. If
the SCM_REFTIME environment variable is present its value is used to
control the repo query, otherwise a timestamp is derived from the
newest source file found in the component.

Each built product has the concept of a "key component". The generated
header can represent the state of just one component so the top-level
makefile decides what its key component should be and passes that path
and/or URL to the script.  The state of other components is not captured
directly but it should be possible to work back to them from the data
derived via the key component.

There should never be a situation in which neither workspace nor repo is
available to this script. In a customer source package neither will be
present but in those scenarios the generated file is provided as a static
header and the generator script is not even packaged. Thus, if the script
is present at all some form of SCM context should be available to it.

EXAMPLE:

If run from checkout base this will look in src/.svn for relevant SCM
context. If no .svn is found it will next attempt to pull cached data
from a .wlbase file if present and non-empty. If that fails it will look
for a URL in the file named by --svn-kw-file, prune it back to address
the entire component specified by --key-comp-dir, derive a timestamp
from the newest source file found there, and use the URL and timestamp
together to query svn remotely.

The "--bsp --custom --legacy" options are used only by Access.

    %(prog)s --key-comp-dir=src --bsp --custom --legacy \
--svn-kw-file=src/tools/build/svndata.txt epivers.h

"""


import argparse
import fnmatch
import json
import logging
import os
import os.path as op
import subprocess
import sys
import tempfile
import time

# Use a pre-expanded copyright because this file may be generated
# outside of or subsequent to the normal copyright expansion process.

# There are some necessarily long lines in this script.
# pylint: disable=line-too-long

CORP = 'Broadcom'

COPYRIGHT_TEMPLATE = 'Copyright (C) {year}, {corp}.'

IPTAG_TEMPLATE = '<<{corp}-WL-IPTag/Dual:>>'

ID_KW = '$%s: ' % 'Id'
REV_KW = '$%s: ' % 'Revision'
URL_KW = '$%s: ' % 'HeadURL'

BANNER_TEMPLATE = """
/*
 * {copyright_str}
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

INCLUDE_GUARD_HEADER = """
#ifndef _epivers_h_
#define _epivers_h_

"""

INCLUDE_GUARD_FOOTER = """
#endif /* _epivers_h_ */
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
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} BCMINT)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#else
#if defined(WLTEST) && defined(BCMDBG)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} WLTEST BCMDBG)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(WLTEST)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} WLTEST)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#elif defined(BCMDBG)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} BCMDBG)" EPI_CUSTOM_VERS EPI_BSP_PATCH
#else
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state})" EPI_CUSTOM_VERS EPI_BSP_PATCH
#endif
#endif /* BCMINTERNAL */
"""  # nopep8 (E501 line too long)

MOBILITY_DRIVER_TEMPLATE = """
/* Driver Version String, ASCII, 32 chars max */
#if defined(MFGTEST) && !defined(MFGTEST_DISABLED)
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} MFGTEST)"
#elif (defined(BCMDBG_ASSERT) && \\
\t!defined(BCMDBG_ASSERT_DISABLED) && \\
\t!defined(ASSERT_FP_DISABLE))
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state} ASSRT)"
#else
#define EPI_VERSION_STR\t\t"{epi_compound} ({scm_state})"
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
#define CXFW_VERSION_STR\t"{epi_compound} ({scm_state})"
"""

MAX_VERSION_LEN = 72
NOW = time.time()


def svn_urlparse(url):
    """Parse a svn URL, return the branch name and the path to it."""
    words = url.split('/')
    if 'tags' in words:
        start = words.index('tags')
        sep = '/'.join(words[start:start + 3])
    elif 'branches' in words:
        start = words.index('branches')
        sep = '/'.join(words[start:start + 2])
    else:
        sep = 'trunk'
        if sep not in words:
            logging.warning('Warning: assuming %s based on "%s"', sep, url)
    name = op.basename(sep)
    tagpath = url.split(sep, 1)[0] + sep
    return name, tagpath


def svn_info(arg):
    """Run 'svn info' and return the result as a list."""

    cmd = ['svn', 'info', arg]
    logging.debug('cmd=%s', ' '.join(cmd))
    try:
        result = subprocess.run(cmd, stdout=subprocess.PIPE, encoding='utf-8', check=True)
    except (subprocess.CalledProcessError, FileNotFoundError) as e:
        # Tolerate these errors because a build might take place on
        # a host with an svn client incompatible with the checkout
        # or even with no svn client at all.
        logging.warning('Warning: %s', e)
        return []
    return result.stdout.splitlines()


def repo_log(path):
    """Run git commands on all paths and return list of dicts of name, hash, and latest time"""

    # $REPO_PROJECT is the current project name aka repo name in repo tool. ex: mob-wbc-wifi-proj
    info_cmd = ('printf "$REPO_PROJECT " && git log --remotes=m/* -1 '
                '--abbrev=8 --pretty=format:"%h %ct"')
    cmd = ['repo', 'forall', '-c', info_cmd]
    logging.debug('cmd=%s', ' '.join(cmd))
    results = []
    run_result = subprocess.run(cmd, stdout=subprocess.PIPE, encoding='utf-8',
                                check=True, cwd=path)
    for line in run_result.stdout.splitlines():
        parts = line.split()
        if len(parts) == 3:
            results.append({'name': parts[0], 'rev': parts[1], 'commit_time': parts[2]})
    return results


def repo_list(path):
    """Run 'repo list' and return dict of path for each project"""
    cmd = ['repo', 'list', '--fullpath']
    logging.debug('cmd=%s', ' '.join(cmd))
    results = {}
    run_result = subprocess.run(cmd, stdout=subprocess.PIPE, encoding='utf-8',
                                check=True, cwd=path)
    for line in run_result.stdout.splitlines():
        path_project = line.split(':', 1)
        if len(path_project) == 2:
            results[path_project[0].strip()] = path_project[1].strip()
    return results


def repo_info(project, path):
    """Run 'repo info' on a single project and get branch/tag name"""

    cmd = ['repo', 'info', project]
    logging.debug('cmd=%s', ' '.join(cmd))
    tag = ''
    run_result = subprocess.run(cmd, stdout=subprocess.PIPE, encoding='utf-8',
                                check=True, cwd=path)
    for line in run_result.stdout.splitlines():
        if line.startswith('Manifest revision'):
            tag = line.split('/')[-1]
            break
    return tag


def scm_context(path, results=None, subdir=''):
    """Return the SCM dir at the base of <path>'s checkout."""

    results = results or {}
    path = op.abspath(path)

    for scm in ('.svn',):  # ignore .git to enable ad-hoc git use
        lookfor = op.join(path, subdir, scm)
        if op.isdir(lookfor):
            results['scm'] = results.get('scm', lookfor)

    wlbase_marker = op.join(path, '.wlbase')
    repo_marker = op.join(path, '.repo')

    if op.isfile(wlbase_marker) and op.getsize(wlbase_marker):
        results['wlbase_marker'] = results.get('wlbase_marker', wlbase_marker)

    elif op.isdir(repo_marker) and os.listdir(repo_marker):
        results['repo_marker'] = results.get('repo_marker', repo_marker)

    if len(results) == 3 or op.dirname(path) == path:
        # Either we have everything we need or we've reached the root.
        return results.get('scm'), results.get('wlbase_marker'), results.get('repo_marker')

    # Recurse.
    return scm_context(op.dirname(path), results=results, subdir=subdir)


def get_svn_url_and_rev(path, rev_prefix):
    """Return server_url and revision of the given svn repository."""

    url = rev = None
    for line in svn_info(op.dirname(path)):
        if line.startswith('URL:'):
            url = line.split()[-1]
        elif line.startswith(rev_prefix):
            rev = line.split()[-1]
        if url and rev:
            break

    return url, rev


def generate_scm_state(rev, is_coex, chiprev, target, legacy=False):
    """Generate scm state string with given info."""

    if legacy:
        fields = ['r' + rev]
    else:
        try:
            fields = ['%s=r%d' % ('coex' if is_coex else 'wlan', int(rev))]
        except ValueError:
            fields = ['%s=%s' % ('coex' if is_coex else 'wlan', rev)]
    if chiprev:
        fields.append(chiprev)
    if target:
        if is_coex:
            build_type = target
        else:
            target = target.split('@')[0]
            build_type = '_'.join(target.split('_')[2:])
        fields.append(build_type)

    return ' '.join(fields)


class TagInfo:
    """Extract information from branch/tag string."""

    def __init__(self, tag, extver=None):
        self._tag = tag
        self._extver = extver
        self.epi_major_version = self.epi_minor_version = None
        self.epi_rc_number = self.epi_incremental_number = None
        self.epi_version = self.epi_compound = None
        self._parse_tag()

    def __str__(self):
        return self._tag

    @property
    def epi_version_dev(self):
        """Return a decimal string: 'major.minor.rc'."""
        return '%d.%d.%d' % (self.epi_major_version,
                             self.epi_minor_version,
                             self.epi_rc_number)

    @property
    def epi_unique_num(self):
        """Return a hex-coded string: 'major.minor.rc.incremental'.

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

    def _parse_tag(self):
        """Derive version numbers from the branch/tag name."""
        if self._tag in ('trunk', 'main'):
            # Can't derive branch/tag version data from ToT so use time
            # instead.
            if int(os.getenv('BINCMP') or '0'):
                # Normalize to the epoch for stability in binary comparisons.
                gmt = time.gmtime(0.0)
            else:
                gmt = time.gmtime(NOW)
            self.epi_compound = time.strftime('%Y.%m.%d', gmt)
            self.epi_major_version = int(gmt.tm_year)
            self.epi_minor_version = int(gmt.tm_mon)
            self.epi_rc_number = int(gmt.tm_mday)
            self.epi_incremental_number = 0
            self.epi_version = '%d, %d, %d, 0' % (gmt.tm_year,
                                                  gmt.tm_mon,
                                                  gmt.tm_mday)
        else:
            # First two fields are assumed alphabetic, the rest numerical.
            flds = self._tag.split('_')[2:6]

            self.epi_compound = '.'.join(flds)
            if self._extver:
                self.epi_compound += '.' + self._extver
            if '_REL_' not in self._tag:
                self.epi_compound += ' (TOB)'
            # Pad with zeroes out to 4 numerical fields.
            while len(flds) <= 3:
                flds.append('0')
            self.epi_major_version = int(flds[0], 10)
            self.epi_minor_version = int(flds[1], 10)
            self.epi_rc_number = int(flds[2], 10)
            self.epi_incremental_number = int(flds[3], 10)
            self.epi_version = ', '.join(flds)


def derive_from_svn_kw_file(opts):
    """
    Derive svn data from keywords in a file.

    Only required for Access/BCA use.
    """

    def get_latest_update_timestamp(component, ignore=()):
        """
        Find a timestamp approximating the last SCM update without context.

        If an SCM context exists (.svn) it's easy to query current state,
        rev and so on, but without direct context it's harder. A URL can
        be derived from svn keywords but that URL by itself would yield
        latest state, not as-of-last-update state. The solution here is to
        use a timestamp with the URL. Again, it would be easy to query a
        timestamp given a .svn dir but that's a circular problem.

        The chosen solution is to search the component for the most recently
        updated source file where "source file" must be assumed from a set of
        typical patterns such as *.[ch]. The timestamp of that file should
        yield a URL selecting the correct versions of all source files.
        This should be robust iff the full set of source files is queried in
        a pristine checkout but a manual "touch foo.c" could easily break it.
        """

        if 'SCM_REFTIME' in os.environ:
            return os.getenv('SCM_REFTIME')
        srcpatts = ('*.[chyS]', '*.clm', '*.pl', '*.py', '*.sh',
                    '*akefile*', 'Make*', '*.mk')
        latest = 0.0
        for parent, _, fnames in os.walk(component):
            for fname in fnames:
                if fname in ignore:
                    continue
                for srcpatt in srcpatts:
                    if fnmatch.fnmatch(fname, srcpatt):
                        latest = max(latest, op.getmtime(op.join(parent, fname)))
                        break
        latest -= 0.000001  # use the time just prior, in usecs
        return time.strftime('{%Y-%m-%dT%H:%M:%SZ}', time.gmtime(latest))

    url = rev = None
    key_comp_name = op.basename(op.abspath(opts.key_comp_dir))
    with open(opts.svn_kw_file, encoding='utf-8') as f:
        for line in f:
            if URL_KW in line and '://' in line:
                url = [w for w in line.split() if '://' in w][0]
                while op.basename(url) != key_comp_name:
                    url = op.dirname(url)
                timestamp = get_latest_update_timestamp(
                    opts.key_comp_dir, {op.basename(opts.header)})
                url = '@'.join((url, timestamp))
                logging.debug('Key URL derived as %s', url)
            elif REV_KW in line:
                rev = line.strip().split()[1]
                logging.debug('Key rev derived as %s', rev)

            if url and rev:
                break
    return url, rev


def parse_args():
    """Get command line arguments."""

    class Formatter(argparse.ArgumentDefaultsHelpFormatter,
                    argparse.RawDescriptionHelpFormatter):
        """Print help defaults, do not format description."""

    parser = argparse.ArgumentParser(
        formatter_class=Formatter, description=__doc__)
    parser.add_argument(
        '--bsp-patch-support', action='store_true',
        help='provide support for BSP patching')
    parser.add_argument(
        '--chiprev',
        help='chip revision')
    parser.add_argument(
        '--coex-comp-dir',
        help='workspace path to coex component')
    parser.add_argument(
        '--coex-target',
        help='coex firmware target option')
    parser.add_argument(
        '--extra-cmd',
        help='invoke the specified command also')
    parser.add_argument(
        '--custom-vers-support', action='store_true',
        help='provide support for git versioning')
    parser.add_argument(
        '--extver',
        help='extra/extended version information')
    parser.add_argument(
        '-f', '--force', action='store_true',
        help='force header file update')
    parser.add_argument(
        '--global-rev', action='store_true',
        # Allow this to be requested by env (for testing only).
        default=bool(os.getenv('EPIVERS_GLOBAL_REV')),
        help='use revision of full repo, not just subtree')
    parser.add_argument(
        '--svn-kw-file',
        help='file to search for svn id keywords providing version data')
    parser.add_argument(
        '--json', action='store_true',
        help='write output as json instead of C')
    parser.add_argument(
        '-k', '--key-comp-dir',  # misnomer: doesn't need to be a dir
        '--workspace',  # deprecated alias, only BLAZAR* still uses
        metavar='PATH',
        required=True,
        help='workspace path into key component')
    parser.add_argument(
        '--key-comp-url',
        metavar='URL',
        help='repo URL path into key component')
    parser.add_argument(
        '--legacy', action='store_true',
        help='generate older and/or Access style')
    parser.add_argument(
        '--target',
        help='build target option')
    # Both -V and -vn are supported: -V is preferred but -v
    # is wired into some makefiles.
    parser.add_argument(
        '-V', '--vb-bump', action='count',
        default=int(os.getenv('EPIVERS_VERBOSITY') or '1'),
        help='print more detailed output')
    parser.add_argument(
        '-v', '--verbosity', type=int, default=0,
        help=argparse.SUPPRESS)
    parser.add_argument(
        '-q', '--quiet', action='store_true',
        help='suppress echoing of command line')
    parser.add_argument(
        'header',
        help='path to generated header file')

    opts = parser.parse_args()

    # Configure logging according to verbosity level.
    # Messages are sent to stdout because that's what make does.
    opts.verbosity += opts.vb_bump  # backward compatibility
    loglevel = logging.WARNING - (opts.verbosity * 10)
    logging.basicConfig(format='%(filename)s: %(message)s',
                        level=loglevel,
                        stream=sys.stdout)

    return opts


def shortpath(path, start=os.curdir):
    """Return the shorter of op.{relpath,abspath}(path)."""
    spath = op.relpath(path, start=start)
    if spath.startswith(os.pardir + os.sep):
        apath = op.abspath(path)
        if len(apath) < len(spath):
            spath = apath
    return spath


def main():
    """Conventional entry point for command line use."""

    # Option parsing and initializations.
    opts = parse_args()
    header = opts.header
    key_url = opts.key_comp_url
    pathstyle = op.abspath if opts.verbosity > 1 else shortpath
    extver = opts.extver
    rev_prefix = 'Revision:' if opts.global_rev else 'Last Changed Rev:'
    cmnt = ''

    # Search for a local .svn database or cached data in .wlbase.
    context, wlbase_marker, repo_marker = scm_context(opts.key_comp_dir)
    # In some complex packaging cases it may be necessary to look sideways.
    if not context:
        context, wlbase_marker, repo_marker = scm_context(opts.key_comp_dir, subdir='src')
    if not context and opts.legacy:
        context, wlbase_marker, repo_marker = scm_context(opts.key_comp_dir, subdir='main/src')

    if opts.coex_comp_dir:
        coex_context = scm_context(opts.coex_comp_dir)[0]
    else:
        coex_context = None

    component_url = deps_url = rev = tag = coex_comp_url = coex_rev = coex_tag = None

    # If a local context (a .svn dir) was found, query it for URL and revision.
    if context:
        cmnt += 'svn workspace "%s"' % (pathstyle(op.dirname(context)))
        component_url, rev = get_svn_url_and_rev(context, rev_prefix)

    if coex_context:
        coex_comp_url, coex_rev = get_svn_url_and_rev(coex_context, rev_prefix)

    if wlbase_marker:
        # Fallback when no SCM metadata is present: use cached data from
        # the marker file. Warning: in a tag, even if SCM metadata is in
        # the checkout, we may still need this to derive deps_url!
        with open(wlbase_marker, encoding='utf-8') as f:
            try:
                jdb = json.load(f)
            except ValueError as e:
                raise type(e)('%s within %s' % (e, op.abspath(wlbase_marker)))

        # This key starts as the path from base to the key component dir.
        # It may have some prefix material e.g. "build/" and it may
        # also have a subdir within the component. We must first remove
        # the prefix and then work our way up till we reach the actual
        # component so "build/android/src/wl/sys" will become "src".
        key = op.relpath(opts.key_comp_dir, op.dirname(wlbase_marker))
        bases = ('src/', 'main/src', 'sys/src', 'components/')
        while key:
            if key == 'src' or key.startswith(bases):
                break
            key = '/'.join(key.split('/')[1:])
        idb = jdb['SVN_INFO']
        cached_rev = cached_url = None
        while key:
            if key in idb:
                cached_rev = idb[key]['Last Changed Rev']
                cached_url = idb[key]['URL']
                break
            key = op.dirname(key)

        if (cached_rev and not rev) or (cached_url and not component_url):
            cmnt += (' and ' if cmnt else '') + op.basename(wlbase_marker)
            logging.debug('using cached data from "%s"', pathstyle(wlbase_marker))
            rev = rev or cached_rev
            component_url = component_url or cached_url

        # Bump the published rev to the max LCR across all components if
        # a .wlbase file describing each component is present.
        if not opts.global_rev:
            for component in idb.values():
                rev = str(max(int(rev), int(component['Last Changed Rev'])))

        # Look for a deps url in the SVN_INFO key of .wlbase.
        # If not there, look in the deprecated older "DEPS" key.
        deps_url = None
        branch_or_tag = component_url.split('/')[-2] if component_url else None
        for component in idb.values():
            if component['Path'].startswith('deps/'):
                deps_url = component['URL']
        if not deps_url:
            for deps_url in jdb.get('DEPS', ()):
                if branch_or_tag == deps_url.split('/')[-3]:
                    break

    elif repo_marker and not opts.legacy:
        # Git implementation of epivers using repo tool metadata provided.
        # This is part of the SVN -> Git transition, which the methods here
        # are subject to change, but moves us closer to Git and can be further
        # analyzed at a later date as designs from developers can change.
        # This git feature is disabled for Access because their build trees
        # may contain various .git and .repo dirs from external sources and
        # they have no plan to convert to git in the foreseeable future.
        for path, project in repo_list(repo_marker).items():
            if op.samefile(opts.key_comp_dir, path):
                repo_name = project
            if (opts.coex_comp_dir and op.samefile(opts.coex_comp_dir, path)):
                coex_repo_name = project

        latest_time = None
        for repo in repo_log(repo_marker):

            # Compare time to get latest revision across all relevant components
            if not latest_time or latest_time < repo['commit_time']:
                rev = repo['rev']
                latest_time = repo['commit_time']

            if repo_name == repo['name']:
                tag = repo_info(repo['name'], repo_marker)

            if opts.coex_comp_dir and coex_repo_name == repo['name']:
                coex_tag = repo_info(repo['name'], repo_marker)
                coex_rev = repo['rev']

    if key_url:
        if '://' not in key_url:
            logging.warning('Warning: unexpanded URL keyword "%s"', key_url)
            key_url = None
        else:
            cmnt += (' and ' if cmnt else '') + 'key component URL'
    elif not rev and opts.legacy and opts.svn_kw_file:
        # If needed, derive URL from id keywords in the named file.
        # This block is only for Access/BCA use.
        key_url, rev = derive_from_svn_kw_file(opts)
        cmnt += (' and ' if cmnt else '') + f'keywords in {opts.svn_kw_file}'

    # Fallback when no data can be derived locally: if a URL was
    # provided or derived it can be used for tag and queried for rev.
    if key_url and not rev:
        logging.info('Revision taken from "%s"', key_url)
        rev = None
        for line in svn_info(key_url):
            if line.startswith(rev_prefix):
                rev = line.split()[-1]
                break
        cmnt += ((' and ' if cmnt else '') +
                 'svn repo %s revision' % key_url.split('@')[-1])

    if not rev and opts.legacy:
        logging.info('Revision derived from "%s"', opts.svn_kw_file)
        key_url, rev = derive_from_svn_kw_file(opts)

    if not rev:
        raise RuntimeError('Error: unable to derive revision from %s' %
                           op.abspath(opts.key_comp_dir))

    if not any((key_url, component_url, deps_url, tag)):
        raise RuntimeError('Error: unable to derive URL or tag')

    # A URL is needed to derive tag and thus version numbering.
    # Give precedence to an explicitly-passed URL, then to one
    # derived from --svn-kw-file, and finally key off the DEPS
    # or component URLS. Currently DEPS gets priority which
    # is required for compatibility but they could be swapped.
    wl_tag = TagInfo(tag or svn_urlparse(key_url or deps_url or component_url)[0], extver=extver)

    cx_tag = None
    if coex_tag or coex_comp_url:
        cx_tag = TagInfo(coex_tag or svn_urlparse(coex_comp_url)[0])

    wl_scm_state = generate_scm_state(rev=rev,
                                      is_coex=False,
                                      chiprev=opts.chiprev,
                                      target=opts.target,
                                      legacy=opts.legacy)
    if coex_rev:
        cx_scm_state = generate_scm_state(rev=coex_rev,
                                          is_coex=True,
                                          chiprev=opts.chiprev,
                                          target=opts.coex_target)
    else:
        cx_scm_state = ''

    for tag, state in ((wl_tag, wl_scm_state), (cx_tag, cx_scm_state)):
        if not tag:
            continue
        if len(tag.epi_compound) + len(state) > MAX_VERSION_LEN:
            raise RuntimeError('Error: max version length is %d' % MAX_VERSION_LEN)

    # Support for re-versioning in Git at source customer sites.
    if opts.custom_vers_support:
        # Skip this if git data isn't available at all.
        cmd = ('git', 'status')
        proc = subprocess.run(cmd, check=False,
                              stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL)
        if not proc.returncode:
            cmd = [op.normpath(op.join(op.dirname(__file__),
                                       'epicustomvers.py'))]
            cmd.append(f'--key-comp-dir={opts.key_comp_dir}')
            cmd.append(op.join(op.dirname(header), 'epicustomvers.h'))
            logging.debug(' '.join(cmd))
            subprocess.run(cmd, check=False, encoding='utf-8')

    copyright_str = COPYRIGHT_TEMPLATE.format(
        corp=CORP, year=time.gmtime(NOW).tm_year)
    iptag_str = IPTAG_TEMPLATE.format(corp=CORP)

    # Record how this file was built for potential debugging.
    cmdline = '%s %s' % (op.basename(__file__), ' '.join(sys.argv[1:]))

    if opts.json:
        # Generate the json representation.
        contents = json.dumps({
            'copyright': [copyright_str, iptag_str],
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
    else:
        # Generate text of the banner from template.
        contents = BANNER_TEMPLATE.lstrip().format(
            copyright_str=copyright_str,
            iptag=iptag_str,
            cmdline='' if 'EPICMP' in os.environ else cmdline)

        contents += INCLUDE_GUARD_HEADER.lstrip()

        template = WLAN_CONTENTS_TEMPLATE
        if opts.custom_vers_support:
            template += CUSTOM_VERS_TEMPLATE
        if opts.bsp_patch_support:
            template += BSP_PATCH_TEMPLATE
        if opts.legacy:
            template += ACCESS_DRIVER_TEMPLATE
        else:
            template += MOBILITY_DRIVER_TEMPLATE

        # Generate wlan section contents from template.
        contents += template.lstrip().format(
            wl_tag=wl_tag._tag,  # pylint: disable=protected-access
            epi_compound=wl_tag.epi_compound,
            epi_incremental_number=wl_tag.epi_incremental_number,
            epi_major_version=wl_tag.epi_major_version,
            epi_minor_version=wl_tag.epi_minor_version,
            epi_rc_number=wl_tag.epi_rc_number,
            epi_version=wl_tag.epi_version,
            epi_version_dev=wl_tag.epi_version_dev,
            epi_version_num=wl_tag.epi_version_num,
            epi_unique_num=wl_tag.epi_unique_num,
            scm_state=wl_scm_state,
        )

        # Generate coex section contents if applicable
        if cx_tag:
            contents += COEX_CONTENTS_TEMPLATE.format(
                epi_compound=cx_tag.epi_compound,
                epi_incremental_number=cx_tag.epi_incremental_number,
                epi_major_version=cx_tag.epi_major_version,
                epi_minor_version=cx_tag.epi_minor_version,
                epi_rc_number=cx_tag.epi_rc_number,
                epi_version=cx_tag.epi_version,
                epi_version_num=wl_tag.epi_version_num,
                epi_unique_num=wl_tag.epi_unique_num,
                scm_state=cx_scm_state,
            )

        contents += INCLUDE_GUARD_FOOTER

    # For compatility, run this extra command. May be used for compvers.sh.
    if opts.extra_cmd:
        subprocess.run(f'set -x; {opts.extra_cmd}', check=True, shell=True)

    # Potentially useful shortcut for dev/debug use.
    if header == '-':
        sys.stdout.write(contents)
        return

    # If target file exists and is unchanged, skip it.
    if not opts.force:
        try:
            with open(header, encoding='utf-8') as fi:
                if fi.read() == contents:
                    logging.debug(' '.join(sys.argv))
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
    try:
        mode = (os.stat(headerdir).st_mode ^ 0o111) & 0o000777
    except OSError as e:
        print(e, file=sys.stderr)
        mode = 0o644
    os.chmod(tempname, mode)
    os.rename(tempname, header)

    cmnt = 'for %s from %s: epi_compound="%s" scm_state="%s"' % (
        wl_tag, cmnt, wl_tag.epi_compound, wl_scm_state)

    if cx_tag:
        cmnt += ' coex_epi_compound="%s" coex_scm_state="%s"' % (
            cx_tag.epi_compound, cx_scm_state)

    # Some Access infrastructure may depend on grepping this from the log.
    if opts.legacy:
        print('Revision: %s' % rev)

    # Allow "make V=0" to override normal verbosity.
    if os.getenv('V') != '0':
        if not opts.quiet:
            logging.warning('%s', ' '.join(sys.argv))
        logging.warning('created %s %s', pathstyle(header), cmnt)

    # TODO temp hack for comparing old vs new scripts.
    if bool('EPICMP' not in os.environ or opts.json or
            not (wlbase_marker and op.exists(wlbase_marker))):
        return
    basedir = op.relpath(op.dirname(op.abspath(wlbase_marker)))
    nargv = [sys.argv[0], f'-w={basedir}'] + sys.argv[1:]
    nargv[0] = nargv[0].replace('epivers.py', 'svnvers.py')
    nargv[-1] = nargv[-1].replace('epivers', 'epicmp')
    nprog = ' '.join(nargv)
    nheader = op.abspath(nargv[-1])
    print('Comparing epivers.h generation scripts ...', flush=True)
    if os.system(f'set -x; {nprog} && diff {op.abspath(header)} {nheader}'):
        raise RuntimeError(f'Error: {nheader} != {header}')


if __name__ == '__main__':
    main()

# Local Variables:
# mode: Python
# fill-column: 100
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=100:cc=+1
