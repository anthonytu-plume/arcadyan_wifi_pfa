#!/bin/bash
# fix-overrides.sh  (final)
#
# Makes the Arcadyan / RDK-B 2026q2 tree (Broadcom bcasdk, MACHINE=brcm94918GW)
# parse and build with a STOCK kirkstone bitbake (new override syntax).
#
# Idempotent: safe to re-run after every ARCA patch / source refresh.
# Run on the HOST (the container has no git-lfs; this script only needs python3, sed, grep).
#
# Usage:
#   ./fix-overrides.sh [-n] [-c] [PROJECT_ROOT]
#     -n   dry run: report what would change, modify nothing
#     -c   git-commit the changed layers afterwards (layers only, never the whole tree)
#   PROJECT_ROOT defaults to the current directory (the one containing meta-rdk, bcasdk, ...)
#
# What it fixes (each item was a real build failure):
#   1. oe-core convert-overrides.py                         _append/_prepend/_remove, FILES_${PN} ...
#   2. VAR_kirkstone / VAR_broadband        -> VAR:kirkstone / VAR:broadband
#        (FEATURE_PACKAGES_<feature> is a variable NAME, not an override: left alone)
#   3. VAR:append_broadband / :remove_xxx   -> VAR:append:broadband / :remove:xxx
#        (variables AND shell/python functions: do_install:append_broadband () { ... })
#   4. install_rdpa_brcm-rdpa () {          -> install_rdpa:brcm-rdpa () {      (function-name overrides)
#   5. ${SYSTEMD_SERVICE_${PN}} (in bodies) -> ${SYSTEMD_SERVICE:${PN}}
#   6. setup-environment-broadcom-bca + build-*/conf/local.conf: old syntax it appends
#        (RDEPENDS_<pkg>_remove, DISTRO_FEATURES_append, ...)
#   7. meta-arcadyan/conf/arcadyan.inc  (+ 'require conf/arcadyan.inc' in local.conf):
#        - 'kirkstone' override and DISTRO_FEATURES, which RDK files rely on
#        - tar-native: host tar (Ubuntu 22.04 >= 1.34+dfsg-1ubuntu0.1.22.04.4 uses openat2) breaks
#          pseudo in do_package ("unknown base path for fd"); build Yocto's own tar instead
#        - git gpgsign off for do_patch (containers have no gpg)
#   8. meta-arcadyan/recipes-support/curl/curl_%.bbappend: Broadcom adds nghttp2 to every curl
#        variant -> cmake-native/curl-native/nghttp2-native dependency loop; keep it target-only
#   9. report anything that still looks like old syntax (target: 0)

set -u
DRY=0; COMMIT=0
while getopts "nc" o; do case $o in n) DRY=1;; c) COMMIT=1;; *) exit 2;; esac; done
shift $((OPTIND-1))
ROOT=$(cd "${1:-.}" && pwd) || exit 1
cd "$ROOT" || exit 1

LAYERS="meta-rdk meta-cmf meta-cmf-broadband meta-rdk-broadband meta-rdk-ext meta-rdk-wan
meta-rdk-broadcom-bca-soc meta-rdk-broadcom-bca-system meta-arcadyan
bcasdk/userspace/private/apps/wlan/rdk/meta-wifi"
BUILD=build-brcm94918GW
SETUP=meta-rdk-broadcom-bca-system/setup-environment-broadcom-bca
CONVERT=openembedded-core/scripts/contrib/convert-overrides.py
ARC_INC=meta-arcadyan/conf/arcadyan.inc
CURL_BBAPPEND=meta-arcadyan/recipes-support/curl/curl_%.bbappend
INC=(--include='*.bb' --include='*.bbappend' --include='*.inc' --include='*.conf' --include='*.bbclass')

DIRS=""
for d in $LAYERS; do
  if [ -d "$d" ]; then DIRS="$DIRS $d"; else echo "skip (missing): $d"; fi
done

say()   { printf '\n== %s\n' "$*"; }
count() { grep -rE "$1" $DIRS "${INC[@]}" 2>/dev/null | wc -l; }
files() { grep -rlE "$1" $DIRS "${INC[@]}" 2>/dev/null; }

# ---- regexes -----------------------------------------------------------
OPS='([[:space:]]*(\+|\?|:|\.)*=)'
# override words that can be used as a function-name suffix in this tree
FNOV='brcm-[a-z0-9]+|brcm94918GW|brcm94918|bcm3390|broadband|kirkstone|wlmlo'

# 2: variable name ending in _kirkstone/_broadband before an assignment operator
RE_SUFFIX="^[A-Z][A-Za-z0-9_\${}.+-]*_(kirkstone|broadband)$OPS"
# 3: VAR:append_xxx / :remove_xxx / :prepend_xxx (variable or function)
RE_LEFT="^([a-z]+[[:space:]]+)?[A-Za-z_][A-Za-z0-9_\${}.:+-]*:(append|prepend|remove)_[A-Za-z0-9][A-Za-z0-9-]*($OPS|[[:space:]]*\(\))"
# 4: function definition whose name ends in an override word
RE_FUNC="^([a-z]+[[:space:]]+)?[a-z][a-z0-9_]*_($FNOV)[[:space:]]*\(\)"
# 5: ${VAR_${PN}} reference
RE_REF='\$\{[A-Z][A-Z0-9_]*_\$\{(PN|BPN)\}\}'
# 9: any remaining old-style operator
RE_OLD="^([a-z]+[[:space:]]+)?[A-Za-z_][A-Za-z0-9_\${}.:+-]*_(append|prepend|remove)(_[A-Za-z0-9-]+)?($OPS|[[:space:]]*\(\))"

# generic seds for the lines the setup script writes into local.conf (any package name)
PKGVARS='RDEPENDS|RRECOMMENDS|RSUGGESTS|RCONFLICTS|RPROVIDES|RREPLACES'
SETUP_SED="s/($PKGVARS)_([A-Za-z0-9\${}.+-]+)_(append|prepend|remove)/\\1:\\2:\\3/g; s/\\b(DISTRO_FEATURES|IMAGE_INSTALL|IMAGE_FEATURES|PACKAGECONFIG|EXTRA_IMAGE_FEATURES|OVERRIDES)_(append|prepend|remove)/\\1:\\2/g"
LC_SED="s/^($PKGVARS)_([A-Za-z0-9\${}.+-]+)_(append|prepend|remove)/\\1:\\2:\\3/; s/^([A-Z][A-Z0-9_]*)_(append|prepend|remove)\\b/\\1:\\2/"

# 1 -----------------------------------------------------------------------
say "1. convert-overrides.py"
if [ ! -f "$CONVERT" ]; then echo "ERROR: $CONVERT not found"; exit 1; fi
if [ $DRY = 1 ]; then
  echo "would run: python3 $CONVERT <layer dirs>"
else
  python3 "$CONVERT" $DIRS >/dev/null 2>&1 && echo "done" || echo "convert-overrides.py returned non-zero (check manually)"
fi

# 2 -----------------------------------------------------------------------
say "2. custom suffix _kirkstone/_broadband (FEATURE_PACKAGES_* excluded)"
echo "matching lines: $(grep -rnE "$RE_SUFFIX" $DIRS "${INC[@]}" 2>/dev/null | grep -vcE ':[0-9]+:FEATURE_PACKAGES_')"
if [ $DRY = 0 ]; then
  files "$RE_SUFFIX" | xargs -r sed -i -E \
    "/^FEATURE_PACKAGES_/! s/^([A-Z][A-Za-z0-9_\${}.+-]*)_(kirkstone|broadband)$OPS/\1:\2\3/"
fi

# 3 -----------------------------------------------------------------------
say "3. leftovers  :append_xxx -> :append:xxx"
echo "matching lines: $(count "$RE_LEFT")"
if [ $DRY = 0 ]; then
  files "$RE_LEFT" | xargs -r sed -i -E \
    "s/^([a-z]+[[:space:]]+)?([A-Za-z_][A-Za-z0-9_\${}.:+-]*):(append|prepend|remove)_([A-Za-z0-9][A-Za-z0-9-]*)($OPS|[[:space:]]*\(\))/\1\2:\3:\4\5/"
fi

# 4 -----------------------------------------------------------------------
say "4. function-name overrides  name_brcm-rdpa () -> name:brcm-rdpa ()"
count "$RE_FUNC" | sed 's/^/matching lines: /'
grep -rnE "$RE_FUNC" $DIRS "${INC[@]}" 2>/dev/null | cut -c1-160 | head -n 10
if [ $DRY = 0 ]; then
  files "$RE_FUNC" | xargs -r sed -i -E \
    "s/^([a-z]+[[:space:]]+)?([a-z][a-z0-9_]*)_($FNOV)([[:space:]]*\(\))/\1\2:\3\4/"
fi

# 5 -----------------------------------------------------------------------
say "5. \${VAR_\${PN}} references -> \${VAR:\${PN}}"
echo "matching lines: $(count "$RE_REF")"
grep -rnE "$RE_REF" $DIRS "${INC[@]}" 2>/dev/null | cut -c1-160 | head -n 10
if [ $DRY = 0 ]; then
  files "$RE_REF" | xargs -r sed -i -E 's/\$\{([A-Z][A-Z0-9_]*)_\$\{(PN|BPN)\}\}/${\1:${\2}}/g'
fi

# 6 -----------------------------------------------------------------------
say "6. setup script + local.conf"
if [ -f "$SETUP" ]; then
  if grep -qE '(R[A-Z]+_[A-Za-z0-9${}.+-]+|[A-Z][A-Z0-9_]*)_(append|prepend|remove)' "$SETUP"; then
    echo "old-syntax lines found in $SETUP"
    if [ $DRY = 0 ]; then
      [ -f "$HOME/setup-environment-broadcom-bca.orig" ] || cp "$SETUP" "$HOME/setup-environment-broadcom-bca.orig"
      sed -i -E "$SETUP_SED" "$SETUP"
      echo "patched (backup: ~/setup-environment-broadcom-bca.orig)"
    fi
  else
    echo "setup script already clean"
  fi
else
  echo "not found: $SETUP"
fi
LC=$BUILD/conf/local.conf
if [ -f "$LC" ] && [ $DRY = 0 ]; then sed -i -E "$LC_SED" "$LC"; fi

# 7 -----------------------------------------------------------------------
say "7. $ARC_INC and local.conf"
if [ $DRY = 0 ]; then
  mkdir -p meta-arcadyan/conf
  cat > "$ARC_INC" <<'EOF'
# Settings that make the RDK tree build with a stock kirkstone bitbake.
# Pulled in from build-*/conf/local.conf with:  require conf/arcadyan.inc
# (a layer's conf/ dir is on BBPATH, so no path is needed)

# RDK files use the bare 'kirkstone' override (VAR:kirkstone). Only the long
# CMF_GIT_BRANCH name is in OVERRIDES by default.
OVERRIDES .= ":kirkstone"
DISTRO_FEATURES:append = " kirkstone"

# Host tar problem: Ubuntu 22.04 tar >= 1.34+dfsg-1ubuntu0.1.22.04.4 backports openat2, which the
# old pseudo in this tree does not wrap -> do_package fails with
#   "got *at() syscall for unknown directory" / "tar: ...: Cannot open: Bad address".
# Build Yocto's own tar (no openat2 patch) and use it for packaging.
ASSUME_PROVIDED:remove = "tar-native"
EXTRANATIVEPATH += "tar-native"
PACKAGE_DEPENDS += "tar-native"

# Containers have no gpg; a global commit.gpgsign=true in ~/.gitconfig breaks do_patch (git commit).
export GIT_CONFIG_COUNT = "1"
export GIT_CONFIG_KEY_0 = "commit.gpgsign"
export GIT_CONFIG_VALUE_0 = "false"
EOF
  echo "wrote $ARC_INC"
  if [ -f "$LC" ]; then
    grep -q '^require conf/arcadyan.inc' "$LC" || { printf '\nrequire conf/arcadyan.inc\n' >> "$LC"; echo "added 'require conf/arcadyan.inc' to $LC"; }
    grep -nE '^(OVERRIDES \.=|DISTRO_FEATURES:append = " kirkstone"|PREFERRED_VERSION_(nativesdk-)?openssl|ASSUME_PROVIDED:remove|EXTRANATIVEPATH|PACKAGE_DEPENDS)' "$LC" \
      | sed 's/^/  duplicate of arcadyan.inc (can be deleted): /'
  else
    echo "no $LC yet: run the setup script first, then re-run this script"
  fi
else
  echo "would write $ARC_INC and add 'require conf/arcadyan.inc' to $LC"
fi

# 8 -----------------------------------------------------------------------
say "8. $CURL_BBAPPEND"
if [ ! -f "$CURL_BBAPPEND" ]; then
  if [ $DRY = 0 ]; then
    mkdir -p "$(dirname "$CURL_BBAPPEND")"
    cat > "$CURL_BBAPPEND" <<'EOF'
# Broadcom's curl bbappend adds nghttp2 to every curl variant, including curl-native.
# That creates the loop: cmake-native -> curl-native -> nghttp2-native -> cmake-native.
# Keep nghttp2 for the target build only.
PACKAGECONFIG:remove:class-native = "nghttp2"
EOF
    echo "wrote $CURL_BBAPPEND"
  else
    echo "would write $CURL_BBAPPEND"
  fi
else
  echo "already present"
fi

# 9 -----------------------------------------------------------------------
say "9. remaining old-style operators (target: 0)"
files "$RE_OLD" | head -n 20
echo "remaining lines: $(count "$RE_OLD")"
[ -f "$LC" ] && grep -nE '^[A-Za-z_${}.-]+_(append|prepend|remove)\b' "$LC"

# summary ---------------------------------------------------------------
if [ $DRY = 0 ] && [ -d .git ]; then
  say "git"
  git diff --stat -- $DIRS 2>/dev/null | tail -n 1
  if [ $COMMIT = 1 ]; then
    git add -u $DIRS && git add "$ARC_INC" "$CURL_BBAPPEND" 2>/dev/null
    git commit -q -m "fix-overrides.sh: kirkstone override conversion" && echo "committed"
  else
    echo "review with: git diff -- <layer>   (re-run with -c to commit)"
  fi
fi
echo
echo "Next (inside the docker container):"
echo "  cd $BUILD && bitbake -k rdk-generic-broadband-image"
