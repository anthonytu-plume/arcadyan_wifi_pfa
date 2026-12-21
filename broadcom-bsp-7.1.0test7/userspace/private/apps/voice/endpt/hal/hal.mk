LOCAL_SRCS := src/bhCapture.c \
              src/bhDsp.c \
              src/bhDsphal.c \
              src/bhEvent.c \
              src/bhInit.c \
              src/bhSlicslac.c

ifneq ($(strip $(BRCM_VOICE_DSP_PROFILER)),)
    LOCAL_SRCS += src/bhProfilingPerf.c
endif

$(call add-inc, $(LOCAL_DIR)/inc)
