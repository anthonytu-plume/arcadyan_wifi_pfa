ifneq ($(strip $(BRCM_SIP_TURNC_SUPPORT)),)

LOCAL_SRCS := turn.c                  \
              turnc.c                 \
              turndbg.c               \
              turnrx.c                \
              turntx.c

LOCAL_INCLUDES := inc

endif
