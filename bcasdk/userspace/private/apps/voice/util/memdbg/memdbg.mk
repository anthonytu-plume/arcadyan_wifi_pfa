ifneq ($(strip $(BRCM_VOICE_MEM_DEBUG)),)

LOCAL_SRCS := memdbg.c

endif

$(call add-inc, $(LOCAL_DIR))
