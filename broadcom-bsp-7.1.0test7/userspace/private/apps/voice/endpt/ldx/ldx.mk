# Use the LDX binary as the target lib. LDX_LOCAL_APP_DIR is defined in
# make.voice based on the currently-selected profile.
#
# the DSP binary are compatible to both MUSL and GLIBC toolchains, so
# always using the same binary file
LOCAL_LIB := $(LDX_LOCAL_APP_DIR)/libhausware.a

$(call add-inc, $(LOCAL_DIR)/ldx_hausware/inc)
$(call add-inc, $(LOCAL_DIR)/ldx_hausware/sysinc)
