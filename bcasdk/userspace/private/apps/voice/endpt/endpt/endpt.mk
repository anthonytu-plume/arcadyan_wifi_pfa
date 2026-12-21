LOCAL_SRCS := src/vrgEndpt.c \
              src/vrgEndptCallbacks.c \
              src/vrgEndptDispatcher.c \
              src/vrgEndptGlobe.c \
              src/vrgEndptHelpers.c \
              src/vrgEndptIdleWd.c \
              src/vrgEndptProcess.c \
              src/vrgProv.c

ifneq ($(strip $(BRCM_VOICE_DSP_PROFILER)),)
    LOCAL_SRCS += src/vrgEndptProfiler.c
endif

$(call add-inc, $(LOCAL_DIR)/cfginc)
$(call add-inc, $(LOCAL_DIR)/inc)
