
LDFLAGS_aarch64 += " -Wl,--no-as-needed"

do_configure:prepend:aarch64 () {
    sed -i "s/format_s\[loop2-1\]=0\;/\/\/format_s\[loop2-1\]=0\;/g" ${S}/source/jst_cosa.c
}

do_install:append:aarch64 () {
    # Remove the spurious extra $arr.pop() that precedes 'return $arr.pop()'.
    # The upstream source already has the correct single-pop; the old sed that
    # inserted an extra pop() was written against a different (now-fixed) source
    # and would produce a double-pop on the current codebase.
    sed -i '/^\$arr\.pop();/{N; s/\$arr\.pop();\n\([[:space:]]*return \$arr\.pop();\)/\1/}' ${D}/usr/www2/includes/php.jst
    # Remove the duplicate 'const ENT_NOQUOTES=8;' that follows the TODO comment.
    # Duktape 2.3.0 enforces strict ES6 const semantics and rejects re-declarations.
    sed -i '/\/\/TODO: use duktape encode function for ut8/{n; /^const ENT_NOQUOTES=8;/d;}' ${D}/usr/www2/includes/php.jst
}
