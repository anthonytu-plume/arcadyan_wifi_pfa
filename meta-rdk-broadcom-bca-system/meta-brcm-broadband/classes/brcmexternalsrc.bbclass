# Copyright (C) 2012 Linux Foundation
# Author: Richard Purdie
# Some code and influence taken from srctree.bbclass:
# Copyright (C) 2009 Chris Larson <clarson@kergoth.com>
# Released under the MIT license (see COPYING.MIT for the terms)
#
# externalsrc.bbclass enables use of an existing source tree, usually external to 
# the build system to build a piece of software rather than the usual fetch/unpack/patch
# process.
#
# To use, add externalsrc to the global inherit and set EXTERNALSRC to point at the
# directory you want to use containing the sources e.g. from local.conf for a recipe
# called "myrecipe" you would do:
#
# INHERIT += "externalsrc"
# EXTERNALSRC_pn-myrecipe = "/path/to/my/source/tree"
#
# In order to make this class work for both target and native versions (or with
# multilibs/cross or other BBCLASSEXTEND variants), B is set to point to a separate
# directory under the work directory (split source and build directories). This is
# the default, but the build directory can be set to the source directory if
# circumstances dictate by setting EXTERNALSRC_BUILD to the same value, e.g.:
#
# EXTERNALSRC_BUILD_pn-myrecipe = "/path/to/my/source/tree"
#

# Broadcom expansion: brcmexternalsrc

python do_copy_brcmexternalsrc() {
    import os

    brcmexternalsrc = (d.getVar('BRCMEXTERNALSRC', True) or "")
    for item in brcmexternalsrc.split():
        workdir = d.getVar('WORKDIR', True)
        path = item.split(':')
        if len(path) > 1:
            targetdir = os.path.join(workdir, path[1])
        else:
            targetdir = os.path.join(workdir, 'git')
        rootdir = os.path.join(d.getVar('TOPDIR', True), '..')
        srcdir = os.path.join(rootdir, path[0])

        os.system('mkdir -p ' + targetdir) 
        os.system('cp -aTf ' + srcdir + ' ' + targetdir)
}

python () {
    # Add do_copy_brcmexternalsrc task, if BRCMEXTERNALSRC is defined
    if d.getVar('BRCMEXTERNALSRC', True):
        bb.build.addtask('do_copy_brcmexternalsrc', 'do_patch', 'do_unpack', d)
}
