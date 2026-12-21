LOCAL_SRCS := src/casCtl.c \
              src/casCtlStateMachine.c \
              src/profiles/casCtlProfileJapan.c \
              src/profiles/casProfileGeneric.c

LOCAL_INCLUDES := cfginc \
                  src \
                  src/profiles \

$(call add-inc, $(LOCAL_DIR)/inc)
