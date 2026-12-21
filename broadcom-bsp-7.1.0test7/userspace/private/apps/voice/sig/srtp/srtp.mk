ifneq ($(strip $(BRCM_VOICE_SRTP_SUPPORT)),)
LOCAL_LIB      := libsrtp.$(PROFILE_ARCH).a
# srtp binary is compatible with both GCC/MUSL toolchain,
# so using single binary file for both
SAVED_LIB      := libsrtp.$(PROFILE_ARCH).saved.a
LOCAL_OPTIONS  := -Wno-error -w
LOCAL_INCLUDES := include

#
# Add prefered compiler cc and ar version used to compile SRTP
# comment out following lines will using default CC version
#
ifneq ($(strip $(FIXED_TOOLCHAIN)),)
  LOCAL_CC       := $(FIXED_TOOLCHAIN)-gcc
  LOCAL_AR       := $(FIXED_TOOLCHAIN)-ar
endif

$(call add-inc, $(LOCAL_DIR))

######################
# Determine the target
######################
ifneq ($(EXTRA_VOICE_TAG),)

  # dorel build is being run, use the saved library if it exists
  ifneq ($(wildcard $(LOCAL_DIR)/$(SAVED_LIB)),)
    # Saved lib exists, we must used the saved library
    LOCAL_LIB := $(SAVED_LIB)
  endif # $(wildcard $(LOCAL_DIR)/$(SAVED_LIB))

else # $(EXTRA_VOICE_TAG)

  # Regular build.  Build from source if available.
  HAVE_SRTP_SRCS := $(strip $(wildcard $(LOCAL_DIR)/srtp/*.c))
  ifeq ($(HAVE_SRTP_SRCS),)
    # No source, we must use the saved library
    LOCAL_LIB := $(SAVED_LIB)
  endif # $(HAVE_SRTP_SRCS)

endif # $(EXTRA_VOICE_TAG)

######################
# Build the target (if applicable)
######################
$(info srtp.mk $$LOCAL_LIB=$(LOCAL_LIB), $$SAVED_LIB=$(SAVED_LIB))
ifneq ($(LOCAL_LIB), $(SAVED_LIB))

  # if we do have the source, build the library
  SRTP_SRCS :=                      \
     crypto/cipher/aes.c            \
     crypto/cipher/aes_cbc.c        \
     crypto/cipher/aes_icm.c        \
     crypto/cipher/cipher.c         \
     crypto/cipher/null_cipher.c    \
     crypto/hash/auth.c             \
     crypto/hash/null_auth.c        \
     crypto/hash/srtp_hmac.c        \
     crypto/hash/srtp_sha1.c        \
     crypto/kernel/alloc.c          \
     crypto/kernel/crypto_kernel.c  \
     crypto/kernel/err.c            \
     crypto/kernel/key.c            \
     crypto/math/datatypes.c        \
     crypto/math/stat.c             \
     crypto/replay/rdb.c            \
     crypto/replay/rdbx.c           \
     crypto/replay/ut_sim.c         \
     crypto/rng/ctr_prng.c          \
     crypto/rng/rand_source.c       \
     crypto/rng/srtp_prng.c         \
     crypto/ust/ust.c               \
     crypto/utils/utils.c           \
     secureMediaAPI.c               \
     srtp/srtp.c

  $(eval $(call buildlib,$(LOCAL_LIB),$(SRTP_SRCS)))

endif # $(LOCAL_LIB), $(SAVED_LIB)

endif # $(BRCM_VOICE_SRTP_SUPPORT)
