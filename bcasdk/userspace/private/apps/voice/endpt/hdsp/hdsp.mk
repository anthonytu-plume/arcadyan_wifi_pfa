LOCAL_SRCS := src/hdspClass.c \
              src/hdspCmd.c \
              src/hdspInit.c \
              src/hdspRm.c \
              src/hdspTone.c \
              src/hdspVhd.c \
              toneprofiles/CasToneProfile.c

LOCAL_INCLUDES := toneprofiles

$(call add-inc, $(LOCAL_DIR)/cfginc)
$(call add-inc, $(LOCAL_DIR)/inc)
