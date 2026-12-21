#!/usr/bin/env python3

# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
#

"""
Generate a .h or .json file describing the branch or tag version.

The idea here is to generate a header file which characterizes the
current build as well as possible. Most data is derived from the tag
or branch name with an assist from svn queries. No version data can be
derived on ToT aka trunk so the date as of header generation time is
used instead.

Normally, branch/revision data is queried from the current workspace
.svn data which will almost always be present in developer scenarios.
The tag value is derived from the DEPS file.

There should never be a situation in which no svn metadata is available
to this script. In a customer source package it may not be present but
in those scenarios the generated file is provided as a static header
and the generator script isn't even packaged. Thus, if the script is
present at all some form of svn context should be available to it.

The target file will be updated only if the result differs unless the
--force option is used. This behavior is important to the way %(prog)s
is used in makefiles.

EXAMPLE:

When run from the workspace base the command below will look for a
.wlbase file containing relevant "svn info" metadata. If no .wlbase
is found %(prog)s will traverse the checkout to find the full set of
components and query each one directly via "svn info". Both methods
derive the same data; parsing cached .wlbase data is just an optimization
vs running "svn info" on multiple components during a build.

    %(prog)s --workspace-base=. --bsp --custom --legacy epivers.h

The "--bsp --custom --legacy" options are not used by Mobility.
"""

# How it works: the only required option is --workspace-base. Once that
# directory is known it can be checked for a .wlbase file which will
# contain svn info data about each component, including src and deps
# files, in json format. If present this is parsed, if not the same
# data can be derived "live" by traversing the checkout for .svn dirs
# and running "svn info" on each. Either way the result is a collection
# of SvnComponent objects which can be sampled to derive the max LCR
# value. The branch/twig/tag name is normally derived from the URL of
# the DEPS file but the URL of a specific component, usually src, may
# be chosen instead with the --key-wlan-component option.
#
# Historical fallback options like --key-comp-url and --svn-kw-file are
# no longer used but are accepted and ignored for compatibility.
#
# There are additional options and code to generate extra data specific
# to the coex component. This should probably be generalized to support
# generating a stanza of data for any given component.

import json
import logging
import os
import os.path as op
import re
import subprocess

import epishared

WLBASE = '.wlbase'


class SvnComponent():
    """Hold 'svn info' data of a single component."""

    def __init__(self, data):
        if isinstance(data, dict):
            self.info = data
        else:
            self.info = {}
            lines = data.splitlines()
            for line in lines:
                name, value = line.split(': ', maxsplit=1)
                self.info[name] = value

    def __str__(self):
        return '\n'.join(' = '.join((n, v)) for n, v in self.info.items())

    __repr__ = __str__  # for debugging convenience

    @property
    def name(self):
        """Name of this component in path form."""
        return self.info['Path']

    @property
    def lcr(self):
        """The 'Last Changed Rev' of this component."""
        return int(self.info['Last Changed Rev'])

    @property
    def root(self):
        """The 'Repository Root' of this component."""
        return self.info['Repository Root']

    @property
    def url(self):
        """The 'URL' of this component."""
        return self.info['URL']

    @property
    def tag(self):
        """Return a tag/twig/branch name derived from the URL."""
        parts = self.url.split('/')
        if 'tags' in parts:
            return parts[parts.index('tags') + 2]
        if 'branches' in parts:
            return parts[parts.index('branches') + 1]
        for tot in ('main', 'trunk'):
            if tot in parts:
                return tot
        raise RuntimeError(f'Error: unable to parse {self.url}')


class SvnComponents():
    """Hold a collection of SvnComponent objects."""

    def __init__(self, basedir):
        self.basedir = basedir
        self.compdict = {}

    def __len__(self):
        return len(self.compdict)

    def __str__(self):
        return '\n'.join(self.compdict)

    __repr__ = __str__  # for debugging convenience

    def add(self, item):
        """Add a component to the collection."""

        path = item.name
        if path.startswith('main/'):
            path = path.replace('main/', '', 1)
        self.compdict[path] = item

    def get(self, name, default=None):
        """
        Look up a component from the collection.

        Lookups may be by name eg "components/foobar" or
        full path eg "$PWD/components/foobar".
        """

        # First check the name exactly as supplied.
        name = op.normpath(name)
        if name in self.compdict:
            return self.compdict[name]

        # If not, try searching the full path from the LHS.
        path = op.abspath(name)
        while path:
            if path in self.compdict:
                return self.compdict[path]
            path = '/'.join(path.split('/')[1:])

        return default

    def filter(self, word):
        """Remove components whose repo root doesn't contain the filter word."""
        for path in sorted(self.compdict):
            if word not in self.compdict[path].root:
                del self.compdict[path]

    @property
    def rev(self):
        """Return the minimal revision required to reproduce."""
        return max(c.lcr for c in self.values())

    @property
    def deps_set(self):
        """Return the subset of deps dirs in the component set."""

        return {component for component in self.values()
                if component.name.startswith('deps/')}

    @property
    def primary_deps_tag(self):
        """
        Derive the reference tag from deps file(s).

        Normally there will be exactly one deps file and branch/tag
        data come from there. However, checkouts by combining multiple
        deps files are also supported. Most of the time they'll be
        from the same branch, but not necessarily, so the set is sorted
        and the highest numerical tag value is used. Special case: for
        historical compatibility reasons KUDU* sorts above all others.
        """

        def by_primary_deps(name):
            """Sort deps files numerically with KUDU* given priority."""

            priority = 0 if name.startswith(('trunk', 'KUDU_')) else 1
            numeric_tuple = (-int(p) for p in name.split('_') if p.isdigit())
            return (priority, numeric_tuple)

        deps_tags = sorted({component.tag for component in self.deps_set}, key=by_primary_deps)
        if not deps_tags:
            raise RuntimeError(f'Error: missing component data in {self.basedir}')
        if len(deps_tags) > 1:
            logging.warning('choosing %s from %s', deps_tags[0], deps_tags)
        return deps_tags[0]

    def values(self):
        """Return the list of SvnComponent objects in the collection."""
        return self.compdict.values()


def component_info_live(basedir):
    """
    Derive svn info data for all components via direct svn queries.

    This has no reliance on DEPS files or metadata other than .svn dirs.
    It queries the checkout directly leaving no possibility of skew.
    """

    # Derive the full set of components by searching for .svn dirs.
    found = set()
    for parent, dnames, _ in os.walk(basedir):
        if '.svn' in dnames:
            dnames[:] = []
            found.add(op.relpath(parent, basedir))
        elif 'build' in dnames:
            dnames[:] = [d for d in dnames if d != 'build']

    # Collect "svn info" data on all components.
    ordered = sorted(found)
    if 'src' in ordered:
        ordered.insert(0, ordered.pop(ordered.index('src')))
    cmd = ['svn', 'info', '--non-interactive'] + ordered
    proc = subprocess.run(cmd, cwd=basedir, encoding='utf-8', stdout=subprocess.PIPE, check=True)
    chunks = proc.stdout.strip().split('\n\n')

    # Return an SvnComponents object describing the full set of components.
    components = SvnComponents(basedir)
    for chunk in chunks:
        components.add(SvnComponent(chunk))
    return components


def previous_rev(header):
    """Return the r<NNN> revision embedded in an existing header, or None."""

    try:
        with open(header, encoding='utf-8') as f:
            content = f.read()
    except OSError:
        return None
    match = re.search(r'\(r(\d+)', content)
    return int(match.group(1)) if match else None


def derive_scm_state(rev, chiprev, target, legacy=False, is_coex=False):
    """Generate scm state string with provided info."""

    if legacy:
        fields = [f'r{rev}']
    else:
        fields = ['%s=r%d' % ('coex' if is_coex else 'wlan', rev)]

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


def main():
    """Conventional entry point for command line use."""

    # Option parsing and initializations.
    opts = epishared.parse_args(__doc__)
    header = opts.header

    logmsg = epishared.LogMsg(f'created {header}')

    wlbase_marker = epishared.find_up(opts.workspace_base, [WLBASE])
    if wlbase_marker:
        wksp_base = op.dirname(wlbase_marker)
    else:
        fallback = epishared.find_up(opts.workspace_base, ['.gclient', 'deps'])
        if fallback is None:
            # Support a legacy Access special case: an exported/packaged
            # source tree may have no workspace markers at all.
            if opts.legacy and opts.reuse_version and op.exists(header):
                print(f'Previous {op.basename(header)} exists. Exiting.')
                return
            raise RuntimeError(
                f'Error: no workspace markers found at or above {opts.workspace_base}')
        logging.warning('no %s found, using %s', WLBASE, fallback)
        wksp_base = op.dirname(fallback)

    # By default, get component svn info from stashed json data (faster).
    components = None
    if not opts.live:
        if wlbase_marker and op.getsize(wlbase_marker):
            with open(wlbase_marker, encoding='utf-8') as f:
                try:
                    jdb = json.load(f)
                except ValueError as e:
                    raise ValueError(f'{e} within {wlbase_marker}') from e
            components = SvnComponents(wksp_base)
            for value in jdb['SVN_INFO'].values():
                components.add(SvnComponent(value))
            logmsg.add(f'from {op.relpath(wlbase_marker)}')

    # If necessary query individual .svn dirs "live".
    if not components or not components.deps_set:
        try:
            components = component_info_live(wksp_base)
        except (subprocess.CalledProcessError, FileNotFoundError):
            # Support a legacy Access special case: some build steps have
            # .svn metadata but no svn client installed (eg a later stage
            # that reuses a header generated on an earlier machine that did
            # have svn); treat that the same as svn failing outright.
            if opts.legacy and op.exists(header):
                print(f'Previous {op.basename(header)} exists. Exiting.')
                return
            raise
        logmsg.add('from svn')

    # Support a legacy Access special case: leave the header alone only if its
    # embedded revision still matches the current one, rather than blindly
    # keeping it just because it exists (which left it stale after eg.
    # "hnd scm up -r <rev>" moved the checkout to a different revision).
    if (opts.legacy and opts.reuse_version and op.exists(header)
            and previous_rev(header) == components.rev):
        print(f'Previous {op.basename(header)} matches revision {components.rev}. '
              f'Skipping version increment')
        return

    # For compatibility, run this extra command. May be used for compvers.sh.
    if opts.extra_cmd:
        subprocess.run(f'set -x; {opts.extra_cmd}', check=True, shell=True)

    # When building combined Access/Mobility IP, defer to the Access repos for LCR.
    # This is inelegant but should be the last such special case needed in svn.
    if opts.legacy:
        components.filter('/bcawlan')

    # A URL is needed to derive tag and thus version numbering.
    # Normally it's derived from the DEPS file.
    if opts.tag_override:
        wl_tag = epishared.TagInfo(opts.tag_override)
    elif opts.key_wlan_component:
        key_comp = components.get(opts.key_wlan_component)
        if not key_comp and opts.legacy:
            # Legacy Access support: retry "live" if cached data paths don't match.
            components = component_info_live(wksp_base)
            key_comp = components.get(opts.key_wlan_component)
        if not key_comp:
            raise RuntimeError(
                f'Error: component "{opts.key_wlan_component}" not found in {wksp_base}')
        wl_tag = epishared.TagInfo(key_comp.tag)
    else:
        wl_tag = epishared.TagInfo(components.primary_deps_tag)

    wl_scm_state = derive_scm_state(rev=components.rev,
                                    chiprev=opts.chiprev,
                                    target=opts.target,
                                    legacy=opts.legacy,
                                    is_coex=False)

    logmsg.add('for %s: epi_compound="%s" scm_state="%s"' % (
        wl_tag.tag, wl_tag.epi_compound, wl_scm_state))

    if opts.key_coex_component:
        cxcomp = components.get(opts.key_coex_component)
        coex_tag = epishared.TagInfo(cxcomp.tag)
        coex_scm_state = derive_scm_state(rev=cxcomp.lcr,
                                          chiprev=opts.chiprev,
                                          target=opts.coex_target,
                                          legacy=opts.legacy,
                                          is_coex=True)
        logmsg.add('coex_scm_state="%s"' % coex_scm_state)
    else:
        coex_tag = coex_scm_state = None

    for tag, state in ((wl_tag, wl_scm_state), (coex_tag, coex_scm_state)):
        if tag and len(tag.epi_compound) + len(state) > epishared.MAX_VERSION_LEN:
            raise RuntimeError(f'Error: max version length is {epishared.MAX_VERSION_LEN}')

    epishared.write_header(header, wl_tag, wl_scm_state, coex_tag, coex_scm_state,
                           logmsg, components.rev, opts)


if __name__ == '__main__':
    try:
        main()
    except Exception:
        print(f'[{os.getcwd()}]: {epishared.CMDLINE}')
        raise

# Local Variables:
# mode: Python
# fill-column: 100
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=100:cc=+1
