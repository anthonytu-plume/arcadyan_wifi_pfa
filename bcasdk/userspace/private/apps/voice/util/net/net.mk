ifneq ($(strip $(BUILD_DM_TR104_V1)),)
LOCAL_SRCS := netutil.c
else
LOCAL_SRCS := netutil2.c
endif

$(call add-inc, $(LOCAL_DIR))
