ifneq ($(strip $(BRCM_SIP_STUN_SUPPORT)),)

LOCAL_SRCS := stunc.c          \
              stun/stun.c      \
              stun/stundbg.c   \
              stun/stunmsg.c   \
              stun/stuntx.c    \
              stun/stunutil.c

LOCAL_INCLUDES := inc

endif

$(call add-inc, $(LOCAL_DIR)/inc)
$(call add-inc, $(LOCAL_DIR)/stun)
$(call add-inc, $(LOCAL_DIR)/stun/inc)
