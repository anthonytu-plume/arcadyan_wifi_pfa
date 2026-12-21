do_install:append() {
    # Remove the pci.ids database files
    rm -f ${D}${datadir}/pci.ids*

    # Remove man pages
    rm -rf ${D}${mandir}

    # Remove empty directories to avoid installed-vs-shipped QA errors
    rmdir --ignore-fail-on-non-empty ${D}${datadir}
}

# Remove the runtime dependency on the ids package since the files are removed
RDEPENDS:${PN}:remove = "${PN}-ids"
