ifneq ($(strip $(BRCM_SIP_ICE_SUPPORT)),)

LOCAL_SRCS := ice.c                   \
              iceagnt.c               \
              icecndt.c               \
              icectty.c               \
              icedbg.c                \
              icesdp.c

LOCAL_INCLUDES := inc

endif
