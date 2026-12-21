SUMMARY = "Shared metadata helpers for the meta-wifi layer"

# Parse the RDK release out of CMF_GIT_BRANCH, which looks like
# "rdkb-<year>q<quarter>[-suffix]", e.g. "rdkb-2026q2-kirkstone".
#
# Returns (year, quarter) as ints, or (0, 0) when CMF_GIT_BRANCH is unset or does not match.
# Callers therefore treat 0 as "older than any real release", which matches the rdk-wifi-hal
# and ccsp-one-wifi bbappends: their rel_year defaults to 0 and falls through to the pre-2026
# patch branch.
def brcm_rdk_release(d):
    import re
    mt = re.match(r'rdkb-(\d+)q(\d).*', d.getVar('CMF_GIT_BRANCH') or "")
    if mt:
        return (int(mt.group(1)), int(mt.group(2)))
    return (0, 0)


# Release year, e.g. 2026 for "rdkb-2026q2-kirkstone". 0 if unknown.
def brcm_rdk_release_year(d):
    return brcm_rdk_release(d)[0]


# Release quarter, 1-4. 0 if unknown.
def brcm_rdk_release_quarter(d):
    return brcm_rdk_release(d)[1]
