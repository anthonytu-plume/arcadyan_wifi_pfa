#This function is redefined to have '--with-fpu=vfpv3'
def get_gcc_float_setting(bb, d):
    if d.getVar('ARMPKGSFX_EABI') == "hf" and d.getVar('TRANSLATED_TARGET_ARCH') == "arm":
        return "--with-float=hard --with-fpu=vfpv3"
    if d.getVar('TARGET_FPU') in [ 'soft' ]:
        return "--with-float=soft"
    if d.getVar('TARGET_FPU') in [ 'ppc-efd' ]:
        return "--enable-e500_double"
    return ""

EXTRA_OECONF_GCC_FLOAT = "${@get_gcc_float_setting(bb, d)}"

